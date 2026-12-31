// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Keeps a monster on the piece of ground it stands on. The tracker (track.h) knows one movement for the
 * whole picture; when the drone flies sideways or forward, what is near moves more than what is far, and a
 * monster placed by the tracker slides over the ground. So the ground right at its feet is watched too:
 * three small patches of the reduced picture, side by side at the same distance, are looked for in every
 * new picture near where they should be.
 *
 * A patch is compared with what it looked like when it was taken, not with the last picture, so that small
 * errors do not add up; how the drone has rolled and come closer since is worked in. It is taken anew when it
 * looks different all the same: seen from another side, or in other light.
 *
 * Units are tracker px, here from the picture's top left.
 */
#ifndef FPV_INVADERS_GROUND_H
#define FPV_INVADERS_GROUND_H
#include <stdbool.h>
#include <stdint.h>

#define GROUND_SPOTS 3
#define GROUND_W     24 /* a patch: about the feet of a monster of medium size */
#define GROUND_H     20
#define GROUND_ROOM  44 /* so much is kept around it, each way */

/* The reduced picture (camera.h). */
typedef struct {
    const uint8_t *px; /* grey, w x h; NULL: there is none */
    int w, h;
} ground_view;

/* Where something stands. */
typedef struct {
    float x, y; /* the point on the ground */
    float size; /* of what stands there */
    float lean; /* direction of down as in horizon.h, any zero: only its changes count */
} ground_point;

typedef struct {
    bool have;
    int missing;       /* pictures in a row in which it was not found */
    float along, down; /* its middle, from the point on the ground, in sizes */
    float size, lean;  /* those of the monster when it was taken */
    uint8_t px[GROUND_ROOM][GROUND_ROOM];
} ground_spot;

typedef struct {
    ground_spot spot[GROUND_SPOTS];
    bool held;    /* the last picture showed where the ground is, or the patches were taken from it */
    bool guessed; /* the patches were taken anew after nothing was found: they keep the monster where it is,
                       * but whether that is the right place is not known */
    float dx, dy; /* what the last picture added to the tracker's movement */
    unsigned looked, found, taken; /* for the log: since it was last read */
    float moved;                   /* sum of the lengths of dx, dy */
} ground;

/* Something else is watched from now on. */
void ground_forget(ground *g);
/* The point went for a walk: `along` sizes to the right and `down` sizes down over the ground. */
void ground_walk(ground *g, float along, float down);
/* Looks for the patches. at: where the ground point should be by now; put right when the answer is true. `step`:
 * how far that has moved in the picture since the last one. sure: the tracker followed this picture. */
bool ground_follow(ground *g, ground_view v, ground_point *at, float step_x, float step_y, bool sure);
#endif
