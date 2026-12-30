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
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "bridge.h"

#ifndef SND_IOCTL
#define SND_IOCTL(fd, req, arg) ioctl(fd, req, arg)
#endif

#define PERIOD 1024  /* frames mixed at a time: about 21 ms */
#define LIMIT  14000 /* no sample louder than this of 32767, to spare the ears */

typedef struct {
    int sound;
    uint64_t pos;
    bool used;
    unsigned age;
} voice; /* pos: 32.32 samples of the clip */

static pthread_t thread;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int running, quit, volume = 2, music_on = 1;
static voice voices[SOUND_VOICES];
static unsigned age;
static sound_stats stats = { .card = -1 };
static const char *cards_path, *dev_dir;

/* the music file: belongs to the player thread while that runs */
static struct {
    FILE *f;
    long from;          /* where its samples start */
    uint32_t len, left; /* bytes of samples; not yet read */
    int rate, channels;
    uint32_t frac; /* 16.16 position between two samples */
    int16_t now[2];
} music;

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

/* ---- the music file --------------------------------------------------------------------------- */

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void music_close(void) {
    if (music.f) fclose(music.f);
    memset(&music, 0, sizeof music);
}

/* 1: ready to play, 0: no such file, -1: not a WAV file of 16 bit PCM in mono or stereo */
static int music_open(const char *path) {
    music_close();
    FILE *f = path ? fopen(path, "rb") : NULL;
    if (!f) return 0;
    uint8_t h[12], fmt[16];
    int ok = fread(h, 1, 12, f) == 12 && !memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVE", 4), known = 0;
    while (ok && fread(h, 1, 8, f) == 8) {
        const uint32_t len = le32(h + 4);
        if (!memcmp(h, "fmt ", 4) && len >= 16) {
            if (fread(fmt, 1, 16, f) != 16) break;
            const int kind = fmt[0] | fmt[1] << 8, bits = fmt[14] | fmt[15] << 8;
            music.channels = fmt[2] | fmt[3] << 8;
            music.rate = (int)le32(fmt + 4);
            known = kind == 1 && bits == 16 && (music.channels == 1 || music.channels == 2) &&
                    music.rate >= 8000 && music.rate <= 96000;
            if (fseek(f, (long)len - 16 + (long)(len & 1), SEEK_CUR)) break;
        } else if (!memcmp(h, "data", 4)) {
            if (!known || len < 4) break;
            music.f = f;
            music.from = ftell(f);
            music.len = music.left = len;
            return 1;
        } else if (fseek(f, (long)len + (long)(len & 1), SEEK_CUR))
            break;
    }
    fclose(f);
    memset(&music, 0, sizeof music);
    return -1;
}

/* the next sample pair of the file, again from the start at its end; false: it cannot be read */
static bool music_next(void) {
    uint8_t b[4];
    const uint32_t n = (uint32_t)music.channels * 2;
    if (music.left < n || fread(b, 1, n, music.f) != n) {
        if (fseek(music.f, music.from, SEEK_SET) || fread(b, 1, n, music.f) != n) return false;
        music.left = music.len;
        tick(&stats.loops);
    }
    music.left -= n;
    music.now[0] = (int16_t)(b[0] | b[1] << 8);
    music.now[1] = n == 4 ? (int16_t)(b[2] | b[3] << 8) : music.now[0];
    return true;
}

/* ---- mixing ------------------------------------------------------------------------------------ */

/* whether there is anything to hear */
static bool audible(void) {
    if (__atomic_load_n(&volume, __ATOMIC_RELAXED) <= 0) return false;
    if (music.f && __atomic_load_n(&music_on, __ATOMIC_RELAXED)) return true;
    for (int i = 0; i < SOUND_VOICES; i++)
        if (voices[i].used) return true;
    return false;
}

/* how loud at the volume steps 0..3 */
static const int EFFECT_GAIN[] = { 0, 20, 40, 80 };      /* of one 8 bit step */
static const int MUSIC_GAIN[] = { 0, 2000, 4000, 8000 }; /* of 32768 */

static int volume_step(void) {
    const int step = __atomic_load_n(&volume, __ATOMIC_RELAXED);
    return step < 0 ? 0 : step > 3 ? 3 : step;
}

/* Adds n frames of the effects at `rate` to sum; the voices move on. Called with mu held. */
static void mix_effects(int32_t *sum, int n, int rate) {
    const int gain = EFFECT_GAIN[volume_step()];
    for (int v = 0; v < SOUND_VOICES; v++) {
        voice *o = &voices[v];
        if (!o->used) continue;
        const pk_clip *c = &PK_CLIPS[o->sound];
        const uint64_t by = ((uint64_t)c->rate << 32) / (unsigned)rate;
        for (int i = 0; i < n; i++, o->pos += by) {
            const uint32_t at = (uint32_t)(o->pos >> 32);
            if (at >= c->len) {
                o->used = false;
                break;
            }
            const int x = (PK_PCM[c->at + at] - 128) * gain;
            sum[2 * i] += x;
            sum[2 * i + 1] += x;
        }
    }
}

/* The same for the music. Without mu: reading the file may take a while, and the game must not wait
 * for it in sound_play. */
static void mix_music(int32_t *sum, int n, int rate) {
    if (!music.f || !__atomic_load_n(&music_on, __ATOMIC_RELAXED)) return;
    const int gain = MUSIC_GAIN[volume_step()];
    const uint32_t by = (uint32_t)(((uint64_t)music.rate << 16) / (unsigned)rate);
    for (int i = 0; i < n; i++) {
        for (music.frac += by; music.frac >= 65536; music.frac -= 65536)
            if (!music_next()) {
                music_close();
                pthread_mutex_lock(&mu);
                stats.music = -1;
                pthread_mutex_unlock(&mu);
                return;
            }
        sum[2 * i] += music.now[0] * gain / 32768;
        sum[2 * i + 1] += music.now[1] * gain / 32768;
    }
}

/* the sum as samples for the card, never louder than LIMIT */
static void limit(const int32_t *sum, int16_t *out, int n, int channels) {
    for (int i = 0; i < n; i++) {
        for (int c = 0; c < channels; c++) {
            int x = channels == 1 ? (sum[2 * i] + sum[2 * i + 1]) / 2 : sum[2 * i + c];
            x = x > LIMIT ? LIMIT : x < -LIMIT ? -LIMIT : x;
            out[i * channels + c] = (int16_t)x;
        }
    }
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
                memset(voices, 0, sizeof voices);
                struct timespec until;
                clock_gettime(CLOCK_REALTIME, &until);
                until.tv_sec += 1;
                pthread_cond_timedwait(&cv, &mu, &until);
                continue;
            }
        }
        quiet = audible() ? 0 : quiet + PERIOD;
        memset(sum, 0, sizeof sum);
        mix_effects(sum, PERIOD, rate);
        pthread_mutex_unlock(&mu);
        mix_music(sum, PERIOD, rate);
        limit(sum, buf, PERIOD, channels);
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
                memset(voices, 0, sizeof voices);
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
    memset(voices, 0, sizeof voices);
    stats = (sound_stats){ .card = -1 };
    stats.music = music_open(music_file);
    if (stats.music > 0)
        vlog("sound: music %s, %d Hz, %d channels, %u s", music_file, music.rate, music.channels,
             music.len / ((unsigned)music.rate * (unsigned)music.channels * 2u));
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

/* puts a sound on a free voice, or on the one that has played longest */
static void start(int which) {
    int slot = 0;
    for (int i = 0; i < SOUND_VOICES; i++) {
        if (!voices[i].used) {
            slot = i;
            break;
        }
        if (voices[i].age < voices[slot].age) slot = i;
    }
    if (voices[slot].used) stats.stolen++;
    voices[slot] = (voice){ .sound = which, .used = true, .age = ++age };
    stats.played++;
}

void sound_play(int which) {
    if (!running || which < 0 || which >= PK_SOUNDS || __atomic_load_n(&volume, __ATOMIC_RELAXED) <= 0)
        return;
    pthread_mutex_lock(&mu);
    start(which);
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
}

sound_stats sound_report(void) {
    pthread_mutex_lock(&mu);
    const sound_stats s = stats;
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
    music_close();
}
