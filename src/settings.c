// SPDX-License-Identifier: AGPL-3.0-or-later
/* See settings.h. */
#include "settings.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* an enum of mod.json is stored as its word */
typedef struct {
    const char *word;
    int value;
} choice;
static const choice DIFFICULTY[] = { { "Easy", 0 }, { "Normal", 1 }, { "Hard", 2 }, { NULL, 0 } };
static const choice VOLUME[] = { { "Off", 0 }, { "Low", 1 }, { "Medium", 2 }, { "High", 3 }, { NULL, 0 } };
static const choice RECORD[] = { { "Off", 0 }, { "With the DVR", 1 }, { "Whole game", 2 }, { NULL, 0 } };
static const choice FROM[] = { { "Automatic", 0 }, { "Display", 1 }, { "Media service", 2 }, { NULL, 0 } };
static const choice TRIGGER[] = { { "Automatic", 0 }, { "Radio switch", 1 }, { NULL, 0 } };
static const choice AIM[] = { { "Turning only", 1 }, { "Turning and height", 0 }, { NULL, 0 } };
static const choice TURNING[] = { { "Toward flight", 1 }, { "Away", -1 }, { "Off", 0 }, { NULL, 0 } };
static const choice MONSTER_SIZE[] = { { "Half picture", 50 }, { "Whole picture", 100 }, { NULL, 0 } };

/* One setting: a choice if it has words, a number between min and max if they differ, else a switch. */
typedef struct {
    const char *key;
    size_t at; /* of its field in settings */
    int start; /* the default */
    int min, max;
    const choice *words;
} entry;
#define AT(field) offsetof(settings, field)

static const entry TABLE[] = {
    { "predict", AT(predict), 1, 0, 0, NULL },
    { "memory", AT(memory), 1, 0, 0, NULL },
    { "threads", AT(threads), 1, 0, 0, NULL },
    { "late", AT(late), 1, 0, 0, NULL },
    { "plane", AT(plane), 1, 0, 0, NULL },
    { "measured_delay", AT(measured_delay), 1, 0, 0, NULL },
    { "soft", AT(soft), 1, 0, 0, NULL },
    { "small_gun", AT(small_gun), 0, 0, 0, NULL },
    { "calm", AT(calm), 0, 0, 0, NULL },
    { "tilt", AT(tilt), 1, 0, 0, NULL },
    { "ground", AT(ground), 1, 0, 0, NULL },
    { "match_light", AT(match_light), 1, 0, 0, NULL },
    { "walking", AT(walking), 1, 0, 0, NULL },
    { "camera_angle", AT(camera_angle), 15, 0, 60, NULL },
    { "show_level", AT(show_level), 0, 0, 0, NULL },
    { "coarse", AT(coarse), 0, 0, 0, NULL },
    { "music", AT(music), 1, 0, 0, NULL },
    { "difficulty", AT(difficulty), 1, 0, 0, DIFFICULTY },
    { "volume", AT(volume), 2, 0, 0, VOLUME },
    { "record", AT(record), 1, 0, 0, RECORD },
    { "aim", AT(aim), 1, 0, 0, AIM },
    { "trigger", AT(trigger), 0, 0, 0, TRIGGER },
    { "from", AT(from), 0, 0, 0, FROM },
    { "first", AT(first), 1, 0, 0, NULL },
    { "motion", AT(motion), 1, 0, 0, NULL },
    { "turning", AT(turning), 1, 0, 0, TURNING },
    { "monster_size", AT(monster_size), 50, 0, 0, MONSTER_SIZE },
    { "lens", AT(lens), 0, -20, 20, NULL },
    { "display_delay", AT(display_delay), 10, 0, 80, NULL },
};
#define ENTRIES (sizeof TABLE / sizeof *TABLE)

static int *field(settings *s, const entry *e) { return (int *)((char *)s + e->at); }

static int limited(long v, int min, int max) { return v < min ? min : v > max ? max : (int)v; }

/* The value a word of the file stands for; false: none, the setting stays as it is. */
static bool parse(const entry *e, const char *word, int *value) {
    if (e->words) {
        for (const choice *c = e->words; c->word; c++) {
            if (strcmp(word, c->word) != 0) continue;
            *value = c->value;
            return true;
        }
        return false;
    }
    if (e->min != e->max) {
        char *end;
        const long n = strtol(word, &end, 10);
        if (end == word || *end) return false;
        *value = limited(n, e->min, e->max);
        return true;
    }
    if (!strcmp(word, "1") || !strcmp(word, "true") || !strcmp(word, "on"))
        *value = 1;
    else if (!strcmp(word, "0") || !strcmp(word, "false") || !strcmp(word, "off"))
        *value = 0;
    else
        return false;
    return true;
}

void settings_read(settings *s, const char *path) {
    for (size_t i = 0; i < ENTRIES; i++) *field(s, &TABLE[i]) = TABLE[i].start;
    FILE *f = path && *path ? fopen(path, "r") : NULL;
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *word = strchr(line, '=');
        if (!word) continue;
        *word++ = 0;
        for (size_t i = 0; i < ENTRIES; i++)
            if (!strcmp(line, TABLE[i].key)) (void)parse(&TABLE[i], word, field(s, &TABLE[i]));
    }
    fclose(f);
}
