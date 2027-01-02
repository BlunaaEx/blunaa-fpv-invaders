// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The switches in mod.json's "config": tinkerglass keeps them as key=value lines in TG_CONFIG_FILE.
 * A new one needs an entry in mod.json, a field here and a line in the table of settings.c;
 * test/test_manifest.py checks that names, defaults and limits agree.
 */
#ifndef FPV_INVADERS_SETTINGS_H
#define FPV_INVADERS_SETTINGS_H

typedef struct {
    int predict;        /* 0, 1: look ahead by the delay */
    int memory;         /* 0, 1: recognise earlier views */
    int threads;        /* 0, 1: follow the picture on a thread of its own */
    int late;           /* 0, 1: late correction (anchor.h) */
    int plane;          /* 0, 1: the monster on a display plane of its own (anchor.h) */
    int soft;           /* 0, 1: glide into remembered places, steady the look-ahead */
    int small_gun;      /* 0, 1 */
    int calm;           /* 0, 1: fewer flashes */
    int tilt;           /* 0, 1: use the drone's pitch and roll (tilt.h) */
    int ground;         /* 0, 1: keep the monster on the ground seen under it (ground.h) */
    int match_light;    /* 0, 1: the monster is in the light of the video (light.h) */
    int walking;        /* 0, 1: the monsters walk a few steps now and then */
    int show_level;     /* 0, 1: draw the horizon */
    int from;           /* SOURCE_* (source.h): where the pictures are taken from */
    int first;          /* 0, 1: following and drawing come first on the processor (core.h) */
    int motion;         /* 0, 1: keep how the picture moved, for the report (motion.h) */
    int aim;            /* 1 only left and right count when aiming, 0 the height too (game.h: turn_only) */
    int trigger;        /* 0 the game shoots by itself, 1 a switch of the radio does (trigger.h) */
    int camera_angle;   /* how far the camera points up on the drone, 0..60 degrees */
    int coarse;         /* 0, 1: large monsters take the nearest source pixel */
    int music;          /* 0, 1: play music.wav */
    int record;         /* RECORD_* (record.h): when the sound is kept as a file */
    int difficulty;     /* 0 easy, 1 normal, 2 hard */
    int volume;         /* 0 off .. 3 high */
    int turning;        /* 1 toward the flight, -1 away from it, 0 off */
    int monster_size;   /* largest monster in % of the picture's height: 50 or 100 */
    int lens;           /* lens correction, -20..20 % */
    int measured_delay; /* 0, 1: use the measured display delay where there is one (anchor.h) */
    int display_delay;  /* ms from the finished card to the screen, 0..80 */
} settings;

/* Defaults, then whatever the file says. Unknown lines and values are ignored, numbers are brought
 * into their limits. path may be NULL or name no file. */
void settings_read(settings *s, const char *path);
#endif
