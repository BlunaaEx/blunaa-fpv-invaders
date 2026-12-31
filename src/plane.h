// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * A display plane of its own for the living monster: GFX1, above the video and below
 * the goggles' UI (which shows the overlay card). The picture on it is moved by the display
 * itself, without drawing or copying anything again.
 *
 * GFX1 belongs to DJI's dji_arhome service. It is stopped while the plane is held and started
 * again when it is given back, as tinkerglass's PC Display does (mods/pcdisplay). A marker file
 * remembers that we stopped it, so that a later start can put right what a crash left behind.
 */
#ifndef FPV_INVADERS_PLANE_H
#define FPV_INVADERS_PLANE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PLANE_MAX_SIDE 1024 /* the picture is square, a multiple of 64 wide */

typedef struct {
    unsigned long pushed, moves, errors, dropped;
    /* from handing a picture over until the display changes to it; since the last plane_counts */
    unsigned waits;
    uint64_t wait_us, longest_us; /* together; the longest one */
} plane_counts_t;

/* Stops dji_arhome, makes sure that the UI is above, and takes the plane. false: the reason is in why, everything is as before. */
bool plane_open(const char *marker, char *why, size_t n);
bool plane_is_open(void);
/* To be called every second or so: the plane must never hide the goggles' UI, which may have changed
 * its place meanwhile. Moves the UI or gives the plane back. false: we do not have the plane. */
bool plane_check(void);
/* Shows px (side x side, straight alpha) with its top left at the screen's x, y. false: not shown. */
bool plane_show(const uint32_t *px, int side, int x, int y);
/* Moves what is shown. */
bool plane_move(int x, int y);
void plane_hide(void);
/* Gives the plane back and starts dji_arhome again. */
void plane_close(void);
/* If the marker says that dji_arhome was left stopped: start it again. Does not wait for it. */
void plane_restore(const char *marker);
plane_counts_t plane_counts(void);
/* How long a picture waits for the display, averaged; 0: not measured yet. Any thread. */
uint64_t plane_wait_us(void);
#endif
