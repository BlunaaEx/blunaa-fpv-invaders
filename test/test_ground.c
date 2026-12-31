// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the patches of ground under a monster are found again, or it is said that they are not; and the light
 * around it. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ground.h"
#include "light.h"
#include "scene.h"

#define W 240
#define H 180
static uint8_t px[W * H];
static const ground_view V = { px, W, H };

/* where the wall point that was at x, y first is now */
static void put(float dx, float dy, float turn, float zoom, float x, float y, float *u, float *v) {
    const float qx = x - W / 2, qy = y - H / 2;
    *u = W / 2 + zoom * (cosf(turn) * qx - sinf(turn) * qy) + dx;
    *v = H / 2 + zoom * (sinf(turn) * qx + cosf(turn) * qy) + dy;
}

/* The tracker says nothing of the movement (or half of it): the ground is followed all the same, and errors do
 * not add up over many pictures. */
static void test_followed(void) {
    for (int half = 0; half < 2; half++) {
        ground g;
        memset(&g, 0, sizeof g);
        scene(px, W, H, 0, 0, 0, 1);
        ground_point at = { 130, 110, 34, 0 };
        assert(!ground_follow(&g, V, &at, 0, 0, true)); /* the first picture: taken only */
        assert(g.spot[0].have && g.spot[1].have && g.spot[2].have);
        float dx = 0;
        for (int i = 1; i <= 120; i++) {
            const float step = 1.3f * sinf((float)i * .06f);
            dx += step;
            scene(px, W, H, dx, dx * .3f, 0, 1);
            if (half) at.x += step / 2;
            assert(ground_follow(&g, V, &at, half ? step / 2 : 0, 0, true) && g.held && !g.guessed);
            assert(hypotf(at.x - 130 - dx, at.y - 110 - dx * .3f) < .6f && fabsf(at.size - 34) < 1.2f);
        }
        assert(fabsf(dx) > 3 && g.found == 120 && g.looked == 120);
    }
}

/* Coming closer and rolling: the patches are taken anew now and then, and the size is measured. */
static void test_closer(void) {
    ground g;
    memset(&g, 0, sizeof g);
    scene(px, W, H, 0, 0, 0, 1);
    ground_point at = { 128, 100, 30, 0 };
    ground_follow(&g, V, &at, 0, 0, true);
    float x = 0, y = 0, turn = 0, zoom = 1;
    for (int i = 1; i <= 150; i++) {
        turn = .3f * sinf((float)i * .03f);
        zoom = 1 + (float)i * .005f;
        scene(px, W, H, 0, 0, turn, zoom);
        at.lean = -turn; /* the tracker tells how it rolls */
        assert(ground_follow(&g, V, &at, 0, 0, true));
        put(0, 0, turn, zoom, 128, 100, &x, &y);
        assert(hypotf(at.x - x, at.y - y) < 2);
    }
    assert(g.taken > 6 && fabsf(at.size / (30 * zoom) - 1) < .08f);
}

/* Lost for a while: found within the wider search, else taken anew where it is, and then known as a guess. */
static void test_lost(void) {
    ground g;
    memset(&g, 0, sizeof g);
    scene(px, W, H, 0, 0, 0, 1);
    ground_point at = { 120, 100, 32, 0 };
    ground_follow(&g, V, &at, 0, 0, true);
    static uint8_t dark[W * H];
    for (int i = 0; i < 10; i++) {
        assert(!ground_follow(&g, (ground_view){ dark, W, H }, &at, 0, 0, false) && !g.held);
        assert(at.x == 120 && at.y == 100 && at.size == 32); /* nothing is changed */
    }
    assert(!ground_follow(&g, (ground_view){ NULL, 0, 0 }, &at, 0, 0, true));
    scene(px, W, H, 11, -7, 0, 1); /* it has moved meanwhile */
    assert(ground_follow(&g, V, &at, 0, 0, true) && !g.guessed);
    assert(hypotf(at.x - 131, at.y - 93) < .5f);
    /* too far: it stays where the game has it, and in the end other ground is taken */
    scene(px, W, H, 80, 60, 0, 1);
    const ground_point before = at;
    int n = 0;
    while (!g.guessed) {
        assert(!ground_follow(&g, V, &at, 0, 0, true) && at.x == before.x && ++n < 60);
    }
    assert(n > 20 && ground_follow(&g, V, &at, 0, 0, true) && g.guessed && fabsf(at.x - before.x) < .5f);
    ground_forget(&g);
    assert(!g.guessed && !g.spot[1].have);
}

/* What cannot be followed is not: a plain surface, a straight edge, a part of the drone in the picture. */
static void test_refused(void) {
    ground g;
    memset(&g, 0, sizeof g);
    ground_point at = { 120, 100, 32, 0 };
    memset(px, 120, sizeof px);
    for (int i = 0; i < W * H; i += 3) px[i] = 123;
    ground_follow(&g, V, &at, 0, 0, true);
    assert(!g.spot[0].have && !g.spot[1].have && !g.spot[2].have);
    for (int i = 0; i < W * H; i++) px[i] = i / W < 100 ? 60 : 180;
    ground_follow(&g, V, &at, 0, 0, true);
    assert(!g.spot[1].have);
    /* the picture moves by 4 px, but what is at its feet does not: that is on the drone */
    scene(px, W, H, 0, 0, 0, 1);
    ground_follow(&g, V, &at, 0, 0, true);
    assert(g.spot[1].have);
    at.x += 4;
    assert(!ground_follow(&g, V, &at, 4, 0, true) && at.x == 124);
    /* tiny, or beyond the picture */
    at.size = 2;
    assert(!ground_follow(&g, V, &at, 0, 0, true));
    ground_forget(&g);
    at = (ground_point){ -60, 400, 32, 0 };
    for (int i = 0; i < 3; i++) assert(!ground_follow(&g, V, &at, 0, 0, true) && !g.spot[1].have);
    /* at the lower edge the patches are taken a little higher, inside the picture */
    at = (ground_point){ 120, H - 2, 40, 0 };
    ground_follow(&g, V, &at, 0, 0, true);
    assert(g.spot[1].have && g.spot[1].down < 0);
    assert(ground_follow(&g, V, &at, 0, 0, true) && fabsf(at.y - (H - 2)) < .3f);
}

/* The monster walks: the ground stays, the monster does not. */
static void test_walked(void) {
    ground g;
    memset(&g, 0, sizeof g);
    scene(px, W, H, 0, 0, 0, 1);
    ground_point at = { 100, 100, 32, .2f };
    ground_follow(&g, V, &at, 0, 0, true);
    for (int i = 1; i <= 90; i++) {
        at.x += .02f * 32 * cosf(.2f);
        at.y -= .02f * 32 * sinf(.2f);
        ground_walk(&g, .02f, 0);
        const float x = at.x, y = at.y;
        assert(ground_follow(&g, V, &at, 0, 0, true));
        assert(hypotf(at.x - x, at.y - y) < .3f);
    }
    assert(g.taken > 3 && fabsf(g.spot[1].along) < 1.3f); /* patches left behind were taken anew */
}

static void test_light(void) {
    light_map m;
    memset(&m, 128, sizeof m);
    memset(m.y, 105, sizeof m.y);
    lighting l = { 0 };
    light_step(&l, &m, .5f, .5f, .2f, 0);
    assert(l.set && l.shade[0] == 16 && l.shade[1] == 16 && l.shade[2] == 16); /* as painted */
    /* night falls: darker, but slowly and never black */
    memset(m.y, 10, sizeof m.y);
    light_step(&l, &m, .5f, .5f, .2f, 33000);
    assert(l.shade[0] >= 15);
    for (int i = 0; i < 100; i++) light_step(&l, &m, .5f, .5f, .2f, 33000);
    assert(l.shade[0] >= 9 && l.shade[0] <= 11 && l.shade[2] == l.shade[0]);
    /* only what is around it counts: bright on the left */
    memset(m.y, 60, sizeof m.y);
    for (int j = 0; j < LIGHT_H; j++) memset(m.y[j], 230, 5);
    lighting left = { 0 }, right = { 0 };
    light_step(&left, &m, .1f, .5f, .15f, 0);
    light_step(&right, &m, .9f, .5f, .15f, 0);
    assert(left.shade[1] == 18 && right.shade[1] == 12);
    /* on a lawn it turns a little green, on red ground a little red */
    memset(m.y, 105, sizeof m.y);
    memset(m.u, 100, sizeof m.u);
    memset(m.v, 100, sizeof m.v);
    lighting lawn = { 0 };
    light_step(&lawn, &m, .5f, .5f, .2f, 0);
    assert(lawn.shade[1] > 16 && lawn.shade[0] < 16 && lawn.shade[2] < 16 && lawn.shade[2] >= 13);
    /* a tremble of the light changes nothing */
    lighting still = { 0 };
    memset(&m, 128, sizeof m);
    light_step(&still, &m, .5f, .5f, .2f, 0);
    const uint8_t was = still.shade[1];
    for (int i = 0; i < 200; i++) {
        memset(m.y, 128 + (i & 1 ? 4 : -4), sizeof m.y);
        light_step(&still, &m, .5f, .5f, .2f, 33000);
        assert(still.shade[1] == was);
    }
    /* outside the picture there is nothing to go by: as before */
    light_step(&still, &m, 5, 5, .2f, 33000);
    assert(still.shade[1] == was);
    lighting none = { 0 };
    light_step(&none, &m, 5, 5, .2f, 33000);
    assert(none.shade[0] == 16);
}

int main(void) {
    test_followed();
    test_closer();
    test_lost();
    test_refused();
    test_walked();
    test_light();
    puts("ground: followed, measured, lost and found, refused where it says nothing; light ok");
    return 0;
}
