// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the motion estimate against pictures moved by known amounts. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scene.h"
#include "track.h"

#define W 240
#define H 180

/* Follow one wall point through `frames` pictures; returns how far the estimate ends off, px. */
static float follow(const char *name, int frames, float vx, float vy, float vturn, float vzoom, int noise, float wobble) {
    static uint8_t img[W * H];
    static tracker t;
    track_reset(&t);
    float x = 30, y = -20, worst = 0;                       /* from the centre */
    int lost = 0;
    for (int i = 0; i <= frames; i++) {
        const float dx = vx * (float)i + wobble * sinf((float)i), dy = vy * (float)i;
        const float turn = vturn * (float)i, zoom = powf(1 + vzoom, (float)i);
        scene(img, W, H, dx, dy, turn, zoom);
        for (int k = 0; noise && k < W * H; k++) {
            const int v = img[k] + rand() % (2 * noise + 1) - noise + (i & 1) * 12;   /* and exposure flicker */
            img[k] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
        }
        motion m;
        const bool known = track_step(&t, img, W, H, &m);
        assert(known || i == 0 || ++lost);
        const float nx = m.a * x - m.b * y + m.tx, ny = m.b * x + m.a * y + m.ty;
        x = nx, y = ny;
        const float tx = zoom * (cosf(turn) * 30 - sinf(turn) * -20) + dx, ty = zoom * (sinf(turn) * 30 + cosf(turn) * -20) + dy;
        if (hypotf(x - tx, y - ty) > worst) worst = hypotf(x - tx, y - ty);
    }
    printf("track: %-18s worst error %.2f px over %d pictures, %d lost\n", name, worst, frames, lost);
    assert(!lost);
    return worst;
}

int main(void) {
    assert(follow("still, noisy", 60, 0, 0, 0, 0, 6, 0) < 1.0f);
    assert(follow("slow drift", 90, 0.3f, -0.2f, 0, 0, 0, 0) < 2.0f);
    assert(follow("pan", 60, 4, 1.5f, 0, 0, 3, 0) < 6.0f);
    assert(follow("fast pan", 30, 14, -6, 0, 0, 0, 0) < 8.0f);
    assert(follow("roll", 60, 0, 0, 0.025f, 0, 0, 0) < 4.0f);
    assert(follow("fly closer", 50, 0, 0, 0, 0.012f, 0, 0) < 4.0f);
    assert(follow("shake", 60, 0, 0, 0, 0, 0, 3) < 2.0f);
    assert(follow("all at once", 60, 2, 1, 0.01f, 0.005f, 3, 0) < 8.0f);

    static uint8_t flat[W * H];
    static tracker t;
    motion m;
    memset(flat, 90, sizeof flat);
    track_reset(&t);
    for (int i = 0; i < 5; i++) assert(!track_step(&t, flat, W, H, &m) && m.a == 1 && m.b == 0 && m.tx == 0 && m.ty == 0);
    assert(!track_step(&t, flat, 20, 20, &m) && !track_step(&t, flat, T_MAX_W + 1, 100, &m));

    static uint8_t big[1440 * 1080], out[T_MAX_W * T_MAX_H];
    int w, h;
    memset(big, 77, sizeof big);
    assert(track_shrink(big, 720, 540, out, &w, &h) == 3 && w == 240 && h == 180 && out[w * h - 1] == 77);
    assert(track_shrink(big, 1440, 1080, out, &w, &h) == 6 && w == 240 && h == 180);
    assert(track_shrink(big, 960, 540, out, &w, &h) == 4 && w == 240 && h == 135);
    assert(track_shrink(big, 100, 80, out, &w, &h) == 1 && w == 100 && h == 80);
    puts("track: flat picture, odd sizes and shrinking ok");
    return 0;
}
