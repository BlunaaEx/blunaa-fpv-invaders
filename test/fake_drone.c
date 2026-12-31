// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host stand-in for the camera. FAKE_DRONE picks the scenario:
 *   (unset)  grey 720x540 frames        pan     a textured wall, moving 4 px per frame
 *   novideo  opening fails              dies    the service dies after 10 frames
 *   silent   no frame after 10          resize  960x540 after 10 frames
 *   late     opening fails twice, then as pan
 *   display  as pan, and the pictures are on a display too (panel_files.h, in the current directory),
 *            50 a second; the service has them FAKE_LATE us after the display (default 12000) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "bridge.h"
#include "panel_files.h"
#include "scene.h"

#define W 720
#define H 540

static const char *mode(void) {
    const char *m = getenv("FAKE_DRONE");
    return m ? m : "";
}

/* ---- the display --------------------------------------------------------------------------------- */

#define EVERY 20000u /* us from one picture to the next */
#define WIDE  4096   /* the wall; it comes round again after this */
static uint8_t wall[H][2 * WIDE];
static uint64_t start;

/* picture n of the display, W x H, rows and columns by `step` */
static void paint(uint8_t *out, unsigned n, int step) {
    for (int y = 0; y < H / step; y++)
        for (int x = 0; x < W / step; x++)
            out[y * (W / step) + x] = wall[y * step][WIDE - 3 * n % WIDE + (unsigned)(x * step)];
}

static void *display(void *arg) {
    static uint8_t y[W * H], uv[W * H / 2];
    fake_video v = { .w = W, .h = H, .stride = 768 };
    char text[4096];
    (void)arg;
    memset(uv, 120, sizeof uv);
    put_text("iomem", IOMEM);
    const int mem = fake_memory("mem");
    plane_text(text, sizeof text, &v);
    put_text("planes", text);
    for (unsigned n = 0;; n++) {
        const uint64_t due = start + n * (uint64_t)EVERY, now = now_us();
        paint(y, n, 1);
        if (due > now) usleep((useconds_t)(due - now));
        v.y = 0x30000000u + n % 5 * 0x200000u;
        show_video(mem, &v, y, uv);
    }
    return NULL;
}

static void display_begin(void) {
    if (start) return;
    scene(&wall[0][0], 2 * WIDE, H, 0, 0, 0, 1);
    for (int y = 0; y < H; y++) memcpy(&wall[y][WIDE], &wall[y][0], WIDE);
    start = now_us() + 50000u;
    pthread_t t;
    if (pthread_create(&t, NULL, display, NULL) == 0) pthread_detach(t);
}

/* every other picture of it, as the media service has them */
static int next_of_display(dframe_t *f) {
    static unsigned last;
    const char *late = getenv("FAKE_LATE");
    const uint64_t lag = late ? strtoull(late, NULL, 10) : 12000u;
    unsigned n = now_us() < start + lag ? 0 : (unsigned)((now_us() - start - lag) / EVERY) + 1;
    if (n < last + 2) n = last + 2;
    last = n;
    const uint64_t due = start + n * (uint64_t)EVERY + lag, now = now_us();
    if (due > now) usleep((useconds_t)(due - now));
    const size_t len = W / 2 * (H / 2) * 3 / 2;
    *f = (dframe_t){ malloc(len), len, W / 2, H / 2, now_us() };
    memset(f->data, 120, len);
    paint(f->data, n, 2);
    return 1;
}

int drone_open(int s, int fps, char *why, size_t n) {
    (void)s;
    (void)fps;
    static int tries;
    if (!strcmp(mode(), "display")) display_begin();
    if (strcmp(mode(), "novideo") && (strcmp(mode(), "late") || ++tries > 2)) return 0;
    snprintf(why, n, "drone: no video (test)");
    return -1;
}
int drone_next(dframe_t *f, int ms) {
    if (!strcmp(mode(), "display")) return next_of_display(f);
    static int frames;
    const int late = frames >= 10;
    if (late && !strcmp(mode(), "dies")) return -1;
    if (late && !strcmp(mode(), "silent")) {
        usleep((unsigned)ms * 1000u);
        return 0;
    }
    usleep(33000);
    frames++;
    const int w = late && !strcmp(mode(), "resize") ? 960 : W;
    const size_t len = (size_t)w * H * 3 / 2;
    *f = (dframe_t){ malloc(len), len, w, H, now_us() };
    memset(f->data, 110, len);
    if (!strcmp(mode(), "pan") || !strcmp(mode(), "late")) scene(f->data, w, H, (float)(4 * frames), 0, 0, 1);
    return 1;
}
void drone_counters(lv_counters_t *c) { (void)c; }
void drone_close(void) {}
