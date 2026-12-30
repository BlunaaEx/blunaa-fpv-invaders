// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Keeps the living monster on its place in the picture until the last moment. Two parts, each with
 * its switch in the settings:
 *
 * Late correction (late): before a drawn picture goes out, it is moved by what the camera has seen
 * since the picture it was drawn for.
 * Own plane (plane): the living monster is shown on a display plane of its own (plane.h) instead of
 * the overlay card. Its picture is drawn anew only when it changes and otherwise just moved. With
 * late correction too, the camera thread moves it after every camera picture, also while the next
 * one is still being drawn.
 *
 * Without the plane (switched off, not free, refused) the monster is on the card as everything else.
 */
#ifndef FPV_INVADERS_ANCHOR_H
#define FPV_INVADERS_ANCHOR_H
#include <stdbool.h>
#include <stdint.h>
#include "game.h"
#include "settings.h"

/* Puts right what a crash left behind. run_dir: own files. */
void anchor_start(const char *run_dir);
/* The switches; may be called again at any time. A plane that was refused is tried again only after
 * its switch was off. */
void anchor_apply(const settings *set);
/* From handing a picture over until it is on the screen: measured on the display plane while that is
 * in use and the switch is on, otherwise set_us, the setting. */
uint64_t anchor_delay(uint64_t set_us);
/* Before game_draw. at: when the camera picture being drawn was taken; ahead_us: the look-ahead,
 * which contains delay_us (anchor_delay); k: card px per tracker px; w, h: the card. */
void anchor_before_draw(game *g, uint64_t now, uint64_t at, uint64_t ahead_us, uint64_t delay_us, float k,
                        int w, int h);
/* After game_draw: the monster onto its plane. true: it is shown there. */
bool anchor_after_draw(const game *g, uint64_t now);
/* No game picture: nothing of ours may stay on the screen. */
void anchor_hide(void);
/* One line of counters for the log. */
void anchor_report(void);
/* Gives the plane back. Call after camera_stop. */
void anchor_stop(void);
#endif
