// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Drawing the game world into the overlay picture. Reads the world (game.h), never changes it.
 *
 * The pictures are straight-alpha BGRA (0xAARRGGBB, not premultiplied; card_write.h does that).
 * To save time only the 32x32 tiles (gfx.h) that may have changed are put together again:
 * game_changed() names them for the output.
 */
#ifndef FPV_INVADERS_RENDER_H
#define FPV_INVADERS_RENDER_H
#include <stdbool.h>
#include <stdint.h>
#include "game.h"

/* Draws the world at time `now` into px (w x h). px must stay the same buffer from call to call,
 * because only changed tiles are written. */
void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h);
/* Late correction on the card: asked once the monsters are drawn; true: move them by dx, dy px
 * before the picture is put together. NULL: none. */
void game_late_hook(bool (*fn)(void *ctx, float *dx, float *dy), void *ctx);
/* Call after allocating a new canvas, even if it got the old one's address. */
void game_canvas_reset(void);
/* Tiles (gfx.h) that may differ from the picture before the last game_draw; 1 byte per tile. */
const uint8_t *game_changed(void);
/* Time spent since the last call, us: monsters and things, gun, readouts. */
void game_draw_times(uint64_t us[3]);
/* Which parts of the kept layer the last game_draw painted: bit 0 gun, bit 1 crosshair, then one
 * bit per readout in the order of the HUD_ values (draw.h). */
unsigned game_redrawn(void);
/* A small fixed picture shown first: the mod is on and the goggles show its card. */
void game_draw_testcard(uint32_t *px, int w, int h);
/* A card that says that the mod runs and waits for the drone's video. */
void game_draw_waiting(uint32_t *px, int w, int h);
#endif
