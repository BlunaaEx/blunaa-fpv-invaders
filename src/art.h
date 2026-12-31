// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The pictures of pack_data.c, made ready for drawing. Monsters are built of little cubes when
 * first needed and kept while there is room; guns and effects are unpacked once.
 */
#ifndef FPV_INVADERS_ART_H
#define FPV_INVADERS_ART_H
#include "gfx.h"
#include "pack.h"
#include "views.h"

#define ART_KINDS     PK_KINDS
#define ART_FRAMES    PK_FRAMES                   /* walk 0-3, hurt 4, attack 5-7 */
#define ART_SIDE      256                         /* picture size of one monster frame */
#define ART_CUBE      5                           /* px of one cube in it */
#define ART_GUN_SCALE 4.5f                        /* card px (at 1080 lines) per gun pixel */
#define ART_CACHE     48                          /* monster pictures kept: one monster has 40 */
#define ART_FADE      14                          /* rows over which the feet fade into the ground */
enum { ART_IDLE, ART_FIRE, ART_FLASH, ART_PUMP }; /* the groups of a gun's pictures */

void art_prepare(void); /* unpacks guns and effects; later calls do nothing */
/* monster kind, view (views.h), frame. The picture stays valid until ART_CACHE others were asked for. */
surface art_view(int kind, int view, int frame);
/* The same in the light of the video: shade: blue, green, red in sixteenths, 16 as painted. feet: the row of its
 * soles, above which it fades into the ground, 0: not at all. Stays valid until three others were asked for. */
surface art_lit(int kind, int view, int frame, const uint8_t shade[3], int feet);
/* the same monster as its cubes: PK_GRID x PK_GRID colours, 0 none */
void art_cells(int kind, int view, int frame, uint32_t *out);
/* picture `n` of pack_data.c (a gun, an effect, a pick-up); x, y: its offset */
surface art_picture(int n, int *x, int *y);
/* picture `k` (from 0, wrapping) of a gun's group; its offset in gun pixels from the middle of the
 * card's bottom edge. Returns an empty surface when the group has none. */
surface art_gun(int which, int group, int k, int *x, int *y);
unsigned art_builds(void);   /* monster pictures built so far, for the log */
unsigned art_worst_us(void); /* the longest one took since the last call */
#endif
