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

#define PEAK 3500                       /* of 32767: about -19 dB, to spare the ears */
#define MAX_MS 140
#define MAX_FRAMES (48 * MAX_MS)

static pthread_t thread;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int running, quit, wanted = -1;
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

/* the tone of a weapon: a falling sweep that dies away; returns the number of frames */
static int synth(int weapon, int rate, int channels, int16_t *out) {
    static const struct { float from, to; int ms; } T[] = { { 1400, 500, 90 }, { 1900, 1100, 60 }, { 700, 120, MAX_MS } };
    const int k = weapon < 0 || weapon > 2 ? 0 : weapon, n = rate * T[k].ms / 1000;
    float phase = 0;
    for (int i = 0; i < n; i++) {
        const float t = (float)i / (float)n;
        phase += (T[k].from + (T[k].to - T[k].from) * t) * 6.2831853f / (float)rate;
        const float fade = (i < rate / 500 ? (float)i / (float)(rate / 500) : 1.0f) * (1 - t) * (1 - t);
        const int16_t v = (int16_t)(sinf(phase) * fade * PEAK);
        for (int c = 0; c < channels; c++) out[i * channels + c] = v;
    }
    return n;
}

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

/* one tone, start to end; the device is opened each time, so plugging in and out just works */
static void play(int weapon) {
    static int said_ok, said_bad;
    static int16_t buf[MAX_FRAMES * 2];
    const int card = usb_card(cards_path);
    if (card < 0) return;
    char path[300];
    snprintf(path, sizeof path, "%s/pcmC%dD0p", dev_dir, card);
    static const int TRY[][2] = { { 48000, 2 }, { 44100, 2 }, { 48000, 1 }, { 44100, 1 } };
    for (int i = 0; i < 4; i++) {
        const int fd = open(path, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) break;
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
        if (configure(fd, TRY[i][0], TRY[i][1]) == 0) {
            struct snd_xferi x = { .buf = buf };
            x.frames = (snd_pcm_uframes_t)synth(weapon, TRY[i][0], TRY[i][1], buf);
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

static void *run(void *arg) {
    (void)arg;
    pthread_mutex_lock(&mu);
    while (!quit) {
        if (wanted < 0) { pthread_cond_wait(&cv, &mu); continue; }
        const int weapon = wanted;
        wanted = -1;
        pthread_mutex_unlock(&mu);
        play(weapon);
        pthread_mutex_lock(&mu);
    }
    pthread_mutex_unlock(&mu);
    return NULL;
}

void sound_open(const char *cards, const char *dir) {
    cards_path = cards, dev_dir = dir;
    quit = 0, wanted = -1;
    running = pthread_create(&thread, NULL, run, NULL) == 0;
}

void sound_shot(int weapon) {
    if (!running) return;
    pthread_mutex_lock(&mu);
    wanted = weapon;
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
