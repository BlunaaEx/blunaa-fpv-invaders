// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * See record.h. One thread does everything that touches the card. The game only leaves notes for it:
 * when the file begins and which sound was heard when. So a slow card never holds up a picture, and
 * the sounds are in their places to the sample however late the thread gets to them.
 */
#include "record.h"
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>
#include "bridge.h"
#include "clock.h"
#include "dvr.h"
#include "mixer.h"
#include "sound.h"
#include "thread.h"

#define RATE    48000
#define FOLDER  "FPV_INVADERS"
#define TICK_US 100000u  /* the thread's step while it writes */
#define LOOK_US 500000u  /* how often the card is looked at */
#define LAG_US  60000u   /* what is newer than this waits: its sounds may not all be noted yet */
#define SAVE_US 2000000u /* how often the file's header is brought up to date */
#define BLOCK   1024     /* pairs mixed at a time */
#define NOTES   128      /* sounds noted between two steps */
#define HEADER  44
#define BEEP    (RATE / 10) /* length of the beep, pairs */

/* the same balance as in sound.c, and a quarter louder than its loudest: here are no ears to spare,
 * but several sounds at once have to stay below the limit of the samples */
#define EFFECT_GAIN 75
#define MUSIC_GAIN  10000 /* of 32768 */

#ifndef MIN_FREE
#define MIN_FREE 100000000u /* bytes the card keeps free, for the video */
#endif
#ifndef MOST_BYTES
#define MOST_BYTES 2000000000u /* of sound in one file; players take the size as a signed number */
#endif

typedef struct {
    int which, side;
    uint64_t at;
} note;

/* shared by the game and the thread, under mu */
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static bool quit;
static bool armed;     /* a file is open and waits for its first picture */
static uint64_t start; /* the time of that picture, 0: not yet */
static note notes[NOTES];
static int noted;
static record_state state;

static int when = RECORD_OFF, music_on = 1; /* atomic */

static pthread_t thread;
static bool running;
static const char *card;

/* the file being written; the thread's own */
typedef struct {
    int fd; /* -1: none */
    char name[96];
    int channels;
    uint64_t start;  /* 0: the game has not begun it yet */
    uint64_t frames; /* written */
    uint64_t saved;  /* when the header was last brought up to date */
    mix_effects heard;
    note todo[NOTES]; /* sounds not started yet, in order */
    int waiting;
} tape;
static mix_music music; /* the thread's too */

/* ---- the file ------------------------------------------------------------------------------------ */

static void put_le(uint8_t *p, uint32_t v, int n) {
    for (int i = 0; i < n; i++) p[i] = (uint8_t)(v >> (8 * i));
}

static void header(uint8_t h[HEADER], int channels, uint32_t bytes) {
    enum { RIFF = 0x46464952, WAVE = 0x45564157, FMT = 0x20746D66, DATA = 0x61746164 }; /* the words */
    const uint32_t wide = (uint32_t)channels;
    put_le(h, RIFF, 4);
    put_le(h + 4, HEADER - 8 + bytes, 4);
    put_le(h + 8, WAVE, 4);
    put_le(h + 12, FMT, 4);
    put_le(h + 16, 16, 4);
    put_le(h + 20, 1, 2); /* PCM */
    put_le(h + 22, wide, 2);
    put_le(h + 24, RATE, 4);
    put_le(h + 28, RATE * wide * 2, 4);
    put_le(h + 32, wide * 2, 2);
    put_le(h + 34, 16, 2);
    put_le(h + 36, DATA, 4);
    put_le(h + 40, bytes, 4);
}

static uint32_t tape_bytes(const tape *t) { return (uint32_t)(t->frames * (uint64_t)t->channels * 2); }

/* so that the file plays up to here if the goggles go off now */
static bool save_header(const tape *t) {
    uint8_t h[HEADER];
    header(h, t->channels, tape_bytes(t));
    return pwrite(t->fd, h, HEADER, 0) == HEADER;
}

static bool write_all(int fd, const void *data, size_t n) {
    const char *p = data;
    while (n) {
        const ssize_t w = write(fd, p, n);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) {
            if (!w) errno = ENOSPC;
            return false;
        }
        p += w;
        n -= (size_t)w;
    }
    return true;
}

/* Creates <card>/FPV_INVADERS/<stem>.wav, or <stem>_2.wav and so on where that exists. */
static bool tape_open(tape *t, const char *stem) {
    char path[500];
    *t = (tape){ .fd = -1, .channels = music.f && music.channels == 2 ? 2 : 1 };
    snprintf(path, sizeof path, "%s/%s", card, FOLDER);
    if (mkdir(path, 0755) && errno != EEXIST) return false;
    for (int i = 1; t->fd < 0 && i <= 999; i++) {
        if (i == 1)
            snprintf(t->name, sizeof t->name, "%.60s.wav", stem);
        else
            snprintf(t->name, sizeof t->name, "%.60s_%d.wav", stem, i);
        snprintf(path, sizeof path, "%s/%s/%s", card, FOLDER, t->name);
        t->fd = open(path, O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
        if (t->fd < 0 && errno != EEXIST) return false;
    }
    if (t->fd < 0) return false;
    uint8_t h[HEADER];
    header(h, t->channels, 0);
    if (write_all(t->fd, h, HEADER)) return true;
    const int e = errno;
    close(t->fd);
    t->fd = -1;
    errno = e;
    return false;
}

/* ---- mixing -------------------------------------------------------------------------------------- */

/* the pair of the file that belongs to a time */
static uint64_t frame_of(const tape *t, uint64_t at) {
    return at <= t->start ? 0 : (at - t->start) * RATE / 1000000u;
}

/* The next n pairs, at most BLOCK. The sounds in them have been started. */
static void mix_block(tape *t, int16_t *out, int n) {
    static int32_t sum[BLOCK * 2];
    memset(sum, 0, (size_t)n * 2 * sizeof *sum);
    for (int i = 0; i < n && t->frames + (uint64_t)i < BEEP; i++) {
        const float turn = (float)(t->frames + (uint64_t)i) / 48.0f; /* 1000 Hz */
        const int32_t x = (int32_t)(12000 * sinf(6.2831853f * (turn - floorf(turn))));
        sum[2 * i] += x;
        sum[2 * i + 1] += x;
    }
    effects_add(&t->heard, sum, n, RATE, EFFECT_GAIN);
    if (__atomic_load_n(&music_on, __ATOMIC_RELAXED)) (void)music_add(&music, sum, n, RATE, MUSIC_GAIN);
    mix_limit(sum, out, n, t->channels, 32767);
}

/* Mixes and writes up to the pair `until`. false: the card takes no more. */
static bool tape_roll(tape *t, uint64_t until) {
    static int16_t out[BLOCK * 2];
    while (t->frames < until) {
        uint64_t n = until - t->frames;
        if (n > BLOCK) n = BLOCK;
        int due = 0;
        for (; due < t->waiting; due++) { /* up to the next sound */
            const uint64_t at = frame_of(t, t->todo[due].at);
            if (at > t->frames) {
                if (at - t->frames < n) n = at - t->frames;
                break;
            }
            effects_start(&t->heard, t->todo[due].which, t->todo[due].side);
        }
        t->waiting -= due;
        memmove(t->todo, t->todo + due, (size_t)t->waiting * sizeof *t->todo);
        mix_block(t, out, (int)n);
        if (!write_all(t->fd, out, (size_t)n * (size_t)t->channels * 2)) return false;
        t->frames += n;
    }
    return true;
}

/* ---- the thread ---------------------------------------------------------------------------------- */

/* Closes the file; why: for the log. One without any sound is removed again. */
static void tape_finish(tape *t, const char *why) {
    if (t->fd < 0) return;
    pthread_mutex_lock(&mu);
    armed = false;
    start = 0;
    noted = 0;
    *state.file = 0;
    pthread_mutex_unlock(&mu);
    if (!t->frames) {
        char path[500];
        snprintf(path, sizeof path, "%s/%s/%s", card, FOLDER, t->name);
        unlink(path);
        vlog("recording: %s: %s, no picture of the game in it", t->name, why);
    } else {
        const bool ok = save_header(t) && fsync(t->fd) == 0;
        vlog("recording: %s: %s, %.1f s of sound%s", t->name, why, (double)t->frames / RATE,
             ok ? "" : ", could not be finished");
    }
    close(t->fd);
    t->fd = -1;
}

/* Opens a file and lets the game begin it. false: not to be had, which is logged. */
static bool tape_begin(tape *t, const char *stem) {
    struct statvfs v;
    if (statvfs(card, &v) == 0 && (uint64_t)v.f_bavail * v.f_frsize < MIN_FREE) {
        vlog("recording: no sound for %s: the SD card is nearly full", stem);
        return false;
    }
    if (!tape_open(t, stem)) {
        vlog("recording: no sound for %s, error: %s", stem, strerror(errno));
        return false;
    }
    vlog("recording: sound goes to %s/%s, %d Hz, %d channels", FOLDER, t->name, RATE, t->channels);
    pthread_mutex_lock(&mu);
    armed = true;
    start = 0;
    noted = 0;
    state.files++;
    memcpy(state.file, t->name, sizeof state.file);
    state.seconds = 0;
    pthread_mutex_unlock(&mu);
    return true;
}

/* Fetches the game's notes and writes what is due. last: up to this moment. false: it has ended. */
static bool tape_step(tape *t, bool last) {
    pthread_mutex_lock(&mu);
    const uint64_t now = clock_us();
    const bool begun = start && !t->start;
    t->start = start;
    for (int i = 0; i < noted && t->waiting < NOTES; i++) t->todo[t->waiting++] = notes[i];
    noted = 0;
    pthread_mutex_unlock(&mu);
    if (!t->start) return true;
    if (begun) { /* the music goes on where it is in the headphones */
        music_seek(&music, sound_report().music_at);
        t->saved = now;
    }
    const uint64_t until = last ? now : now - LAG_US;
    if (!tape_roll(t, frame_of(t, until))) {
        vlog("recording: error writing %s: %s", t->name, strerror(errno));
        tape_finish(t, "ended early");
        return false;
    }
    pthread_mutex_lock(&mu);
    state.seconds = (float)t->frames / RATE;
    pthread_mutex_unlock(&mu);
    if (last || now - t->saved < SAVE_US) return true;
    t->saved = now;
    struct statvfs v;
    if (!save_header(t) || (fstatvfs(t->fd, &v) == 0 && (uint64_t)v.f_bavail * v.f_frsize < MIN_FREE)) {
        tape_finish(t, "ended early, the SD card is nearly full");
        return false;
    }
    if (tape_bytes(t) > MOST_BYTES) {
        tape_finish(t, "ended, it is as long as a file can be");
        return false;
    }
    return true;
}

/* Looks at the card and begins or ends a file accordingly. */
static void look(dvr *d, tape *t, int *was) {
    const int want = __atomic_load_n(&when, __ATOMIC_RELAXED);
    const bool had = d->card;
    const dvr_change change = dvr_look(d, card, clock_us());
    pthread_mutex_lock(&mu);
    state.card = d->card;
    state.filming = d->running;
    memcpy(state.video, d->name, sizeof state.video);
    state.video_size = d->size;
    pthread_mutex_unlock(&mu);
    const bool changed = want != *was;
    *was = want;
    if (t->fd >= 0 && (changed || !d->card || (want == RECORD_DVR && change != DVR_SAME))) {
        if (d->card && !tape_step(t, true)) return;
        tape_finish(t, changed ? "setting changed" : d->card ? "video ended" : "SD card gone");
    }
    if (t->fd >= 0 || !d->card) return;
    char stem[64] = "GAME";
    if (want == RECORD_DVR && (change == DVR_STARTED || (changed && d->running)))
        dvr_stem(d, stem, sizeof stem);
    else if (want != RECORD_GAME || (!changed && had)) /* once per card: not again after an error */
        return;
    (void)tape_begin(t, stem);
}

static void *run(void *arg) {
    (void)arg;
    thread_name("recording");
    static tape t; /* large */
    dvr d = { 0 };
    int was = RECORD_OFF;
    uint64_t looked = 0;
    t.fd = -1;
    pthread_mutex_lock(&mu);
    while (!quit) {
        pthread_mutex_unlock(&mu);
        const bool idle = __atomic_load_n(&when, __ATOMIC_RELAXED) == RECORD_OFF && t.fd < 0;
        if (t.fd >= 0) (void)tape_step(&t, false);
        if (idle) { /* what is on the card by the time it is switched on is old */
            was = RECORD_OFF;
            d = (dvr){ 0 };
        } else if (clock_us() - looked >= LOOK_US) {
            looked = clock_us();
            look(&d, &t, &was);
        }
        struct timespec until;
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_nsec += (t.fd >= 0 ? TICK_US : LOOK_US) * 1000;
        until.tv_sec += until.tv_nsec / 1000000000;
        until.tv_nsec %= 1000000000;
        pthread_mutex_lock(&mu);
        if (!quit) pthread_cond_timedwait(&cv, &mu, &until);
    }
    pthread_mutex_unlock(&mu);
    if (t.fd >= 0 && tape_step(&t, true)) tape_finish(&t, "game ended");
    return NULL;
}

/* ---- called by the game -------------------------------------------------------------------------- */

void record_open(const char *card_path, const char *music_file) {
    card = card_path;
    quit = armed = false;
    start = 0;
    noted = 0;
    state = (record_state){ 0 };
    (void)music_open(&music, music_file); /* what is wrong with it has been logged by sound_open */
    running = pthread_create(&thread, NULL, run, NULL) == 0;
}

void record_when(int w) { __atomic_store_n(&when, w, __ATOMIC_RELAXED); }
void record_music(bool on) { __atomic_store_n(&music_on, on, __ATOMIC_RELAXED); }

bool record_mark(uint64_t now) {
    pthread_mutex_lock(&mu);
    const bool begins = armed && !start;
    if (begins) start = now;
    pthread_mutex_unlock(&mu);
    return begins;
}

void record_play(int which, int side, uint64_t now) {
    if (which < 0 || which >= PK_SOUNDS) return;
    pthread_mutex_lock(&mu);
    if (start) {
        if (noted < NOTES)
            notes[noted++] = (note){ which, side, now };
        else
            state.dropped++;
    }
    pthread_mutex_unlock(&mu);
}

record_state record_report(void) {
    pthread_mutex_lock(&mu);
    record_state s = state;
    pthread_mutex_unlock(&mu);
    s.when = __atomic_load_n(&when, __ATOMIC_RELAXED);
    return s;
}

void record_close(void) {
    if (!running) return;
    pthread_mutex_lock(&mu);
    quit = true;
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mu);
    pthread_join(thread, NULL);
    running = false;
    music_close(&music);
}
