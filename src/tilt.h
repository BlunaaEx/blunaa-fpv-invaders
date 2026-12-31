// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The drone's attitude for the game: takes the notes that the part inside the goggles' UI sends
 * (tilt_note.h). Main thread only.
 */
#ifndef FPV_INVADERS_TILT_H
#define FPV_INVADERS_TILT_H
#include <stdbool.h>
#include <stdint.h>
#include "horizon.h"

/* Switches it on or off; may be called again with the same. A failure is logged once. */
void tilt_listen(bool on);
/* The newest reading. false: none has ever come, or it is switched off. */
bool tilt_latest(attitude *a);

typedef struct {
    bool on;
    unsigned notes, messages; /* since the last call; messages: of the OSD, as the notes count them */
    unsigned has;             /* TILT_*: what the OSD shows */
} tilt_counts_t;
tilt_counts_t tilt_counts(void); /* for the log */
#endif
