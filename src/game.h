// SPDX-License-Identifier: AGPL-3.0-or-later
/* Game and renderer: no device calls, so it runs in the host tests. */
#ifndef FPV_INVADERS_GAME_H
#define FPV_INVADERS_GAME_H
#include <stdbool.h>
#include <stdint.h>
#include "track.h"

#define G_ALIENS 6                   /* slots; at most G_LIVE are alive at once */
#define G_LIVE 3
#define G_HP 3
#define G_MAG 8
#define G_GROW_US 400000u            /* a new alien grows this long and cannot be hit */
#define G_AIM_US 250000u             /* crosshair this long on an alien before the first shot */
#define G_SHOT_US 300000u            /* between two shots */
#define G_RELOAD_US 1500000u
#define G_BURST_US 500000u
#define G_SPAWN_US 2000000u
#define G_AWAY_US 8000000u           /* out of sight this long: gone */
#define G_POINTS 100

typedef struct {
    float x, y, size;                /* centre and width on the card, px */
    uint64_t born, hit_at, died, away;
    int hp;
    bool used;
} g_alien;

typedef struct {
    g_alien a[G_ALIENS];
    int target;                      /* alien under the crosshair, -1 none */
    uint64_t aim_since, shot_at, reload_at, next_spawn;
    int ammo;
    unsigned kills, shots, hits, spawned;
    uint32_t rng;
    bool tracking;
} game;

void game_init(game *g, uint32_t seed);
/* the camera moved by m (track.h, in tracker px); k: card px per tracker px */
void game_move(game *g, motion m, float k, int card_w, int card_h);
void game_step(game *g, uint64_t now, int card_w, int card_h);
/* straight-alpha BGRA (0xAARRGGBB), clears the card first */
void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h);
/* Call after allocating a new canvas. */
void game_canvas_reset(void);
/* Tiles (gfx.h) that may differ from the picture before the last game_draw. */
const uint8_t *game_changed(void);
/* A small fixed picture shown first: the mod is on and the goggles show its card. */
void game_draw_testcard(uint32_t *px, int w, int h);
#endif
