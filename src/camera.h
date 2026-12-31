// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The camera side: takes a picture from the drone (drone.c), reduces it and lets the tracker say
 * how it moved (track.c). The result is a "sighting"; the reduced picture is kept a moment for those
 * who want to look at a part of it.
 *
 * With its own thread the camera side works on the next picture while the game draws. It hands
 * over through a box with one place. While the game has not taken that yet, newer pictures are
 * folded into it (sighting_fold), so no movement is lost and the game never draws from an old one;
 * where folding is not allowed, the camera side waits.
 *
 * drone_open() stays with the caller; which of the two sources the pictures come from is up to source.c.
 */
#ifndef FPV_INVADERS_CAMERA_H
#define FPV_INVADERS_CAMERA_H
#include <stdbool.h>
#include <stdint.h>
#include "track.h"

/* The light in the picture, by fields: mean brightness and colour (Y, U, V as the camera gives them). */
#define LIGHT_W 16
#define LIGHT_H 12
typedef struct {
    uint8_t y[LIGHT_H][LIGHT_W], u[LIGHT_H][LIGHT_W], v[LIGHT_H][LIGHT_W];
} light_map;

/* What is kept of a picture for a moment. */
typedef struct {
    uint64_t at;                   /* as in the sighting */
    int w, h;                      /* of px */
    uint8_t px[T_MAX_W * T_MAX_H]; /* the reduced picture, grey */
    light_map light;
} picture;

typedef struct {
    int kind;               /* 1 a picture, 0 none within 200 ms, -1 the service died */
    int fw, fh, shrink;     /* size of the camera picture; factor to tracker px */
    int place, places;      /* current reference view; how many are remembered */
    motion step, from;      /* since the last picture; since the reference view; tracker px */
    bool known, returned;   /* step is known; an earlier view was recognised */
    unsigned serial, light; /* of the reference view; light: mean grey, 0 black .. 255 white */
    uint64_t at, track_us;  /* when the picture was taken over; how long looking took */
    bool rough;             /* step is only the shift of the whole picture (track.h) */
    unsigned folded;        /* earlier pictures whose movement is included in step */
    int age_us;             /* how long the display had been showing the picture at `at`; < 0: not yet */
} sighting;

/* A sighting nobody has taken yet, and a newer one: makes `waiting` stand for both, so that the game
 * gets the newest picture instead of an old one. The movements are applied one after the other.
 * false, and nothing changed, where that would lose something: no picture, a recognised view still
 * to be applied, another reference view or another picture size. */
static inline bool sighting_fold(sighting *waiting, const sighting *next) {
    if (waiting->kind != 1 || next->kind != 1 || waiting->returned || waiting->serial != next->serial ||
        waiting->fw != next->fw || waiting->fh != next->fh || waiting->shrink != next->shrink)
        return false;
    const motion step = motion_then(waiting->step, next->step);
    const bool known = waiting->known && next->known, rough = waiting->rough || next->rough;
    const unsigned folded = waiting->folded + 1;
    *waiting = *next;
    waiting->step = step;
    waiting->known = known;
    waiting->rough = rough;
    waiting->folded = folded;
    return true;
}

/* Settings, may change at any time. lens: correction in %; memory: remember views; from: SOURCE_*. */
void camera_configure(int lens, int memory, int from);
/* The next picture starts afresh: the video was lost. */
void camera_forget(void);
/* Starts the camera thread. false: it could not be started; camera_next then looks itself. */
bool camera_start_thread(void);
/* The movement of all pictures taken after `after` (now_us), applied one after the other, and in
 * *newest when the last of them was taken. false: there is none, one of them was not followed, or
 * the history does not reach back that far. Any thread. */
bool camera_since(uint64_t after, motion *step, uint64_t *newest);
/* The picture taken at `at`. false: too long ago, only the last ones are kept. Any thread. */
bool camera_picture(uint64_t at, picture *out);
/* fn is called for each new picture, on the thread that looks at it. NULL: none. */
void camera_on_picture(void (*fn)(void));
/* The next sighting. false: stopping, nothing to take (only with the thread). */
bool camera_next(sighting *s);
/* The camera thread's id, 0 without one. Any thread. */
int camera_tid(void);
/* Ends and joins the camera thread, if there is one. */
void camera_stop(void);
#endif
