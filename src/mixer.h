// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Mixing sound: the effects of pack_data.c and an endless WAV file. Knows no devices and no
 * threads; sound.c mixes for the headphones with it, record.c for a file. Each keeps its own state.
 *
 * Sums are stereo pairs of 32 bit, so that nothing overflows before mix_limit().
 */
#ifndef FPV_INVADERS_MIXER_H
#define FPV_INVADERS_MIXER_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "pack.h"

#define MIX_VOICES \
    8 /* effects at once; one more takes the place of an older one of its own or of the oldest */

/* The effects being heard. Start with all zero. */
typedef struct {
    struct {
        int sound;
        int left, right; /* loudness on each side, of 256 */
        uint64_t pos;    /* 32.32 samples of the clip */
        bool used;
        unsigned age;
    } v[MIX_VOICES];
    unsigned age, played, stolen; /* the last two: since the start, for the log */
} mix_effects;

/* Starts a sound (PK_S_*) on a free voice, or on the one that has played longest. side: where it is
 * heard, -100 left .. 0 middle .. 100 right; the near ear hears it in full, the far ear less, never
 * nothing: that is unpleasant in headphones. */
void effects_start(mix_effects *e, int which, int side);
void effects_stop(mix_effects *e); /* all of them; the counters stay */
bool effects_heard(const mix_effects *e);
/* Adds n pairs at `rate` to sum and moves on. gain: of one 8 bit step. */
void effects_add(mix_effects *e, int32_t *sum, int n, int rate, int gain);

/* A WAV file played in a loop. */
typedef struct {
    FILE *f;
    long from;          /* where its samples start */
    uint32_t len, left; /* bytes of samples; not yet taken */
    int rate, channels;
    uint32_t frac;           /* 16.16 position between `now` and `next` */
    int16_t now[2], next[2]; /* the two samples around the position */
    bool primed;             /* they are read */
    unsigned loops;          /* times it started again */
    uint8_t chunk[4096];     /* read ahead: at..have is still to be taken */
    size_t at, have;
} mix_music;

/* 1: ready to play, 0: no such file, -1: not a WAV file of 16 bit PCM in mono or stereo */
int music_open(mix_music *m, const char *path);
void music_close(mix_music *m);
/* the length of one round in seconds, 0: no file */
unsigned music_seconds(const mix_music *m);
/* how far it is, in bytes of samples, and going there */
uint32_t music_at(const mix_music *m);
void music_seek(mix_music *m, uint32_t at);
/* Adds n pairs at `rate` to sum and moves on. gain: of 32768. false: the file cannot be read any
 * more and is closed. May block for as long as reading the file does. */
bool music_add(mix_music *m, int32_t *sum, int n, int rate, int gain);

/* n pairs of the sum as 16 bit samples for 1 or 2 channels, none beyond +-most */
void mix_limit(const int32_t *sum, int16_t *out, int n, int channels, int most);
#endif
