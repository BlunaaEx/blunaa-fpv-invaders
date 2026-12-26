// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The kernel's PCM interface directly (no audio library on the goggles is needed). Only a card
 * listed as USB-Audio is opened; the goggles' own board is left alone.
 */
#include "sound.h"
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <pthread.h>
#include <sound/asound.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#ifndef SND_IOCTL
#define SND_IOCTL(fd, req, arg) ioctl(fd, req, arg)
#endif

void vlog(const char *fmt, ...);

#define PEAK 3500                       /* of 32767, at volume 2: about -19 dB, to spare the ears */
#define MAX_MS 520
#define MAX_FRAMES (48 * MAX_MS)
#define QUEUE 3                          /* a shot and the reload it starts, and one spare */

static pthread_t thread;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int running, quit, queue[QUEUE], queued, volume = 2;
static const char *cards_path, *dev_dir;

/* number of the first USB sound card, -1 none */
static int usb_card(const char *cards) {
    FILE *f = fopen(cards, "r");
    if (!f) return -1;
    char line[200];
    int found = -1, n;
    while (found < 0 && fgets(line, sizeof line, f))
        if (strstr(line, "USB-Audio") && sscanf(line, " %d [", &n) == 1) found = n;
    fclose(f);
    return found;
}

/* ---- the sounds, made here from sines and noise: no sound files --------------------------------
 * Each is a few layers. A layer is a tone sliding from one pitch to another, or noise, with a
 * quick rise and a fall that dies away. */
typedef struct {
    int at_ms, ms;
    float from, to;                      /* Hz; from 0: noise, `to` is then its low-pass (0..1) */
    float gain, edge;                    /* edge 0: pure sine, towards 1: harder, more overtones */
} layer;

static const layer PULSE[] = {
    { 0, 14, 0, 0.9f, 0.7f, 0 }, { 0, 130, 1700, 260, 0.9f, 0.45f }, { 0, 90, 3400, 700, 0.25f, 0 }, { 4, 110, 150, 55, 0.8f, 0.2f },
};
static const layer TWIN[] = {
    { 0, 8, 0, 0.9f, 0.5f, 0 }, { 0, 70, 2500, 800, 0.8f, 0.7f }, { 34, 8, 0, 0.9f, 0.5f, 0 }, { 34, 80, 2100, 650, 0.8f, 0.7f },
    { 0, 90, 190, 80, 0.5f, 0.2f },
};
static const layer NOVA[] = {
    { 0, 70, 220, 1100, 0.45f, 0.5f }, { 62, 45, 0, 0.8f, 1.0f, 0 }, { 62, 380, 190, 36, 1.0f, 0.35f }, { 62, 300, 0, 0.08f, 0.9f, 0 },
    { 90, 240, 900, 120, 0.35f, 0.6f },
};
static const layer RELOAD[] = {                    /* latch, magazine out, charging up */
    { 0, 18, 0, 0.55f, 0.9f, 0 }, { 0, 70, 240, 130, 0.6f, 0.3f }, { 120, 22, 0, 0.35f, 0.8f, 0 }, { 120, 90, 170, 90, 0.7f, 0.3f },
    { 210, 300, 260, 1250, 0.4f, 0.25f }, { 210, 300, 263, 1262, 0.3f, 0 },
};
static const layer READY[] = {                     /* two clicks of the latch and a ping */
    { 0, 14, 0, 0.7f, 0.9f, 0 }, { 0, 40, 320, 180, 0.5f, 0.3f }, { 75, 18, 0, 0.5f, 1.0f, 0 }, { 75, 45, 420, 220, 0.6f, 0.3f },
    { 110, 190, 1320, 1320, 0.5f, 0 }, { 110, 150, 1980, 1980, 0.25f, 0 },
};
#define SOUND(a) { a, sizeof a / sizeof a[0] }
static const struct { const layer *l; unsigned n; } SOUNDS[SOUND_COUNT] = { SOUND(PULSE), SOUND(TWIN), SOUND(NOVA), SOUND(RELOAD), SOUND(READY) };

/* the sound `which` at `rate`, loudest sample PEAK scaled by the volume; returns the frames */
static int synth(int which, int rate, int channels, int16_t *out) {
    static float mix[MAX_FRAMES];
    const int k = which < 0 || which >= SOUND_COUNT ? 0 : which;
    int n = 0;
    memset(mix, 0, sizeof mix);
    uint32_t seed = 0x2545F491u;
    for (unsigned i = 0; i < SOUNDS[k].n; i++) {
        const layer *l = &SOUNDS[k].l[i];
        const int at = rate * l->at_ms / 1000, len = rate * l->ms / 1000, rise = rate / 700;
        float phase = 0, low = 0;
        for (int j = 0; j < len && at + j < MAX_FRAMES; j++) {
            const float t = (float)j / (float)len;
            float v;
            if (l->from == 0) {
                seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
                low += l->to * ((float)(seed >> 8) / 8388608.0f - 1 - low);
                v = low;
            } else {
                phase += l->from * powf(l->to / l->from, t) * 6.2831853f / (float)rate;
                v = sinf(phase);
                if (l->edge > 0) v = tanhf(v * (1 + 4 * l->edge)) / tanhf(1 + 4 * l->edge);
            }
            const float env = (j < rise ? (float)j / (float)rise : 1.0f) * (1 - t) * (1 - t);
            mix[at + j] += v * env * l->gain;
        }
        if (at + len > n) n = at + len;
    }
    if (n > MAX_FRAMES) n = MAX_FRAMES;
    float top = 0;
    for (int i = 0; i < n; i++) top = fmaxf(top, fabsf(mix[i]));
    const int step = __atomic_load_n(&volume, __ATOMIC_RELAXED);
    const float peak = step <= 0 ? 0 : step == 1 ? PEAK / 2.0f : step == 2 ? PEAK : PEAK * 2.0f;
    for (int i = 0; i < n; i++) {
        const int16_t v = (int16_t)(top > 0 ? mix[i] / top * peak : 0);
        for (int c = 0; c < channels; c++) out[i * channels + c] = v;
    }
    return n;
}

/* ---- the kernel's PCM interface ------------------------------------------------------------- */

/* hardware parameters: allow only this one value of a choice, or of a number */
static void only(struct snd_pcm_hw_params *p, int param, unsigned bit) {
    struct snd_mask *m = &p->masks[param - SNDRV_PCM_HW_PARAM_FIRST_MASK];
    memset(m, 0, sizeof *m);
    m->bits[bit >> 5] = 1u << (bit & 31);
}

static void exactly(struct snd_pcm_hw_params *p, int param, unsigned value) {
    struct snd_interval *i = &p->intervals[param - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL];
    i->min = i->max = value, i->integer = 1;
}

static int configure(int fd, int rate, int channels) {
    struct snd_pcm_hw_params p;
    memset(&p, 0, sizeof p);
    for (int i = SNDRV_PCM_HW_PARAM_FIRST_MASK; i <= SNDRV_PCM_HW_PARAM_LAST_MASK; i++)
        memset(&p.masks[i - SNDRV_PCM_HW_PARAM_FIRST_MASK], 0xFF, sizeof p.masks[0]);
    for (int i = SNDRV_PCM_HW_PARAM_FIRST_INTERVAL; i <= SNDRV_PCM_HW_PARAM_LAST_INTERVAL; i++)
        p.intervals[i - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].max = ~0u;
    p.rmask = ~0u, p.info = ~0u;
    only(&p, SNDRV_PCM_HW_PARAM_ACCESS, (unsigned)SNDRV_PCM_ACCESS_RW_INTERLEAVED);
    only(&p, SNDRV_PCM_HW_PARAM_FORMAT, (unsigned)SNDRV_PCM_FORMAT_S16_LE);
    only(&p, SNDRV_PCM_HW_PARAM_SUBFORMAT, (unsigned)SNDRV_PCM_SUBFORMAT_STD);
    exactly(&p, SNDRV_PCM_HW_PARAM_CHANNELS, (unsigned)channels);
    exactly(&p, SNDRV_PCM_HW_PARAM_RATE, (unsigned)rate);
    return SND_IOCTL(fd, SNDRV_PCM_IOCTL_HW_PARAMS, &p);
}

/* one sound, start to end; the device is opened each time, so plugging in and out just works */
static void play(int which) {
    static int said_ok, said_bad;
    static int16_t buf[MAX_FRAMES * 2];
    const int card = usb_card(cards_path);
    if (card < 0 || __atomic_load_n(&volume, __ATOMIC_RELAXED) <= 0) return;
    char path[300];
    snprintf(path, sizeof path, "%s/pcmC%dD0p", dev_dir, card);
    static const int TRY[][2] = { { 48000, 2 }, { 44100, 2 }, { 48000, 1 }, { 44100, 1 } };
    for (int i = 0; i < 4; i++) {
        const int fd = open(path, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) break;
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
        if (configure(fd, TRY[i][0], TRY[i][1]) == 0) {
            struct snd_xferi x = { .buf = buf };
            x.frames = (snd_pcm_uframes_t)synth(which, TRY[i][0], TRY[i][1], buf);
            if (SND_IOCTL(fd, SNDRV_PCM_IOCTL_PREPARE, 0) == 0 && SND_IOCTL(fd, SNDRV_PCM_IOCTL_WRITEI_FRAMES, &x) == 0) {
                SND_IOCTL(fd, SNDRV_PCM_IOCTL_DRAIN, 0);
                if (!said_ok) said_ok = 1, vlog("sound: playing on card %d, %d Hz, %d channels", card, TRY[i][0], TRY[i][1]);
                close(fd);
                return;
            }
        }
        const int e = errno;
        close(fd);
        errno = e;
    }
    if (!said_bad) said_bad = 1, vlog("sound: card %d cannot be used: %s", card, strerror(errno));
}

/* the player thread: takes sounds from the queue, one after the other */
static void *run(void *arg) {
    (void)arg;
    pthread_mutex_lock(&mu);
    while (!quit) {
        if (!queued) { pthread_cond_wait(&cv, &mu); continue; }
        const int which = queue[0];
        memmove(queue, queue + 1, (size_t)--queued * sizeof queue[0]);
        pthread_mutex_unlock(&mu);
        play(which);
        pthread_mutex_lock(&mu);
    }
    pthread_mutex_unlock(&mu);
    return NULL;
}

void sound_open(const char *cards, const char *dir) {
    cards_path = cards, dev_dir = dir;
    quit = 0, queued = 0;
    running = pthread_create(&thread, NULL, run, NULL) == 0;
}

void sound_volume(int step) { __atomic_store_n(&volume, step, __ATOMIC_RELAXED); }

void sound_play(int which) {
    if (!running) return;
    pthread_mutex_lock(&mu);
    if (queued == QUEUE) memmove(queue, queue + 1, (size_t)--queued * sizeof queue[0]);   /* the oldest goes */
    queue[queued++] = which;
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
}

void sound_close(void) {
    if (!running) return;
    pthread_mutex_lock(&mu);
    quit = 1;
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
    pthread_join(thread, NULL);
    running = 0;
}
