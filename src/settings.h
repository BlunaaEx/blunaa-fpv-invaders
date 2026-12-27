// SPDX-License-Identifier: AGPL-3.0-or-later
/* The switches in mod.json's "config": tinkerglass keeps them as key=value lines in TG_CONFIG_FILE. */
#ifndef FPV_INVADERS_SETTINGS_H
#define FPV_INVADERS_SETTINGS_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* predict, memory, threads, small_gun: 0 or 1; lens: -20..20 %; volume: 0 off .. 3 high;
 * turning: 1 toward flight, -1 away, 0 off; monster_size: largest monster in % of the picture height,
 * 50 or 100 */
typedef struct { int predict, memory, threads, small_gun, lens, volume, turning, monster_size; } settings;

/* Defaults, then whatever the file says. Unknown lines and values are ignored; path may be NULL. */

static inline void settings_read(settings *s, const char *path) {
    *s = (settings){ .predict = 1, .memory = 1, .threads = 1, .small_gun = 0, .lens = 0, .volume = 2, .turning = 1, .monster_size = 50 };
    FILE *f = path && *path ? fopen(path, "r") : NULL;
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *v = strchr(line, '=');
        if (!v) continue;
        *v++ = 0;
        const int on = !strcmp(v, "1") || !strcmp(v, "true") || !strcmp(v, "on");
        const int off = !strcmp(v, "0") || !strcmp(v, "false") || !strcmp(v, "off");
        int *flag = !strcmp(line, "predict") ? &s->predict : !strcmp(line, "memory") ? &s->memory
                    : !strcmp(line, "threads") ? &s->threads : !strcmp(line, "small_gun") ? &s->small_gun : NULL;
        if (flag && (on || off)) *flag = on;
        if (!strcmp(line, "volume")) {                  /* an enum: stored as its word */
            static const char *const STEP[] = { "Off", "Low", "Medium", "High" };
            for (int i = 0; i < 4; i++)
                if (!strcmp(v, STEP[i])) s->volume = i;
        }
        if (!strcmp(line, "turning")) {
            if (!strcmp(v, "Toward flight")) s->turning = 1;
            if (!strcmp(v, "Away")) s->turning = -1;
            if (!strcmp(v, "Off")) s->turning = 0;
        }
        if (!strcmp(line, "monster_size")) {
            if (!strcmp(v, "Half picture")) s->monster_size = 50;
            if (!strcmp(v, "Whole picture")) s->monster_size = 100;
        }
        if (!strcmp(line, "lens")) {
            char *end;
            const long n = strtol(v, &end, 10);
            if (*v && !*end) s->lens = n < -20 ? -20 : n > 20 ? 20 : (int)n;
        }
    }
    fclose(f);
}
#endif
