// SPDX-License-Identifier: AGPL-3.0-or-later
/* Game and renderer: no device calls, so it runs in the host tests. */
#ifndef FPV_INVADERS_GAME_H
#define FPV_INVADERS_GAME_H
#include <stdbool.h>
#include <stdint.h>
#include "track.h"

#define G_ALIENS 6                   /* slots: the living one and those still bursting */
#define G_LIVE 1                     /* one monster at a time */
#define G_PAUSE_MIN_US 3000000u      /* after one is gone, this long to the next, */
#define G_PAUSE_MAX_US 6000000u      /* ... up to this long */
#define G_NEVER UINT64_MAX           /* next_spawn: none will come (tests) */
#define G_HP 3
#define G_MAG 8
#define G_GROW_US 400000u            /* a new alien grows this long and cannot be hit */
#define G_AIM_US 250000u             /* crosshair this long on an alien before the first shot */
#define G_SHOT_US 300000u            /* between two shots */
#define G_RELOAD_US 1500000u
#define G_BURST_US 500000u
#define G_SPAWN_US 2000000u          /* the first one comes after half of this */
#define G_AWAY_US 8000000u           /* out of sight this long: a new one may come in its place */
#define G_FORGET_US 60000000u        /* out of sight this long: gone */
#define G_POINTS 100                /* per normal alien; heavier ones count 3 and 6 times */
#define G_WEAPONS 3
#define G_KINDS 5                    /* 0..2 normal, 3 brute, 4 overlord */
#define G_BRUTE_HP 6
#define G_LORD_HP 12
#define G_BANNER_US 2500000u
/* the monsters turn while the drone flies sideways; speeds in card widths per second */
#define G_TURN_ON .12f               /* faster than this: show a turned view */
#define G_TURN_OFF .05f              /* slower than this: front view again */
#define G_TURN_SMOOTH_US 250000.0f   /* the speed is averaged over about this */

typedef struct {
    const char *name;
    int damage, mag;
    unsigned from_kills;             /* unlocked after this many kills */
    uint64_t shot_us, reload_us;
    uint32_t colour;
} g_weapon;
extern const g_weapon G_ARMS[G_WEAPONS];

typedef struct {
    float x, y, size;                /* centre and width on the card, px */
    uint64_t born, hit_at, died, away;
    int hp, max_hp, kind;
    bool used;
    struct { unsigned serial; float x, y, size; } home[T_PLACES];   /* where it was in each remembered view */
} g_alien;

typedef struct {
    g_alien a[G_ALIENS];
    int target;                      /* alien under the crosshair, -1 none */
    uint64_t aim_since, shot_at, reload_at, next_spawn;
    int ammo, weapon;
    uint64_t unlocked_at;            /* when the last new weapon came, 0: none yet */
    unsigned kills, score, shots, hits, spawned;
    uint32_t rng;
    bool tracking;
    bool occupied;                   /* a monster is there; the pause starts when it goes */
    float k1;                        /* lens correction, as the tracker's */
    motion lead;                     /* movement expected until the picture is shown, card px */
    bool led;                        /* lead is in use */
    bool small_gun;
    int turning;                     /* setting: 1 faces the way the drone flies, -1 away from it, 0 never */
    int view;                        /* ART_FRONT, ART_LEFT or ART_RIGHT (art.h) */
    float shifted, speed;            /* sideways scene movement: since the last step in card px; averaged, widths/s */
    uint64_t stepped;
} game;

void game_init(game *g, uint32_t seed);
/* the camera moved by m (track.h, in tracker px); k: card px per tracker px */
void game_move(game *g, motion m, float k, int card_w, int card_h);
/* the tracker's reference view is `place`/`serial` and the camera moved by `from` since it: note where
 * the aliens are in it, or, when it was recognised again (returned), put them back where they were */
void game_place(game *g, int place, unsigned serial, motion from, bool returned, float k, int card_w, int card_h);
/* where an alien is shown: its place plus the lead */
void game_shown(const game *g, const g_alien *a, int card_w, int card_h, float *x, float *y);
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
