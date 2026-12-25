// SPDX-License-Identifier: AGPL-3.0-or-later
/* Own drawings: three alien kinds with their animation, and the blaster. Rendered once, then copied. */
#ifndef FPV_INVADERS_ART_H
#define FPV_INVADERS_ART_H
#include "gfx.h"

#define ART_KINDS 5
#define ART_FRAMES 8
#define ART_ALIEN 256                 /* picture size of one alien frame */
#define ART_GUN_W 760
#define ART_GUN_H 380
#define ART_GUNS 3

void art_prepare(void);               /* draws everything; later calls do nothing */
surface art_alien(int kind, int frame);
surface art_gun(int which);
#endif
