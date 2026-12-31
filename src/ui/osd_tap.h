// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Reads pitch, roll and heading out of the OSD text the flight controller sends (Betaflight, "MSP
 * DisplayPort"). The messages write characters into a grid. Older versions of Betaflight clear it
 * and write everything about 12 times a second, newer ones send only the cells that changed, a
 * blank one as 0, and everything once a second. So the grid is kept here, and the three numbers are
 * read from where their symbols are in it. No system calls: osd_tap.c does those.
 *
 * Two switches of the radio can be in it too, as four numbers one under the other (Betaflight's
 * element "RC channels"): the trigger twice, the switch for the weapon twice. Each is there twice so
 * that a number still being written is not taken for a switch that was moved. After fr0gOS
 * (github.com/fr0gzero/fr0gzero-Goggle, src/core/fr0g_trigger.c, MIT), which came up with it.
 */
#ifndef FPV_INVADERS_OSD_TAP_H
#define FPV_INVADERS_OSD_TAP_H
#include <stdbool.h>
#include <stdint.h>
#include "../tilt_note.h"

#define OSD_ROWS 24
#define OSD_COLS 64

typedef struct {
    uint8_t cell[OSD_ROWS][OSD_COLS];
    int row[3], col[3];  /* where each symbol was last: pitch, roll, heading */
    uint64_t seen_at[3]; /* when the number there was last read; 0: never */
    struct {
        bool found, two;  /* the four numbers; they are of two switches */
        int row, col;     /* of the last digit of the first */
        uint64_t seen_at; /* when the four last made sense together */
        uint64_t apart;   /* since when the two switches differ, 0: they do not */
    } four;
    tilt_note note;
} osd_grid;

/* One message of the flight controller, at `now` (us). true: it was one, and note may have changed. */
bool osd_feed(osd_grid *g, const uint8_t *data, uint32_t len, uint64_t now);
#endif
