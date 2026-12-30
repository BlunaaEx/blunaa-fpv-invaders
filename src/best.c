// SPDX-License-Identifier: AGPL-3.0-or-later
/* See best.h. One line per level: its name, a space and the score. */
#include "best.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *const NAME[G_LEVELS] = { [G_EASY] = "easy", [G_NORMAL] = "normal", [G_HARD] = "hard" };

void best_read(const char *path, unsigned best[G_LEVELS]) {
    memset(best, 0, G_LEVELS * sizeof *best);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[64];
    while (fgets(line, sizeof line, f)) {
        char *value = strchr(line, ' ');
        if (!value) continue;
        *value++ = 0;
        char *end;
        const unsigned long v = strtoul(value, &end, 10);
        if (end == value || (*end && *end != '\n') || *value == '-' || v > 999999999ul) continue;
        for (int i = 0; i < G_LEVELS; i++)
            if (!strcmp(line, NAME[i])) best[i] = (unsigned)v;
    }
    fclose(f);
}

/* Under another name first and then renamed, so that a loss of power leaves the old file or the new
 * one, never half of one. */
bool best_write(const char *path, const unsigned best[G_LEVELS]) {
    char tmp[320];
    if ((size_t)snprintf(tmp, sizeof tmp, "%s.new", path) >= sizeof tmp) return false;
    FILE *f = fopen(tmp, "w");
    if (!f) return false;
    bool ok = true;
    for (int i = 0; i < G_LEVELS; i++) ok = fprintf(f, "%s %u\n", NAME[i], best[i]) > 0 && ok;
    ok = fflush(f) == 0 && fsync(fileno(f)) == 0 && ok;
    ok = fclose(f) == 0 && ok;
    if (ok && rename(tmp, path) == 0) return true;
    unlink(tmp);
    return false;
}
