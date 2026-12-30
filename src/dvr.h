// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Whether DJI's recorder (DVR) is writing a video to the goggles' SD card. It says so nowhere a
 * program of its own can read, so the newest DJI_nnnn.MOV in the card's DCIM is watched: a new one,
 * or one that grows, is being recorded. Reads names and sizes only.
 */
#ifndef FPV_INVADERS_DVR_H
#define FPV_INVADERS_DVR_H
#include <stdbool.h>
#include <stdint.h>

#ifndef DVR_STILL_US
#define DVR_STILL_US 5000000u /* a video that has not grown for this long is finished */
#endif

/* what the last look showed. Start with all zero. */
typedef struct {
    bool card;         /* the card is there and has a DCIM folder */
    bool running;      /* a video is being recorded */
    char name[96];     /* the newest video, "<folder>/<file>"; "" none */
    int64_t size;      /* its size in bytes */
    int64_t written;   /* when it was last written to, ns */
    uint64_t moved_at; /* when it was last seen to grow */
} dvr;

typedef enum { DVR_SAME, DVR_STARTED, DVR_STOPPED } dvr_change;

/* Looks again. DVR_STARTED also when the recorder goes on in another file. */
dvr_change dvr_look(dvr *d, const char *card, uint64_t now);

/* The name of the newest video without folder and ending, e.g. "DJI_0012". */
void dvr_stem(const dvr *d, char *out, int n);
#endif
