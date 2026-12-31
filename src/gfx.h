// SPDX-License-Identifier: AGPL-3.0-or-later
/* Small anti-aliased software renderer for straight-alpha BGRA (0xAARRGGBB) pictures. */
#ifndef FPV_INVADERS_GFX_H
#define FPV_INVADERS_GFX_H
#include <stdbool.h>
#include <stdint.h>

#define GFX_TILE  32
#define GFX_TILES ((1920 / GFX_TILE) * ((1080 + GFX_TILE - 1) / GFX_TILE))
/* dirty: one byte per 32x32 tile, set where something may have been painted; may be NULL */
typedef struct {
    uint32_t *px;
    int w, h;
    uint8_t *dirty;
} surface;
typedef struct {
    float x, y;
} pt; /* px from the top left */

/* src over dst; cover 0..255 scales the source's alpha */
void gfx_blend(uint32_t *dst, uint32_t src, unsigned cover);
/* all shapes are clipped; c0 is the colour at their top, c1 at their bottom */
void gfx_ellipse(surface s, float cx, float cy, float rx, float ry, uint32_t c0, uint32_t c1);
void gfx_poly(surface s, const pt *p, int n, uint32_t c0, uint32_t c1);
/* line with round ends, radius r0 at the start and r1 at the end */
void gfx_line(surface s, pt a, pt b, float r0, float r1, uint32_t c);
/* part of a ring; angles in turns (0 = right, 0.25 = down), a0 < a1 */
void gfx_arc(surface s, float cx, float cy, float r, float thick, float a0, float a1, uint32_t c);
/* soft light: c's alpha in the middle, nothing at r */
void gfx_glow(surface s, float cx, float cy, float r, uint32_t c);
/* scaled copy (bilinear) with its top left at x, y; flash 0..255 turns it white */
void gfx_sprite(surface s, surface src, float x, float y, float w, float h, unsigned flash);
/* the same, taking the nearest source pixel instead of mixing four: much faster for a large
 * picture, with hard edges */
void gfx_sprite_coarse(surface s, surface src, float x, float y, float w, float h, unsigned flash);
/* The picture turned about its middle cx, cy so that its own down points to (sin lean, cos lean).
 * coarse: the nearest source pixel instead of a mixture of four. */
void gfx_sprite_turned(surface s, surface src, float cx, float cy, float w, float h, float lean,
                       unsigned flash, bool coarse);
/* A soft dark ellipse with the half axes rx (along the ground) and ry, turned like the above.
 * strength: 0..255 in the middle. */
void gfx_shadow(surface s, float cx, float cy, float rx, float ry, float lean, unsigned strength);
/* own stroke lettering: digits, A-Z and the colon, others are blank */
void gfx_text(surface s, float x, float y, float height, const char *t, uint32_t c);
float gfx_text_width(const char *t, float height);
#endif
