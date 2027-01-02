// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The drone's attitude and the radio's switches for the game: takes the notes that the part inside
 * the goggles' UI sends (tilt_note.h). Main thread only.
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

/* Two switches of the radio, as the flight controller writes them into its OSD (Betaflight's element
 * "RC channels", set osd_rcchannels = trigger, trigger, guns, guns). */
#define SWITCHES_OLD_US \
    1500000u /* no OSD for so long: they are not known any more (it may stand still for a second) */
typedef struct {
    bool there, two;   /* they are in the OSD; the second is another switch than the first */
    int trigger, guns; /* -1000 .. 1000 */
} switches;
void tilt_switches(switches *s);

/* What of all this the OSD shows now: TILT_* (tilt_note.h). false: there is no OSD. */
bool tilt_there(unsigned *has);

typedef struct {
    bool on;
    unsigned notes, messages; /* since the last call; messages: of the OSD, as the notes count them */
    unsigned has;             /* TILT_*: what the OSD shows */
    unsigned refused;         /* datagrams that were no such note or came from somebody else */
} tilt_counts_t;
tilt_counts_t tilt_counts(void); /* for the log */
#endif
