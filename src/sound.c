// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The kernel's PCM interface directly (no audio library on the goggles is needed). Only a card
 * listed as USB-Audio is opened; the goggles' own board is left alone.
 */
#include "sound.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <sound/asound.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include "bridge.h"
#include "mixer.h"
#include "thread.h"

#ifndef SND_IOCTL
#define SND_IOCTL(fd, req, arg) ioctl(fd, req, arg)
#endif

#define PERIOD 1024  /* frames mixed at a time: about 21 ms */
#define LIMIT  14000 /* no sample louder than this of 32767, to spare the ears */

static pthread_t thread;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int running, quit, volume = 2, music_on = 1;
static mix_effects effects;
static mix_music music; /* belongs to the player thread while that runs */
static sound_stats stats = { .card = -1 };
static const char *cards_path, *dev_dir;

/* adds one to a counter of stats, which the main thread reads */
static void tick(unsigned *counter) {
    pthread_mutex_lock(&mu);
    ++*counter;
    pthread_mutex_unlock(&mu);
}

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

/* ---- mixing ------------------------------------------------------------------------------------ */

/* whether there is anything to hear */
static bool audible(void) {
    if (__atomic_load_n(&volume, __ATOMIC_RELAXED) <= 0) return false;
    return (stats.music > 0 && __atomic_load_n(&music_on, __ATOMIC_RELAXED)) || effects_heard(&effects);
}

/* how loud at the volume steps 0..3. At a full effect and full music the effect is as loud as the
 * music (60 x 127 to 8000): quieter than it was up to 3.2.1, so that the music is not buried. */
static const int EFFECT_GAIN[] = { 0, 15, 30, 60 };      /* of one 8 bit step */
static const int MUSIC_GAIN[] = { 0, 2000, 4000, 8000 }; /* of 32768 */

static int volume_step(void) {
    const int step = __atomic_load_n(&volume, __ATOMIC_RELAXED);
    return step < 0 ? 0 : step > 3 ? 3 : step;
}

/* The music for one period. Without mu: reading the file may take a while, and the game must not
 * wait for it in sound_play. */
static void add_music(int32_t *sum, int n, int rate) {
    if (!__atomic_load_n(&music_on, __ATOMIC_RELAXED)) return;
    const bool ok = music_add(&music, sum, n, rate, MUSIC_GAIN[volume_step()]);
    pthread_mutex_lock(&mu);
    if (!ok) stats.music = -1;
    stats.loops = music.loops;
    stats.music_at = music_at(&music);
    pthread_mutex_unlock(&mu);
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
    i->min = i->max = value;
    i->integer = 1;
}

static void between(struct snd_pcm_hw_params *p, int param, unsigned from, unsigned to) {
    struct snd_interval *i = &p->intervals[param - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL];
    i->min = from;
    i->max = to;
    i->integer = 1;
}

/* short: with a buffer of a few periods, so that a shot is heard at once */
static int configure(int fd, int rate, int channels, bool shortened) {
    struct snd_pcm_hw_params p;
    memset(&p, 0, sizeof p);
    for (int i = SNDRV_PCM_HW_PARAM_FIRST_MASK; i <= SNDRV_PCM_HW_PARAM_LAST_MASK; i++)
        memset(&p.masks[i - SNDRV_PCM_HW_PARAM_FIRST_MASK], 0xFF, sizeof p.masks[0]);
    for (int i = SNDRV_PCM_HW_PARAM_FIRST_INTERVAL; i <= SNDRV_PCM_HW_PARAM_LAST_INTERVAL; i++)
        p.intervals[i - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].max = ~0u;
    p.rmask = ~0u;
    p.info = ~0u;
    only(&p, SNDRV_PCM_HW_PARAM_ACCESS, (unsigned)SNDRV_PCM_ACCESS_RW_INTERLEAVED);
    only(&p, SNDRV_PCM_HW_PARAM_FORMAT, (unsigned)SNDRV_PCM_FORMAT_S16_LE);
    only(&p, SNDRV_PCM_HW_PARAM_SUBFORMAT, (unsigned)SNDRV_PCM_SUBFORMAT_STD);
    exactly(&p, SNDRV_PCM_HW_PARAM_CHANNELS, (unsigned)channels);
    exactly(&p, SNDRV_PCM_HW_PARAM_RATE, (unsigned)rate);
    if (shortened) {
        between(&p, SNDRV_PCM_HW_PARAM_PERIOD_SIZE, 256, 2 * PERIOD);
        between(&p, SNDRV_PCM_HW_PARAM_PERIODS, 2, 4);
    }
    return SND_IOCTL(fd, SNDRV_PCM_IOCTL_HW_PARAMS, &p);
}

/* opens the first USB card ready to be written to, -1: none or none that takes these formats */
static int device_open(int *rate, int *channels) {
    static int said_bad;
    const int card = usb_card(cards_path);
    if (card < 0) return -1;
    char path[300];
    snprintf(path, sizeof path, "%s/pcmC%dD0p", dev_dir, card);
    static const int TRY[][2] = { { 48000, 2 }, { 44100, 2 }, { 48000, 1 }, { 44100, 1 } };
    for (int shortened = 1; shortened >= 0; shortened--)
        for (int i = 0; i < 4; i++) {
            const int fd = open(path, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
            if (fd < 0) break;
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
            if (configure(fd, TRY[i][0], TRY[i][1], shortened) == 0 &&
                SND_IOCTL(fd, SNDRV_PCM_IOCTL_PREPARE, 0) == 0) {
                *rate = TRY[i][0];
                *channels = TRY[i][1];
                pthread_mutex_lock(&mu);
                stats.card = card;
                stats.rate = *rate;
                stats.channels = *channels;
                const bool first = ++stats.opens == 1;
                pthread_mutex_unlock(&mu);
                if (first)
                    vlog("sound: playing on card %d, %d Hz, %d channels, %s buffer", card, *rate, *channels,
                         shortened ? "short" : "the card's own");
                said_bad = 0;
                return fd;
            }
            const int e = errno;
            close(fd);
            errno = e;
        }
    tick(&stats.errors);
    if (!said_bad) {
        said_bad = 1;
        vlog("sound: card %d cannot be used: %s", card, strerror(errno));
    }
    return -1;
}

/* one period to the card; after a gap the card is prepared again. false: it is gone. */
static bool put_period(int fd, const int16_t *buf, int frames) {
    struct snd_xferi x = { .buf = (void *)buf, .frames = (snd_pcm_uframes_t)frames };
    for (int again = 0; again < 2; again++) {
        if (SND_IOCTL(fd, SNDRV_PCM_IOCTL_WRITEI_FRAMES, &x) == 0) return true;
        if (errno != EPIPE || SND_IOCTL(fd, SNDRV_PCM_IOCTL_PREPARE, 0)) break;
        tick(&stats.underruns);
    }
    return false;
}

/* The player thread: while there is something to hear the card stays open and gets one period after
 * the other; after two seconds of silence it is given up. */
static void *run(void *arg) {
    (void)arg;
    thread_name("sound");
    static int16_t buf[PERIOD * 2];
    static int32_t sum[PERIOD * 2];
    int fd = -1, rate = 0, channels = 0, quiet = 0;
    pthread_mutex_lock(&mu);
    while (!quit) {
        if (fd < 0 && !audible()) {
            pthread_cond_wait(&cv, &mu);
            continue;
        }
        if (fd < 0) {
            pthread_mutex_unlock(&mu);
            fd = device_open(&rate, &channels);
            pthread_mutex_lock(&mu);
            quiet = 0;
            if (fd < 0) { /* no card: forget the effects, look again soon */
                effects_stop(&effects);
                struct timespec until;
                clock_gettime(CLOCK_REALTIME, &until);
                until.tv_sec += 1;
                pthread_cond_timedwait(&cv, &mu, &until);
                continue;
            }
        }
        quiet = audible() ? 0 : quiet + PERIOD;
        memset(sum, 0, sizeof sum);
        effects_add(&effects, sum, PERIOD, rate, EFFECT_GAIN[volume_step()]);
        pthread_mutex_unlock(&mu);
        add_music(sum, PERIOD, rate);
        mix_limit(sum, buf, PERIOD, channels, LIMIT);
        const bool ok = put_period(fd, buf, PERIOD);
        const bool done = !ok || quiet > 2 * rate;
        if (done) {
            if (ok) SND_IOCTL(fd, SNDRV_PCM_IOCTL_DRAIN, 0);
            close(fd);
        }
        pthread_mutex_lock(&mu);
        if (done) {
            fd = -1;
            if (!ok) {
                stats.errors++;
                effects_stop(&effects);
            }
        }
    }
    pthread_mutex_unlock(&mu);
    if (fd >= 0) close(fd);
    return NULL;
}

void sound_open(const char *cards, const char *dir, const char *music_file) {
    cards_path = cards;
    dev_dir = dir;
    quit = 0;
    memset(&effects, 0, sizeof effects);
    stats = (sound_stats){ .card = -1 };
    stats.music = music_open(&music, music_file);
    if (stats.music > 0)
        vlog("sound: music %s, %d Hz, %d channels, %u s", music_file, music.rate, music.channels,
             music_seconds(&music));
    else
        vlog("sound: %s %s", stats.music ? "music file cannot be used:" : "no music file at",
             music_file ? music_file : "(none)");
    running = pthread_create(&thread, NULL, run, NULL) == 0;
}

void sound_volume(int step) {
    if (__atomic_exchange_n(&volume, step, __ATOMIC_RELAXED) == step || !running) return;
    pthread_mutex_lock(&mu);
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
}

void sound_music(bool on) {
    if (__atomic_exchange_n(&music_on, on, __ATOMIC_RELAXED) == (int)on || !running) return;
    pthread_mutex_lock(&mu);
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
}

void sound_play(int which, int side) {
    if (!running || which < 0 || which >= PK_SOUNDS || __atomic_load_n(&volume, __ATOMIC_RELAXED) <= 0)
        return;
    pthread_mutex_lock(&mu);
    effects_start(&effects, which, side);
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
}

sound_stats sound_report(void) {
    pthread_mutex_lock(&mu);
    sound_stats s = stats;
    s.played = effects.played;
    s.stolen = effects.stolen;
    pthread_mutex_unlock(&mu);
    return s;
}

void sound_close(void) {
    if (!running) return;
    pthread_mutex_lock(&mu);
    quit = 1;
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
    pthread_join(thread, NULL);
    running = 0;
    music_close(&music);
}
