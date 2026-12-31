// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The light a monster stands in, taken from the video around it (light_map, camera.h), so that it looks less
 * stuck on: darker in the shade, brighter in the sun, with a touch of the colour of what is around it. It never
 * gets so dark that it cannot be seen, and it changes slowly.
 */
#ifndef FPV_INVADERS_LIGHT_H
#define FPV_INVADERS_LIGHT_H
#include <stdbool.h>
#include <stdint.h>
#include "camera.h"

typedef struct {
    bool set;
    float now[3];     /* how much of its blue, green and red is shown */
    uint8_t shade[3]; /* the same in sixteenths; changes only when it is worth drawing the monster again */
} lighting;

/* x, y: the middle of the monster as a share of the picture, 0..1; size: likewise, of its height.
 * dt_us: since the last picture; 0 unknown. */
void light_step(lighting *l, const light_map *m, float x, float y, float size, uint64_t dt_us);
#endif
