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
#define COL_CYAN  0xFF38E1FFu
#define COL_AMBER 0xFFFFC043u
#define COL_RED   0xFFFF3B5Cu
#define COL_GREEN 0xFF3DFFA2u
#define COL_EMPTY 0xFF2A3440u /* used-up cells and hit points */
#define COL_PANEL 0xA8060D18u /* dark glass behind the readouts */
#define COL_DIM   0x8038E1FFu /* faint cyan */

#define FIRING_US 100000u /* how long the gun kicks and flashes after a shot */

/* a line of even width r*2 */
static inline void draw_line(surface s, float x0, float y0, float x1, float y1, float r, uint32_t c) {
    gfx_line(s, (pt){ x0, y0 }, (pt){ x1, y1 }, r, r, c);
}

#define ART_SPAWN_US 600000u /* how long the teleport fog covers a new monster */
#define HIT_SHOW_US  300000u /* how long pieces fly off a hit monster */
#define RAISE_US     150000u /* after a kill the old gun still fires this long */
#define RISE_US      250000u /* then the new one comes up */

/* The walk, hurt or attack frame a living monster shows at `now`. */
int draw_frame(const g_monster *a, int slot, uint64_t now);
/* A monster at its place with fog, flying pieces and hit points, or its death. slot varies the animation.
 * coarse: a monster drawn at more than twice the size of its art takes the nearest pixel. */
void draw_monster(surface s, const g_monster *a, int slot, uint64_t now, int view, bool coarse);
/* The same with the up and down movement given: draw_bob for now, or 0 where the picture is moved
 * as a whole. */
void draw_monster_bobbed(surface s, const g_monster *a, int slot, uint64_t now, int view, bool coarse,
                         float bob);
/* How far a living monster is above or below its place at `now`, px. */
float draw_bob(const g_monster *a, int slot, uint64_t now);
/* Corners closing in on the monster under the crosshair, since: when the aiming began. */
void draw_lock(surface s, const g_monster *a, uint64_t since, uint64_t now);
/* A ring that closes on a monster from when it takes aim until it shoots, throws or bites. */
void draw_threat(surface s, const g_monster *a, float threat);
/* A chevron at the edge towards a monster outside the picture; nothing when it is inside. */
void draw_arrow(surface s, const g_monster *a);
/* The weapon in the middle at the bottom: firing, pumping, reloading, coming up. */
void draw_gun(surface s, const game *g, uint64_t now);
/* whether that picture changes by itself at `now` (it then belongs to the moving layer) */
bool draw_gun_moves(const game *g, uint64_t now);
/* the shadow on the ground of a monster that flies; nothing for the others */
void draw_shadow_below(surface s, const game *g, const g_monster *a, uint64_t now);
/* a line where the horizon is taken to be */
void draw_level(surface s, const game *g);
/* fireballs and pick-ups */
void draw_things(surface s, const game *g, uint64_t now);
/* the red edge after a hit */
void draw_hurt(surface s, const game *g, uint64_t now);
/* the white square that shows where a sound recording begins */
void draw_mark(surface s, const game *g, uint64_t now);
/* at x, y: in the middle, or where the sight has gone (game_sight) */
void draw_crosshair(surface s, const game *g, float x, float y);
/* The readouts, each drawn on its own so that only the one that changed is drawn again.
 * HUD_CENTRE: game over, the new weapon's name, what was picked up. */
enum { HUD_TRACK, HUD_SCORE, HUD_HEALTH, HUD_WEAPON, HUD_CENTRE, HUD_FIELDS };
enum {
    NOTE_NONE,
    NOTE_AMMO,
    NOTE_HEALTH,
    NOTE_DODGED,
    NOTE_SOUND,
    NOTE_ROUND,
    NOTE_ROW
}; /* the word under the crosshair */
/* bar: reload progress in px (0..312); banner: the new weapon's name; note: NOTE_*.
 * Everything a field shows must be part of its key in render.c, or it will not be redrawn. */
void draw_hud_field(surface s, const game *g, int field, int bar, bool banner, int note);
#endif
