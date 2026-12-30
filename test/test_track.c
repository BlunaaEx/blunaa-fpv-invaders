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

static uint8_t img[W * H];
static tracker t;

/* Follow one wall point through `frames` pictures; returns how far the estimate ends off, px. */
static float follow(const char *name, int frames, float vx, float vy, float vturn, float vzoom, int noise,
                    float wobble) {
    track_reset(&t);
    float x = 30, y = -20, worst = 0; /* from the centre */
    int lost = 0;
    for (int i = 0; i <= frames; i++) {
        const float dx = vx * (float)i + wobble * sinf((float)i), dy = vy * (float)i;
        const float turn = vturn * (float)i, zoom = powf(1 + vzoom, (float)i);
        scene(img, W, H, dx, dy, turn, zoom);
        for (int k = 0; noise && k < W * H; k++) {
            const int v = img[k] + rand() % (2 * noise + 1) - noise + (i & 1) * 12; /* and exposure flicker */
            img[k] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
        }
        motion m;
        const bool known = track_step(&t, img, W, H, &m);
        assert(known || i == 0 || ++lost);
        const float nx = m.a * x - m.b * y + m.tx, ny = m.b * x + m.a * y + m.ty;
        x = nx;
        y = ny;
        const float tx = zoom * (cosf(turn) * 30 - sinf(turn) * -20) + dx,
                    ty = zoom * (sinf(turn) * 30 + cosf(turn) * -20) + dy;
        if (hypotf(x - tx, y - ty) > worst) worst = hypotf(x - tx, y - ty);
    }
    printf("track: %-22s worst error %.2f px over %d pictures, %d lost\n", name, worst, frames, lost);
    assert(!lost);
    return worst;
}

/* fly closer and back again, or farther and back: the point has to end where it began */
static float there_and_back(const char *name, float factor, int half) {
    track_reset(&t);
    float x = 30, y = -20, worst = 0;
    for (int i = 0; i <= 2 * half; i++) {
        const float way = i <= half ? (float)i / (float)half : (float)(2 * half - i) / (float)half;
        const float zoom = powf(factor, way);
        scene(img, W, H, 0, 0, 0, zoom);
        motion m;
        track_step(&t, img, W, H, &m);
        motion_point(m, 0, 1, &x, &y);
        const float err = hypotf(x - zoom * 30, y - zoom * -20);
        if (err > worst) worst = err;
    }
    const float end = hypotf(x - 30, y + 20);
    printf("track: %-22s worst error %.2f px, back at the start %.2f px, %d places\n", name, worst, end,
           track_places(&t));
    assert(end < 1.5f);
    return worst;
}

/* A picture pans away, moves on unseen (dark frames), and comes back: the estimate is off by the
 * unseen way until a view from before is recognised. Like the game, the test notes where its point
 * was in each view and puts it back there. Returns the error at the end, px. */
static float come_back(bool memory) {
    static struct {
        unsigned serial;
        float x, y;
    } home[T_PLACES];
    memset(home, 0, sizeof home);
    t.no_memory = !memory;
    track_reset(&t);
    float cam = 0, x = 0, y = 0; /* camera position, estimate of a point */
    for (int i = 0; i < 140; i++) {
        const bool dark = i >= 45 && i < 55;
        if (i >= 5 && i < 65) cam -= 5;   /* away: 300 px, 10 steps of it unseen */
        if (i >= 70 && i < 130) cam += 5; /* and back */
        scene(img, W, H, cam, 0, 0, 1);
        if (dark) memset(img, 20, sizeof img);
        motion m;
        const bool known = track_step(&t, img, W, H, &m);
        motion_point(m, 0, 1, &x, &y);
        if (t.returned && home[t.place].serial == t.serial) {
            float px = home[t.place].x, py = home[t.place].y;
            motion_point(t.key_to_prev, 0, 1, &px, &py);
            x = px;
            y = py;
        } else if (known && home[t.place].serial != t.serial) {
            float px = x, py = y;
            motion_point(motion_inverse(t.key_to_prev), 0, 1, &px, &py);
            home[t.place].serial = t.serial;
            home[t.place].x = px;
            home[t.place].y = py;
        }
    }
    t.no_memory = false;
    return fabsf(x - cam);
}

/* Two depths, flying closer: the wall far behind grows less than the ground near by. One motion for
 * the whole picture cannot fit both; this records how far off the near point gets (a known limit). */
static float two_depths(float far_end, float near_end) {
    static uint8_t far[W * H], near[W * H];
    track_reset(&t);
    float x = 40, y = 35, worst = 0;
    for (int i = 0; i <= 80; i++) {
        const float way = i <= 40 ? (float)i / 40 : (float)(80 - i) / 40;
        const float zn = powf(near_end, way);
        scene(far, W, H, 0, 0, 0, powf(far_end, way));
        scene(near, W, H, 0, 0, 0, zn);
        memcpy(img, far, W * H / 2);
        memcpy(img + W * H / 2, near + W * H / 2, W * H / 2);
        motion m;
        track_step(&t, img, W, H, &m);
        motion_point(m, 0, 1, &x, &y);
        const float err = hypotf(x - zn * 40, y - zn * 35);
        if (err > worst) worst = err;
    }
    printf("track: two depths %.2f/%.2f: near point worst %.1f px, back at the start %.1f px\n", far_end,
           near_end, worst, hypotf(x - 40, y - 35));
    return worst;
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    assert(follow("still, noisy", 60, 0, 0, 0, 0, 6, 0) < 1.0f);
    assert(follow("slow drift", 90, 0.3f, -0.2f, 0, 0, 0, 0) < 2.0f);
    assert(follow("pan", 60, 4, 1.5f, 0, 0, 3, 0) < 6.0f);
    assert(follow("fast pan", 30, 14, -6, 0, 0, 0, 0) < 8.0f);
    assert(follow("roll", 60, 0, 0, 0.025f, 0, 0, 0) < 4.0f);
    assert(follow("fly closer", 50, 0, 0, 0, 0.012f, 0, 0) < 4.0f);
    assert(follow("fly away", 50, 0, 0, 0, -0.008f, 0, 0) < 4.0f);
    assert(follow("shake", 60, 0, 0, 0, 0, 0, 3) < 2.0f);
    assert(follow("all at once", 60, 2, 1, 0.01f, 0.005f, 3, 0) < 8.0f);

    assert(there_and_back("closer and back", 1.8f, 40) < 3.0f);
    assert(there_and_back("farther and back", 0.6f, 40) < 3.0f);
    assert(there_and_back("fast closer and back", 1.8f, 10) < 5.0f);

    assert(two_depths(1.2f, 1.8f) < 45); /* measured about 30 px: see the research paper */
    assert(two_depths(0.85f, 0.6f) < 20);

    const float without = come_back(false), with = come_back(true);
    printf("track: after unseen movement: error %.1f px without memory, %.1f px with it\n", without, with);
    assert(without > 30 && with < 3);

    static uint8_t flat[W * H];
    motion m;
    memset(flat, 90, sizeof flat);
    track_reset(&t);
    for (int i = 0; i < 8; i++)
        assert(!track_step(&t, flat, W, H, &m) && m.a == 1 && m.b == 0 && m.tx == 0 && m.ty == 0);
    assert(track_places(&t) == 1); /* nothing to hold on to is not remembered */
    assert(!track_step(&t, flat, 20, 20, &m) && !track_step(&t, flat, T_MAX_W + 1, 100, &m));

    /* lens: redo undoes undo, and with k1 0 a point moves exactly as without */
    for (float k1 = -0.2f; k1 <= 0.25f; k1 += 0.05f) {
        float x = 700, y = -500;
        lens_undo(k1, 900, &x, &y);
        lens_redo(k1, 900, &x, &y);
        assert(fabsf(x - 700) < 0.5f && fabsf(y + 500) < 0.5f);
    }
    t.k1 = 0.05f;
    assert(follow("pan, lens setting on", 40, 3, 1, 0, 0, 0, 0) < 8.0f);
    t.k1 = 0;

    static uint8_t big[1440 * 1080], out[T_MAX_W * T_MAX_H];
    int w, h;
    for (int i = 0; i < 1440 * 1080; i++) big[i] = (uint8_t)(i * 7 + i / 1440);
    assert(track_shrink(big, 720, 540, out, &w, &h) == 3 && w == 240 && h == 180);
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            unsigned s = 0;
            for (int v = 0; v < 3; v++)
                for (int u = 0; u < 3; u++) s += big[(j * 3 + v) * 720 + i * 3 + u];
            assert(out[j * w + i] == (s + 4) / 9);
        }
    assert(track_shrink(big, 1440, 1080, out, &w, &h) == 6 && w == 240 && h == 180);
    assert(track_shrink(big, 960, 540, out, &w, &h) == 4 && w == 240 && h == 135);
    assert(track_shrink(big, 100, 80, out, &w, &h) == 1 && w == 100 && h == 80);
    puts("track: flat picture, odd sizes, lens model and shrinking ok");
    return 0;
}
