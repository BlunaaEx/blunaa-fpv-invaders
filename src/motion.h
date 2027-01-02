// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Keeps how the picture moved during the last minutes and writes it to a file for the support report, so
 * that the look-ahead can be adjusted to real flights (tools/read_motion.py) instead of computed ones. Only
 * numbers of movement and time: no picture, no place. It stays in memory while the game runs and is
 * written when the video ends or the game is switched off, to spare the goggles' flash. After fr0gOS
 * (motion.txt), which adjusts its own that way. Main thread only.
 */
#ifndef FPV_INVADERS_MOTION_H
#define FPV_INVADERS_MOTION_H
#include <stdbool.h>
#include <stdint.h>
#include "horizon.h"
#include "track.h"

#define MOTION_ROWS 5400 /* three minutes at 30 pictures a second */

enum {
    MOTION_KNOWN = 1,    /* the tracker followed this picture */
    MOTION_ROUGH = 2,    /* only its shift as a whole */
    MOTION_RETURNED = 4, /* an earlier view was recognised */
    MOTION_DISPLAY = 8,  /* the picture came from the display (source.h) */
    MOTION_GROUND = 16,  /* the ground under the monster was found */
};

typedef struct {
    uint64_t at;          /* when the picture was taken over, us */
    motion step;          /* its movement since the one before, tracker px */
    int flags;            /* MOTION_* */
    int age_us;           /* how long it had been on the screen then */
    int track_us;         /* how long following it took */
    int late_us;          /* from then until what was drawn for it was handed over */
    const attitude *tilt; /* the drone's, or NULL */
    float dx, dy;         /* what the ground added, tracker px */
} motion_row;

/* What the game worked with, so that the flight can be played again (tools/replay_flight.py). */
typedef struct {
    int w, h;    /* the card, px */
    float k;     /* card px per tracker px */
    int camera;  /* settings: Camera angle, */
    int display; /* ... the delay that was added to the look-ahead, ms, */
    int level;   /* ... Difficulty (G_EASY ..), */
    int aim;     /* ... Aim */
    int predict, soft, lens;
} motion_with;

void motion_keep(const motion_row *r, const motion_with *with);
/* Writes what there is to path and starts afresh; an older file there becomes older. false: nothing to
 * write, or it cannot be written. */
bool motion_write(const char *path, const char *older);
/* Forgets everything: the setting is off. */
void motion_forget(void);
#endif
