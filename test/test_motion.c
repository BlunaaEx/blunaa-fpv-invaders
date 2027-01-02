// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: how the picture moved, kept for the report (motion.h). `test_motion FILE` leaves one there. */
#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "motion.h"

static char logged[300];
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(logged, sizeof logged, fmt, a);
    va_end(a);
}

static uint64_t now = 5000000;
static const motion_with WITH = { 1440, 1080, 6, 15, 12, 1, 1, 1, 0, -3 };
static void rows(int n) {
    for (int i = 0; i < n; i++) {
        const attitude tilt = {
            .valid = i % 4 != 0, .turned = i % 4 == 2, .pitch = -.1f, .roll = .2f, .heading = 3
        };
        now += 33333;
        motion_keep(&(motion_row){ .at = now,
                                   .step = { cosf(.01f) * 1.02f, sinf(.01f) * 1.02f, 2.5f, -1 },
                                   .flags = MOTION_KNOWN | MOTION_DISPLAY,
                                   .age_us = -3400,
                                   .track_us = 5900,
                                   .late_us = 21000,
                                   .tilt = i % 4 ? &tilt : NULL,
                                   .dx = 1.4f,
                                   .dy = -99999 },
                    &WITH);
    }
}

/* how many lines there are; the second and the third */
static int lines(const char *path, char *second, char *third, size_t n) {
    FILE *f = fopen(path, "r");
    char line[300];
    int count = 0;
    while (f && fgets(line, sizeof line, f))
        if (++count == 2 && second)
            snprintf(second, n, "%s", line);
        else if (count == 3 && third)
            snprintf(third, n, "%s", line);
    if (f) fclose(f);
    return count;
}

int main(int argc, char **argv) {
    if (argc > 1) { /* for the test of tools/read_motion.py: swinging to and fro */
        for (int i = 0; i < 900; i++) {
            now += 33333;
            motion_keep(&(motion_row){ .at = now,
                                       .step = { 1, 0, 8 * cosf((float)i * .1f), 0 },
                                       .flags = i % 100 ? MOTION_KNOWN : 0,
                                       .age_us = 4000,
                                       .track_us = 6000,
                                       .late_us = 20000 },
                        &WITH);
        }
        return !motion_write(argv[1], "older.log");
    }
    char row[300], with[300];
    assert(!motion_write("motion.log", "motion.prev.log") && access("motion.log", F_OK) != 0);
    rows(50); /* too few to be worth it */
    assert(!motion_write("motion.log", "motion.prev.log"));
    rows(50);
    assert(motion_write("motion.log", "motion.prev.log") && strstr(logged, "100 pictures written"));
    assert(lines("motion.log", with, row, sizeof row) == 102);
    assert(!strcmp(with, "with card 1440 1080 scale 6.0000 camera 15 display 12 difficulty 1 aim 1 predict 1 "
                         "soft 0 lens -3\n"));
    assert(!strcmp(row, "0 20 -8 100 200 9 -3 5 21 11 -32000\n")); /* rounded, and within limits */
    /* written once: the next file has only what came after it, and the older one stays beside it */
    assert(!motion_write("motion.log", "motion.prev.log"));
    rows(2 * MOTION_ROWS + 7);
    assert(motion_write("motion.log", "motion.prev.log"));
    assert(lines("motion.log", NULL, NULL, 0) == MOTION_ROWS + 2 &&
           lines("motion.prev.log", NULL, NULL, 0) == 102);
    struct stat st;
    assert(stat("motion.log", &st) == 0 && st.st_size < 400000);
    rows(200);
    motion_forget();
    assert(!motion_write("motion.log", "motion.prev.log"));
    rows(200);
    assert(!motion_write("nowhere/motion.log", "motion.prev.log") && strstr(logged, "cannot be written"));
    puts("motion: kept, written once, limited, nothing without need ok");
    return 0;
}
