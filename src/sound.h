// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Sound on a USB sound card (headphones on the goggles' USB-C): effects from pack_data.c mixed
 * (mixer.h) with music from a file of your own on the goggles. Silent without a card.
 */
#ifndef FPV_INVADERS_SOUND_H
#define FPV_INVADERS_SOUND_H
#include <stdbool.h>
#include <stdint.h>
#include "pack.h"

/* what happened so far, for the log */
typedef struct {
    unsigned played, stolen, opens, underruns, errors;
    int card, rate, channels; /* card -1: none opened yet */
    int music;                /* 0 no file, 1 playing or ready, -1 a file that cannot be used */
    unsigned loops;           /* times the music started again */
    uint32_t music_at;        /* how far the music is, in bytes of its samples */
} sound_stats;

/* starts the player thread; cards: /proc/asound/cards, dir: /dev/snd,
 * music_file: WAV (16 bit PCM, mono or stereo), may be missing */
void sound_open(const char *cards, const char *dir, const char *music_file);
/* never blocks; which: PK_S_*; side: -100 left .. 0 middle .. 100 right */
void sound_play(int which, int side);
/* 0 off, 1 low, 2 medium (the start value), 3 high */
void sound_volume(int step);
void sound_music(bool on);
sound_stats sound_report(void);
void sound_close(void);
#endif
