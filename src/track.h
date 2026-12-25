// SPDX-License-Identifier: AGPL-3.0-or-later
/* How the camera picture moved, from the picture alone: shift, roll and zoom. */
#ifndef FPV_INVADERS_TRACK_H
#define FPV_INVADERS_TRACK_H
#include <stdbool.h>
#include <stdint.h>

#define T_MAX_W 240
#define T_MAX_H 200

/* a point p, measured from the picture's centre, moves to (a+ib)*p + (tx+i*ty) */
typedef struct { float a, b, tx, ty; } motion;

typedef struct {
    int w, h;
    bool have;
    motion key_to_prev;                  /* from the kept reference picture to the last one */
    uint8_t key[T_MAX_W * T_MAX_H], prev[T_MAX_W * T_MAX_H];
} tracker;

/* Box-average by a whole factor so the result fits T_MAX_W x T_MAX_H. Returns the factor. */
int track_shrink(const uint8_t *y, int w, int h, uint8_t *out, int *ow, int *oh);
void track_reset(tracker *t);
/* step: motion from the previous picture to this one (identity when unknown). true: it is known. */
bool track_step(tracker *t, const uint8_t *img, int w, int h, motion *step);
#endif
