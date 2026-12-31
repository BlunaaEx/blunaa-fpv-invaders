// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The place of the goggles' user interface in the display's stack of layers.
 *
 * The display lays up to three pictures over each other: the video at place 0 and two more at 1 and
 * 2. The UI (menu, DJI's readouts and our overlay card, all in one picture) is at 2 after switching
 * on, but can come to be at 1 when it or dji_arhome has been started again. Our own plane needs 1.
 * Two layers at one place: the display drops one of them, and the whole UI was gone from the screen
 * (seen 2026-12-31; tinkerglass found the same, its commit 67a73519).
 *
 * Only the UI's own process may move it. tinkerglass's core.display, which lives in there, puts it
 * at 2 whenever a program asks for the UI's transparency and gives it back (run/display/gui_hide).
 */
#ifndef FPV_INVADERS_LAYERS_H
#define FPV_INVADERS_LAYERS_H
#include <stdbool.h>

#define LAYER_OURS 1
#define LAYER_UI   2

/* root: tinkerglass's run directory; list: the display's own list, /proc/display/plane */
void layers_start(const char *root, const char *list);

/* Where the UI is: 1 or 2; 0: the display does not show it; -1: the list cannot be read. */
int layers_ui(void);

/* Has the UI moved to LAYER_UI. true: it is there. Waits up to a second. */
bool layers_raise_ui(void);
#endif
