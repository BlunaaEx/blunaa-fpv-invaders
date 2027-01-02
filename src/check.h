// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Says at the start, and whenever the video comes back, which of the numbers that the game can use are in
 * the flight controller's OSD (tilt.h), so that a switch forgotten in Betaflight is seen at once and not
 * by monsters that stand askew. After the quad check of fpvOS (github.com/gehee/fpvOS_modkit).
 * No clock and no device calls.
 */
#ifndef FPV_INVADERS_CHECK_H
#define FPV_INVADERS_CHECK_H
#include <stdbool.h>
#include <stdint.h>

#define CHECK_LOOK_US 3000000u /* so long is looked before something is called missing */
#define CHECK_BAD_US  8000000u /* how long the list is shown with something missing, */
#define CHECK_GOOD_US 2000000u /* ... and with everything there */

enum {
    CHECK_OSD = 1,           /* the flight controller writes an OSD at all */
    CHECK_TILT = 2,          /* pitch and roll */
    CHECK_HEADING = 4,       /* the heading as a number */
    CHECK_SWITCHES = 8,      /* the radio's switches */
    CHECK_ASK_TILT = 16,     /* the settings want the first three, */
    CHECK_ASK_SWITCHES = 32, /* ... and the fourth */
    CHECK_SHOWN = 64,        /* the list is on the screen */
};

/* Start with all zero. */
typedef struct {
    uint64_t since;  /* when looking began, 0: not yet */
    uint64_t told;   /* when the list appeared, 0: not yet */
    unsigned seen;   /* CHECK_OSD .. CHECK_SWITCHES that have been there */
    unsigned asked;  /* CHECK_ASK_* when looking began */
    unsigned result; /* what is shown */
    bool done;
} checklist;

/* The video was lost: look again when it is back. */
void check_again(checklist *c);
/* One picture. there: CHECK_OSD .. CHECK_SWITCHES that are there now; asked: CHECK_ASK_*. Returns what to
 * show: 0 nothing, else CHECK_SHOWN and the others. */
unsigned check_step(checklist *c, unsigned there, unsigned asked, uint64_t now);
/* Whether everything that is asked for is there. */
bool check_good(unsigned result);
#endif
