// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * One sighting applied to the game world: move the monsters with the picture, note or restore
 * their places, look ahead by the delay, run the rules and play the sounds that follow.
 * The settings go to both sides separately, in main.c.
 */
#ifndef FPV_INVADERS_FRAME_H
#define FPV_INVADERS_FRAME_H
#include "camera.h"
#include "game.h"
#include "ground.h"
#include "horizon.h"
#include "light.h"
#include "predict.h"

#define FRAME_LOST_US 500000u /* "LOST" is shown only after this long without tracking */

/* What has to be remembered from one picture to the next. Start with all zero. */
typedef struct {
    predictor pre;            /* the last movement, for the look-ahead */
    unsigned last_serial;     /* reference view of the last picture */
    uint64_t idle_at;         /* when the idling saw was last heard */
    bool losing;              /* the picture is not being followed */
    uint64_t lost_at;         /* since when */
    horizon_state level;      /* where the horizon is */
    float camera;             /* setting: how far the camera points up on the drone, rad */
    ground under;             /* the ground under the living monster */
    uint64_t whose;           /* when that appeared */
    float turned;             /* how far the picture has turned so far, rad */
    lighting lit;             /* the light it is in */
    bool no_ground, no_light; /* settings: do without the two */
} follower;

/* v: a sighting with a picture (kind 1); now: the time; dt_us: since the previous picture was
 * taken, 0 unknown; latency_us: from camera picture to the screen, as far as known: the measured
 * average up to the overlay card plus the set display delay; w x h: the card;
 * k: card px per tracker px; flight: the drone's attitude, NULL or not valid: not known;
 * pic: the reduced picture itself, NULL: not there any more. */
void frame_update(game *g, follower *f, const sighting *v, uint64_t now, uint64_t dt_us, uint64_t latency_us,
                  float k, int w, int h, const attitude *flight, const picture *pic);
#endif
