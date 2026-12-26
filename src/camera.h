// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The camera side: takes a picture from the drone (drone.c), reduces it and lets the tracker say
 * how it moved (track.c). The result is a "sighting"; the picture itself goes no further.
 *
 * With its own thread the camera side works on the next picture while the game draws. It hands
 * over through a box with one place and waits while that is full, so nothing is lost and the
 * slower side sets the pace.
 *
 * drone_open() and drone_close() stay with the caller.
 */
#ifndef FPV_INVADERS_CAMERA_H
#define FPV_INVADERS_CAMERA_H
#include <stdbool.h>
#include <stdint.h>
#include "track.h"

typedef struct {
    int kind;                            /* 1 a picture, 0 none within 200 ms, -1 the service died */
    int fw, fh, shrink;                  /* size of the camera picture; factor to tracker px */
    int place, places;                   /* current reference view; how many are remembered */
    motion step, from;                   /* since the last picture; since the reference view; tracker px */
    bool known, returned;                /* step is known; an earlier view was recognised */
    unsigned serial, light;              /* of the reference view; light: mean grey, 0 black .. 255 white */
    uint64_t at, track_us;               /* when the picture was taken over; how long looking took */
} sighting;

/* Settings, may change at any time. lens: correction in %; memory: remember views. */
void camera_configure(int lens, int memory);
/* The next picture starts afresh: the video was lost. */
void camera_forget(void);
/* Starts the camera thread. false: it could not be started; camera_next then looks itself. */
bool camera_start_thread(void);
/* The next sighting. false: stopping, nothing to take (only with the thread). */
bool camera_next(sighting *s);
/* Ends and joins the camera thread, if there is one. */
void camera_stop(void);
#endif
