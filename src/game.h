// SPDX-License-Identifier: AGPL-3.0-or-later
/* Game and renderer: no device calls, so it runs in the host tests. */
#ifndef FPV_INVADERS_GAME_H
#define FPV_INVADERS_GAME_H
#include <stdbool.h>
#include <stdint.h>
#include "ar_tags.h"

#define G_MARKERS 4                  /* AprilTag 36h11, ids 0..3 */
#define G_HOLD_US 300000u            /* a monster stays this long after its marker was last read */
#define G_AIM_US 300000u             /* crosshair this long on a monster = one shot */
#define G_HP 3
#define G_RESPAWN_US 3000000u

typedef struct {
    float x, y, size;                /* centre and edge length on the card, px */
    uint64_t seen, dead_until, hit_at;
    int hp;
    bool placed;
} g_monster;

typedef struct {
    g_monster m[G_MARKERS];
    int target;                      /* monster under the crosshair, -1 none */
    uint64_t aim_since;
    unsigned kills;
} game;

void game_init(game *g);
/* tags in frame pixels; scale: card pixels per frame pixel */
void game_step(game *g, uint64_t now, const ar_tag *t, int n, float scale, int card_w, int card_h);
/* straight-alpha BGRA (0xAARRGGBB), clears the card first */
void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h);
/* A small fixed picture shown first: tells whether the goggles show any card at all. */
void game_draw_testcard(uint32_t *px, int w, int h);
/* grey picture at half size into a stride-480 buffer the marker search can read safely */
void half_picture(const uint8_t *y, int w, int h, uint8_t *half, int *hw, int *hh);
#define G_HALF_STRIDE 480
#define G_HALF_H 300
#endif
