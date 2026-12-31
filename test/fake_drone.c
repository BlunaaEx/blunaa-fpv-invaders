// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host stand-in for the camera. FAKE_DRONE picks the scenario:
 *   (unset)  grey 720x540 frames        pan     a textured wall, moving 4 px per frame
 *   novideo  opening fails              dies    the service dies after 10 frames
 *   silent   no frame after 10          resize  960x540 after 10 frames
 *   late     opening fails twice, then as pan */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "bridge.h"
#include "scene.h"

#define W 720
#define H 540

static const char *mode(void) {
    const char *m = getenv("FAKE_DRONE");
    return m ? m : "";
}

int drone_open(int s, int fps, char *why, size_t n) {
    (void)s;
    (void)fps;
    static int tries;
    if (strcmp(mode(), "novideo") && (strcmp(mode(), "late") || ++tries > 2)) return 0;
    snprintf(why, n, "drone: no video (test)");
    return -1;
}
int drone_next(dframe_t *f, int ms) {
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
