// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Where the drone's pictures come from. DJI's media service hands them over (drone.c); the game starts
 * with it, because it works on every version of the goggles' software we know. The same pictures can be
 * read where the display has them (panel.h). Which of the two has a picture earlier is not documented,
 * so it is measured: a thread notes when the display changes to a new picture, and the pictures of the
 * service are looked for among them. If the service is the later one, the game goes over to the display;
 * otherwise it stays, and the difference goes into the look-ahead.
 *
 * All but source_measured on the thread that takes the pictures (camera.c).
 */
#ifndef FPV_INVADERS_SOURCE_H
#define FPV_INVADERS_SOURCE_H
#include <stdbool.h>
#include <stdint.h>
#include "bridge.h"

enum { SOURCE_AUTO, SOURCE_DISPLAY, SOURCE_SERVICE }; /* the setting "Picture from" */

#define SOURCE_SCALE 2  /* every second pixel of every second row */
#define SOURCE_FPS   30 /* pictures a second, on average */

/* The next picture within `ms`, as drone_next: 1, 0 none, -1 the service died. want: SOURCE_*, may change
 * at any time. The caller has opened the drone source and frees out->data. *shown: when the display began to
 * show the picture, us; it can lie ahead. */
int source_next(dframe_t *out, int ms, int want, int64_t *shown);
/* Ends the measuring thread. Before drone_close. */
void source_stop(void);

/* For the log. Any thread. */
typedef struct {
    bool display;      /* the pictures come from the display */
    bool measured;     /* the next two are known */
    int late_us;       /* the service hands a picture over so long after the display began to show it */
    unsigned pairs;    /* pictures of the service found on the display */
    unsigned switches; /* how often it went from one to the other */
    char trouble[80];  /* why the display cannot be read, or "" */
} source_state;
source_state source_report(void);
#endif
