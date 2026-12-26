// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * How the camera picture moved, from the picture alone: shift, roll and zoom. No depth: things at
 * different distances move differently, and one motion can only fit them on average.
 *
 * Units are "tracker px", the pixels of the reduced picture track_shrink makes (240x180 for the
 * 720x540 camera picture). Points are measured from the picture's centre.
 */
#ifndef FPV_INVADERS_TRACK_H
#define FPV_INVADERS_TRACK_H
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#define T_MAX_W 240
#define T_MAX_H 200
#define T_LEVELS 3                       /* picture pyramid: full, half, quarter */
#define T_PIXELS (T_MAX_W * T_MAX_H + T_MAX_W * T_MAX_H / 4 + T_MAX_W * T_MAX_H / 16)
#define T_CORNERS 48
#define T_PLACES 16                      /* remembered views */

/* a point p, measured from the picture's centre, moves to (a+ib)*p + (tx+i*ty) */
typedef struct { float a, b, tx, ty; } motion;

static inline motion motion_still(void) { return (motion){ 1, 0, 0, 0 }; }
/* first m1, then m2 */
static inline motion motion_then(motion m1, motion m2) {
    return (motion){ m2.a * m1.a - m2.b * m1.b, m2.a * m1.b + m2.b * m1.a,
                     m2.a * m1.tx - m2.b * m1.ty + m2.tx, m2.b * m1.tx + m2.a * m1.ty + m2.ty };
}
static inline motion motion_inverse(motion m) {
    const float n = m.a * m.a + m.b * m.b;
    const motion r = { m.a / n, -m.b / n, 0, 0 };
    return (motion){ r.a, r.b, -(r.a * m.tx - r.b * m.ty), -(r.b * m.tx + r.a * m.ty) };
}

/* Radial lens model, k1 as a share at the picture's corner (radius: half diagonal). k1 0: none. */
static inline void lens_undo(float k1, float radius, float *x, float *y) {
    const float s = 1 + k1 * (*x * *x + *y * *y) / (radius * radius);
    *x *= s, *y *= s;
}
static inline void lens_redo(float k1, float radius, float *x, float *y) {
    const float want = sqrtf(*x * *x + *y * *y);
    if (k1 == 0 || want == 0) return;
    float r = want;                                      /* Newton: r * (1 + k1 r^2/R^2) = want */
    for (int i = 0; i < 8; i++) {
        const float q = k1 * (r * r) / (radius * radius);
        float slope = 1 + 3 * q;
        if (slope < 0.2f) slope = 0.2f;
        r -= (r * (1 + q) - want) / slope;
    }
    *x *= r / want, *y *= r / want;
}
/* where the point shown at x, y (from the centre) is shown after the camera moved by m */
static inline void motion_point(motion m, float k1, float radius, float *x, float *y) {
    if (k1 != 0) lens_undo(k1, radius, x, y);
    const float u = m.a * *x - m.b * *y + m.tx, v = m.b * *x + m.a * *y + m.ty;
    *x = u, *y = v;
    if (k1 != 0) lens_redo(k1, radius, x, y);
}

/* a distinctive point in a reference view, px from its top left */
typedef struct { float x, y; } t_corner;

/* one remembered view */
typedef struct {
    unsigned serial;                     /* 0: unused; new for every new view in this slot */
    unsigned long used_at;
    motion pose;                         /* from the first picture to this one, as estimated */
    int corners;                         /* how many of c are set */
    t_corner c[T_CORNERS];
    uint8_t pix[T_PIXELS];               /* its picture pyramid */
} t_place;

typedef struct {
    /* settings; 0 is the plain case */
    float k1;                            /* lens correction */
    bool no_memory;                      /* keep only the current view */
    /* what the last step did */
    int place;                           /* current reference view */
    unsigned serial;                     /* its serial */
    motion key_to_prev;                  /* from the reference view to the last picture */
    bool returned;                       /* a remembered view was recognised again */
    /* state */
    int w, h;                            /* size of the pictures */
    bool have;                           /* there is a previous picture */
    int lost;                            /* pictures in a row without a match */
    unsigned next_serial, next_try;      /* next_try: where the search through places goes on */
    unsigned long steps;                 /* pictures seen */
    t_place places[T_PLACES];
    uint8_t cur[T_PIXELS], prev[T_PIXELS]; /* pyramids of this and the last picture */
} tracker;

/* Box-average by a whole factor so the result fits T_MAX_W x T_MAX_H. Returns the factor. */
int track_shrink(const uint8_t *y, int w, int h, uint8_t *out, int *ow, int *oh);
void track_reset(tracker *t);            /* forgets everything but the settings */
/* step: motion from the previous picture to this one (identity when unknown). true: it is known. */
bool track_step(tracker *t, const uint8_t *img, int w, int h, motion *step);
int track_places(const tracker *t);      /* remembered views */
#endif
