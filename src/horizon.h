// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Where the horizon is in the picture. From the drone's pitch and roll, as the flight controller
 * writes them into its OSD (tilt.h), and between two of those readings from what the tracker sees.
 *
 * The two complement each other. The tracker is quick but adds up small errors, and it is blind in
 * a fast pan or in the dark. Pitch and roll come only about 12 times a second and late, but are
 * never off for long. What they say about up, down and roll is therefore used to
 *  - keep the horizon in place all the time,
 *  - carry the monsters on while the tracker is blind, together with the heading if the OSD shows it,
 *  - make up slowly for what the tracker has drifted.
 * They say nothing about flying sideways or forward: only the tracker sees that.
 *
 * Units: card px from the crosshair (the card's centre), x right, y down; angles in rad.
 */
#ifndef FPV_INVADERS_HORIZON_H
#define FPV_INVADERS_HORIZON_H
#include <stdbool.h>
#include <stdint.h>
#include "track.h"

/* The part of the camera's focal length in the card's width: 110.4 degrees across, the standard view
 * of DJI's O4 cameras (117.6 degrees from corner to corner) in 4:3 as in 16:9. */
#define HORIZON_FOCAL .3475f

/* What the flight controller says. */
typedef struct {
    bool valid, turned; /* pitch and roll are there; the heading too */
    float pitch, roll;  /* nose up, right side down */
    float heading;      /* clockwise, 0 .. 2 pi */
    uint64_t at;        /* when it was read (now_us) */
} attitude;

/* A straight line across the picture. A point p is dot(p, down) - drop px below it. */
typedef struct {
    float drop; /* how far it is below the crosshair, < 0 above */
    float lean; /* the direction of down: (sin lean, cos lean); > 0 with the right side of the drone down */
} horizon;

/* camera: how far the camera points up on the drone; focal: px */
horizon horizon_of(float pitch, float roll, float camera, float focal);
/* how far below the horizon the point x, y is, px; < 0 above */
float horizon_below(horizon z, float x, float y);

#define HORIZON_PAST     32
#define HORIZON_DELAYS   8 /* how late a reading may be: 0 .. 7 times */
#define HORIZON_DELAY_US 20000u

/* sums of the camera's own movement in the tracker's measure, rad: tilt up, turn to the right, lean */
typedef struct {
    float up, turn, lean;
} tilt_sum;

typedef struct {
    horizon now;
    bool real;  /* now comes from the flight controller, not from the assumption that it hovers */
    bool blind; /* the tracker is or was just now without a match */
    tilt_sum sum;
    struct {
        uint64_t at;
        tilt_sum sum;
    } past[HORIZON_PAST]; /* the sum at each of the last pictures */
    unsigned n;
    attitude last, before; /* the last two readings; the heading without the jump at north */
    tilt_sum speed;        /* between them, rad per second, in the tracker's measure */
    uint64_t blind_at;     /* when the tracker was last blind, 0: never */
    /* learned from comparing the two: */
    int delay;                  /* how late the readings are, in HORIZON_DELAY_US */
    float miss[HORIZON_DELAYS]; /* how badly they have fitted for each delay */
    float both, own;            /* sums for `gain`: tracker times readings, readings squared */
    float fit[2];               /* the same for the lean, where both should be equal; for the log */
    float gain;                 /* how much more than it is the tracker sees of a tilt: it judges by the whole
                                 * picture, and away from its middle everything moves faster */
    float wide;                 /* the same for a turn, worked out from it */
    float turn_seen;            /* the same as compared with the heading, for the log; 0: not yet */
    /* the last picture in which the tracker could be believed: turns are counted from there */
    uint64_t sure_at;
    float sure_turn, sure_heading;
    bool has_heading; /* sure_heading is known: a reading made after that picture has come */
} horizon_state;

/* One picture, taken at `now`. step: its movement in card px, known: whether the tracker saw it;
 * recognised: a remembered view put the monsters right. Returns the movement about the crosshair that
 * the tracker has missed and the readings make up for, card px. The horizon is then s->now. */
motion horizon_update(horizon_state *s, motion step, bool known, bool recognised, const attitude *a,
                      float camera, float focal, uint64_t now);

/* How far something is below the horizon as a share of its distance: what stays the same when the
 * drone turns and tilts on the spot. */
float horizon_slope(horizon z, float focal, float x, float y);
/* The point x, y moved up or down, across the horizon, to where it has this slope. */
void horizon_put(horizon z, float focal, float slope, float *x, float *y);
#endif
