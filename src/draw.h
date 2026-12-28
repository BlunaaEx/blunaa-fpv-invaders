// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Internal to the renderer: the parts render.c puts together. draw_world.c draws what belongs to
 * the scene (monsters, lock, arrow, gun, crosshair), draw_hud.c the readouts.
 */
#ifndef FPV_INVADERS_DRAW_H
#define FPV_INVADERS_DRAW_H
#include <stdbool.h>
#include <stdint.h>
#include "game.h"
#include "gfx.h"

/* colours, 0xAARRGGBB */
#define COL_WHITE 0xFFF1F5F9u
#define COL_CYAN 0xFF38E1FFu
#define COL_AMBER 0xFFFFC043u
#define COL_RED 0xFFFF3B5Cu
#define COL_GREEN 0xFF3DFFA2u
#define COL_EMPTY 0xFF2A3440u          /* used-up cells and hit points */
#define COL_PANEL 0xA8060D18u          /* dark glass behind the readouts */
#define COL_DIM 0x8038E1FFu            /* faint cyan */

#define FIRING_US 100000u              /* how long the gun kicks and flashes after a shot */

/* a line of even width r*2 */
static inline void draw_line(surface s, float x0, float y0, float x1, float y1, float r, uint32_t c) {
    gfx_line(s, (pt){ x0, y0 }, (pt){ x1, y1 }, r, r, c);
}

/* A monster at its place, or its burst when it was killed. slot varies the animation.
 * coarse: a monster drawn at more than twice the size of its art takes the nearest pixel. */
void draw_alien(surface s, const g_alien *a, int slot, uint64_t now, int view, bool coarse);
/* The same with the up and down movement given: draw_bob for now, or 0 where the picture is moved as a whole. */
void draw_alien_bobbed(surface s, const g_alien *a, int slot, uint64_t now, int view, bool coarse, float bob);
/* How far a living monster is above or below its place at `now`, px. */
float draw_bob(const g_alien *a, int slot, uint64_t now);
/* Corners closing in on the monster under the crosshair, since: when the aiming began. */
void draw_lock(surface s, const g_alien *a, uint64_t since, uint64_t now);
/* A chevron at the edge towards a monster outside the picture; nothing when it is inside. */
void draw_arrow(surface s, const g_alien *a);
/* The weapon in the middle at the bottom, with kick, muzzle flash and reload movement. */
void draw_gun(surface s, const game *g, uint64_t now);
void draw_crosshair(surface s, const game *g);
/* The panels. live: monsters shown; bar: reload progress in px (0..272); banner: "NEW WEAPON". */
void draw_hud(surface s, const game *g, uint64_t now, unsigned live, int bar, bool banner);
#endif
