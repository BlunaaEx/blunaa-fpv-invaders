// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The three ways a monster can be seen. Shared by the game rules (which view to show) and the art
 * (which picture to take), so that neither has to include the other.
 */
#ifndef FPV_INVADERS_VIEWS_H
#define FPV_INVADERS_VIEWS_H

#define ART_FRONT      0 /* facing the pilot */
#define ART_LEFT       1 /* face turned left by 45 degrees */
#define ART_RIGHT      2 /* ... right */
#define ART_LEFT_SIDE  3 /* face turned left by 90 degrees: from the side */
#define ART_RIGHT_SIDE 4

#endif
