// SPDX-License-Identifier: AGPL-3.0-or-later
/* Own drawings: five alien kinds with their animation, and the blaster. Rendered once, then copied. */
#ifndef FPV_INVADERS_ART_H
#define FPV_INVADERS_ART_H
#include "gfx.h"

#define ART_KINDS 5
#define ART_FRAMES 8
#define ART_TURN_FRAMES 4             /* the turned views animate in half the steps, to save memory */
#define ART_FRONT 0                   /* views: from the front, face turned left, face turned right */
#define ART_LEFT 1
#define ART_RIGHT 2
#define ART_YAW 0.55f                 /* how far a turned view is turned, radians */
#define ART_ALIEN 256                 /* picture size of one alien frame */
#define ART_GUN_W 760
#define ART_GUN_H 380
#define ART_GUNS 3

void art_prepare(void);               /* draws everything; later calls do nothing */
surface art_alien(int kind, int frame);
surface art_view(int kind, int view, int frame);   /* ART_FRONT is art_alien */
surface art_gun(int which);
#endif
