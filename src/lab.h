// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Lab only: the two experiments, each with its switch, and what helps to compare them.
 * "Late correction" (late): before the picture goes out, the monster is moved by what the camera
 * has seen since the picture it was drawn for. "Own plane" (plane): the living monster is shown
 * on a display plane of its own (plane.h) and, with late correction too, follows each new camera
 * picture while the next one is still being drawn.
 */
#ifndef FPV_INVADERS_LAB_H
#define FPV_INVADERS_LAB_H
#include <stdbool.h>
#include <stdint.h>
#include "game.h"
#include "settings.h"

/* Puts right what a crash left, writes the display's planes to the log. run_dir: own files. */
void lab_start(const char *run_dir);
/* The switches; may be called again at any time. */
void lab_apply(const settings *set, game *g);
/* Before game_draw. at: when the camera picture being drawn was taken; ahead_us: the look-ahead;
 * k: card px per tracker px; w, h: the card. */
void lab_before_draw(game *g, uint64_t at, uint64_t ahead_us, float k, int w, int h);
/* After game_draw: the monster onto its plane. true: it is shown there. */
bool lab_after_draw(const game *g, uint64_t now);
/* No game picture: nothing of ours may stay on the screen. */
void lab_hide(void);
/* One line of counters for the report. */
void lab_report(void);
void lab_stop(void);
#endif
