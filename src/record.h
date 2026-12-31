// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Keeps the game's sound as a WAV file on the goggles' SD card while DJI's recorder (DVR) films the
 * screen: DJI's videos have no sound track. 48 kHz, 16 bit, mono, or stereo with stereo music.
 *
 * To line the two up again, the file begins at one picture of the game: that picture shows a white
 * square, the sound starts with a beep. The time of the square in the video is how much later the
 * sound begins.
 *
 * It is mixed anew and by the goggles' clock, not taken from the headphones: so it needs no sound
 * card, has no gaps and does not depend on the volume. Files go to <card>/FPV_INVADERS/, named after
 * the video; none is ever overwritten.
 */
#ifndef FPV_INVADERS_RECORD_H
#define FPV_INVADERS_RECORD_H
#include <stdbool.h>
#include <stdint.h>

enum { RECORD_OFF, RECORD_DVR, RECORD_GAME }; /* never; while the DVR records; as long as the game runs */

/* for the log */
typedef struct {
    int when;                /* RECORD_* */
    bool card, filming;      /* the card is there; the DVR writes to it */
    char video[96];          /* the newest video on the card, "" none */
    int64_t video_size;      /* bytes */
    char file[96];           /* the sound file being written, "" none */
    float seconds;           /* how much of it there is */
    unsigned files, dropped; /* sound files begun; sounds that came too fast to be noted */
} record_state;

/* Starts the thread that watches and writes. card: where the SD card is mounted; music_file: as for
 * sound_open, may be missing. */
void record_open(const char *card, const char *music_file);
void record_when(int when); /* RECORD_*; may change at any time */
void record_music(bool on);

/* To be asked for each picture, before its sounds are played. true: a sound file begins with this
 * picture, it has to show the mark. */
bool record_mark(uint64_t now);
/* A sound (PK_S_*) that belongs to the picture of time `now`; never waits for the card. side: as for
 * sound_play; heard in stereo files only. */
void record_play(int which, int side, uint64_t now);

record_state record_report(void);
void record_close(void); /* finishes the file */
#endif
