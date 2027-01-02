// SPDX-License-Identifier: AGPL-3.0-or-later
/* See motion.h. */
#include "motion.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "bridge.h"
#include "version.h"

#define FEW 90 /* rows: three seconds are not worth a file */

/* small, as there are thousands of them */
typedef struct {
    uint32_t ms;
    int16_t tx, ty, turn, zoom, age, pitch, roll, heading, dx, dy;
    uint8_t flags, tilt, track, late;
} row;

static row rows[MOTION_ROWS];
static unsigned kept; /* since the last writing */
static uint64_t began;
static motion_with last;

static int16_t whole(float v) { return (int16_t)lroundf(fmaxf(-32000, fminf(32000, v))); }
static uint8_t ms_of(int us) { return (uint8_t)(us < 0 ? 0 : us > 255000 ? 255 : us / 1000); }

void motion_keep(const motion_row *r, const motion_with *with) {
    last = *with;
    if (!began || r->at < began) began = r->at;
    row *k = &rows[kept++ % MOTION_ROWS];
    *k = (row){ .ms = (uint32_t)((r->at - began) / 1000),
                .tx = whole(r->step.tx * 8),
                .ty = whole(r->step.ty * 8),
                .turn = whole(atan2f(r->step.b, r->step.a) * 10000),
                .zoom = whole((hypotf(r->step.a, r->step.b) - 1) * 10000),
                .age = whole((float)r->age_us / 1000),
                .dx = whole(r->dx * 8),
                .dy = whole(r->dy * 8),
                .flags = (uint8_t)r->flags,
                .track = ms_of(r->track_us),
                .late = ms_of(r->late_us) };
    if (!r->tilt || !r->tilt->valid) return;
    k->tilt = (uint8_t)(1 + r->tilt->turned);
    k->pitch = whole(r->tilt->pitch * 572.9578f);
    k->roll = whole(r->tilt->roll * 572.9578f);
    k->heading = whole(r->tilt->heading * 57.29578f);
}

void motion_forget(void) {
    kept = 0;
    began = 0;
}

bool motion_write(const char *path, const char *older) {
    if (kept < FEW) return false;
    rename(path, older);
    FILE *f = fopen(path, "w");
    if (!f) {
        vlog("motion: %s cannot be written: %s", path, strerror(errno));
        return false;
    }
    const unsigned n = kept < MOTION_ROWS ? kept : MOTION_ROWS;
    fprintf(
        f,
        "motion 2, FPV Invaders %s, %u pictures; ms, shift x y (1/8 px of the reduced picture), turn, zoom "
        "(1/10000), flags, age, track, late (ms), ground x y (1/8 px), pitch roll (1/10 degree), heading\n",
        VERSION, n);
    fprintf(f,
            "with card %d %d scale %.4f camera %d display %d difficulty %d aim %d predict %d soft %d lens "
            "%d\n",
            last.w, last.h, (double)last.k, last.camera, last.display, last.level, last.aim, last.predict,
            last.soft, last.lens);
    for (unsigned i = kept - n; i < kept; i++) {
        const row *k = &rows[i % MOTION_ROWS];
        fprintf(f, "%u %d %d %d %d %d %d %d %d %d %d", k->ms, k->tx, k->ty, k->turn, k->zoom, k->flags,
                k->age, k->track, k->late, k->dx, k->dy);
        if (k->tilt) fprintf(f, " %d %d", k->pitch, k->roll);
        if (k->tilt > 1) fprintf(f, " %d", k->heading);
        fputc('\n', f);
    }
    const bool ok = fflush(f) == 0 && !ferror(f);
    fclose(f);
    if (ok)
        vlog("motion: %u pictures written to %s", n, path);
    else
        vlog("motion: %s cannot be written", path);
    motion_forget();
    return ok;
}
