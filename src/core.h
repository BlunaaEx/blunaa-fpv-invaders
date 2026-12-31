// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The processor: whose turn it is. The goggles' own programs keep all four cores busy, so a picture can
 * take three times as long as the work on it (measured in flight by Whoop Gates, src/fly/run/first.c).
 * The threads that follow the picture and draw it therefore ask to come first: with the least of the
 * real-time priorities, which comes before all ordinary programs and behind every other real-time one,
 * DJI's among them. So that nothing is ever held up by us, they rest a moment after every picture, and
 * the kernel tells when one of them has worked for too long without a rest: then all of them are ordinary
 * again for the rest of the run.
 *
 * After Whoop Gates of Quintin (github.com/Quintin-Online/tinkerglass-mod-whoopgates,
 * AGPL-3.0-or-later, src/fly/run).
 */
#ifndef FPV_INVADERS_CORE_H
#define FPV_INVADERS_CORE_H
#include <stdbool.h>
#include <stdint.h>

#define CORE_LONGEST_US 500000 /* so long without a rest is too long */

/* The setting "Come first". Any thread, at any time. */
void core_want(bool first);
/* Called by each of these threads after every picture: takes or gives back the priority as wanted, and
 * rests a moment if it has it. */
void core_step(void);
/* The calling thread is an ordinary one again: before it does something long. */
void core_leave(void);

typedef enum { CORE_ORDINARY, CORE_NICE, CORE_REAL_TIME, CORE_TOO_LONG } core_state;
/* How far it went: of the thread that asked last. */
core_state core_how(void);

/* How long a thread has worked and how long it has waited for a core although it had work, since it began.
 * false: the kernel does not tell. */
typedef struct {
    uint64_t worked_us, waited_us;
} core_times;
bool core_used(int tid, core_times *t);
int core_tid(void); /* of the calling thread */
#endif
