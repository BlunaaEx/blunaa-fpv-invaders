// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * What the game writes to its log (game.log) for later analysis: one line per event as it happens
 * and a block of lines every five seconds, after ten minutes every twenty.
 *
 * tinkerglass shows a line red when it holds "error", "fail", "refus" or "cannot", and yellow for
 * "warn", "weak", "stale" or "retry". So the regular lines use these words only when something is
 * wrong; test/run.sh checks it.
 */
#ifndef FPV_INVADERS_REPORT_H
#define FPV_INVADERS_REPORT_H
#include <stdbool.h>
#include <stdint.h>
#include "camera.h"
#include "core.h"
#include "frame.h"
#include "game.h"
#include "settings.h"
#include "trigger.h"

#define REPORT_US       5000000u   /* time between two blocks */
#define REPORT_CLOSE_US 600000000u /* for this long; after that a long game writes less to the flash: */
#define REPORT_LATER_US 20000000u  /* ... time between two blocks then */

/* counters of the main loop */
typedef struct {
    unsigned long shown;                    /* by the display at the last block, 0: unknown */
    uint64_t first, beat;                   /* time of the first picture and of the last block */
    unsigned long frames, tracked, returns; /* since the start: pictures, followed, views recognised */
    /* since the last block */
    unsigned long since;                  /* pictures */
    unsigned long rough;                  /* pictures followed only by their shift as a whole */
    float fastest;                        /* the largest shift from one picture to the next, tracker px */
    unsigned long folded;                 /* pictures folded into a newer one */
    uint64_t follow_us, draw_us, send_us; /* time spent */
    int64_t age_us;                       /* sum: how old the pictures were when they were taken over */
    uint64_t worst_us, worst_part[3];     /* the longest drawing plus sending: drawing, plane, card */
    float biggest;                        /* the largest monster shown, px */
    core_times follower, player;          /* what the two threads had used at the last block */
} tally;

/* The game before a step, to see afterwards what happened in it. */
typedef struct {
    unsigned spawned, kills;
    int weapon, health;
    unsigned dodged;
    uint64_t took_at, over_at;
} snapshot;
snapshot report_look(const game *g);
/* One line for each thing that happened since: monster, kill, weapon, pick-up, hit, game over. */
void report_events(const snapshot *was, const game *g, int card_w, int card_h);

/* The block of lines; starts the counters "since the last block" afresh. */
void report_block(tally *t, uint64_t now, const game *g, const sighting *v, uint64_t latency_us,
                  const settings *set, follower *f, trigger *finger);

/* Pictures the display has shown on its UI plane since it was switched on, from its own list
 * (/proc/display/plane): new ones and repeated ones. false: not to be read. */
bool report_shown(const char *path, unsigned long *pictures);

/* The goggles' battery temperature from the last such entry of a DJI system log, in tenths of a
 * degree. false: no log or no entry. */
bool report_battery(const char *path, int *tenths);
#endif
