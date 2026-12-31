// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the box between the camera thread and the game. A drawing loop slower than the camera
 * must get a fresh picture, with the movement of the pictures in between included. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "bridge.h"
#include "camera.h"
#include "core.h"
#include "scene.h"
#include "source.h"

#define FW        720
#define FH        540
#define PERIOD_US 33000
#define PAN       6 /* camera px per picture: 2 px in the tracker's picture */

int stopping(void) { return 0; }
uint64_t now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

void vlog(const char *fmt, ...) { (void)fmt; }

static int made;         /* pictures the fake drone has handed out */
static int lose_at = -1; /* the video is reported lost while waiting for this picture */
static int64_t age;      /* how long each has been on the screen when it is handed out, us */
static int asked;        /* the source the camera side asks for */
int source_next(dframe_t *out, int ms, int want, int64_t *shown) {
    (void)ms;
    asked = want;
    static uint64_t next;
    const uint64_t t = now_us();
    if (next > t) usleep((useconds_t)(next - t));
    next = now_us() + PERIOD_US;
    if (made == lose_at) camera_forget();
    uint8_t *data = malloc(FW * FH * 3 / 2);
    for (int i = FW * FH; i < FW * FH * 3 / 2; i += 2) { /* colour: U grows to the right, V downwards */
        data[i] = (uint8_t)(50 + i % FW * 100 / FW);
        data[i + 1] = (uint8_t)(60 + (i - FW * FH) / FW * 100 / (FH / 2));
    }
    scene(data, FW, FH, (float)(PAN * made), 0, 0, 1);
    made++;
    *out = (dframe_t){ data, FW * FH * 3 / 2, FW, FH, now_us() };
    *shown = (int64_t)out->pts_us - age;
    return 1;
}

static void test_fold(void) {
    const motion right = { 1, 0, 2, 0 }, grow = { 1.1f, 0, 0, 0 };
    sighting w = {
        .kind = 1, .fw = FW, .fh = FH, .shrink = 3, .serial = 4, .step = right, .known = true, .at = 10
    };
    sighting n = w;
    n.step = grow;
    n.at = 20;
    n.place = 2;
    assert(sighting_fold(&w, &n));
    assert(w.at == 20 && w.place == 2 && w.folded == 1 && w.known);
    assert(fabsf(w.step.a - 1.1f) < 1e-5f && fabsf(w.step.tx - 2.2f) < 1e-5f); /* first right, then grow */
    n.known = false;
    assert(sighting_fold(&w, &n) && !w.known && w.folded == 2);
    const sighting before = w;
    n = w;
    n.serial = 5;
    assert(!sighting_fold(&w, &n)); /* another reference view */
    n = w;
    n.fw = 1280;
    assert(!sighting_fold(&w, &n)); /* another picture size */
    n = w;
    n.kind = 0;
    assert(!sighting_fold(&w, &n)); /* the video stopped */
    assert(!memcmp(&w, &before, sizeof w));
    n = w;
    w.returned = true;
    assert(!sighting_fold(&w, &n)); /* the correction must still be applied */
}

/* The video is lost while the camera side waits for a picture: that picture starts afresh. */
static void test_forget_while_waiting(void) {
    camera_configure(0, 1, SOURCE_AUTO);
    sighting s;
    for (int i = 0; i < 3; i++) assert(camera_next(&s) && s.kind == 1);
    assert(s.known); /* without a thread: looks itself */
    lose_at = made;
    assert(camera_next(&s) && !s.known);
    lose_at = -1;
    made = 0;
    camera_forget(); /* the next test starts afresh */
}

/* A game that needs 80 ms a picture, while the camera delivers every 33 ms. */
static void test_slow_game(void) {
    camera_configure(0, 1, SOURCE_AUTO);
    assert(camera_start_thread());
    core_want(true); /* whether or not it is granted here */
    float moved = 0;
    uint64_t age = 0;
    unsigned seen = 0, folded = 0, unknown = 0;
    int taken = 0;
    while (made < 60) {
        sighting s;
        assert(camera_next(&s) && s.kind == 1);
        const uint64_t a = now_us() - s.at;
        if (taken++ > 2) {
            age += a;
            seen++;
        }
        folded += s.folded;
        moved += s.step.tx;
        unknown += !s.known;
        usleep(80000);
    }
    camera_stop();
    const unsigned long mean = (unsigned long)(age / seen / 1000u);
    const float want = (float)(taken + (int)folded - 1) * PAN / 3;
    printf("camera: %d taken, %u folded, mean age %lu ms, moved %.1f of %.1f px\n", taken, folded, mean,
           moved, want);
    assert(folded > 10);                                     /* the camera side did not stand still */
    assert(mean < 60);                                       /* waiting for the game would give about 80 */
    if (!unknown) assert(fabsf(moved - want) < 0.1f * want); /* no movement lost */
}

/* The movements of the pictures after a given one, together. */
static void test_since(void) {
    motion m;
    uint64_t newest, first = 0, third = 0;
    sighting s;
    for (int i = 0; i < 5; i++) { /* without a thread: one by one */
        assert(camera_next(&s));
        if (i == 0) first = s.at;
        if (i == 2) third = s.at;
    }
    assert(camera_since(third, &m, &newest) && newest == s.at);
    assert(fabsf(m.tx - 2 * PAN / 3.0f) < .6f && fabsf(m.ty) < .6f); /* two pictures, a third of camera px */
    assert(camera_since(first, &m, &newest) && fabsf(m.tx - 4 * PAN / 3.0f) < 1.2f);
    assert(!camera_since(s.at, &m, &newest)); /* nothing newer */
    for (int i = 0; i < 40; i++) assert(camera_next(&s));
    assert(!camera_since(first, &m, &newest)); /* too long ago: not all of it known */
}

/* The reduced picture belonging to a sighting, with the light in it; only the last ones are there. */
static void test_picture(void) {
    static picture p, q;
    sighting s, old;
    assert(camera_next(&old) && camera_picture(old.at, &p));
    assert(p.at == old.at && p.w == FW / 3 && p.h == FH / 3);
    unsigned long sum = 0;
    for (int i = 0; i < p.w * p.h; i++) sum += p.px[i];
    const int mean = (int)(sum / (unsigned long)(p.w * p.h));
    int light = 0;
    for (int j = 0; j < LIGHT_H; j++)
        for (int i = 0; i < LIGHT_W; i++) {
            light += p.light.y[j][i];
            assert(abs(p.light.u[j][i] - (50 + (2 * i + 1) * 50 / LIGHT_W)) <= 3);
            assert(abs(p.light.v[j][i] - (60 + (2 * j + 1) * 50 / LIGHT_H)) <= 4);
        }
    assert(abs(light / (LIGHT_W * LIGHT_H) - mean) <= 3);
    assert(camera_next(&s) && camera_picture(old.at, &q) && !memcmp(p.px, q.px, (size_t)p.w * (size_t)p.h));
    assert(camera_picture(s.at, &q) && memcmp(p.px, q.px, (size_t)p.w * (size_t)p.h));
    for (int i = 0; i < 3; i++) assert(camera_next(&s));
    assert(!camera_picture(old.at, &q) && !camera_picture(0, &q));
}

/* How long the display had been showing a picture goes with it; what cannot be is cut off. */
static void test_age(void) {
    sighting s;
    camera_configure(0, 1, SOURCE_SERVICE);
    age = 12000;
    assert(camera_next(&s) && asked == SOURCE_SERVICE && s.age_us >= 12000 && s.age_us < 40000);
    age = -9000; /* it is not on the screen yet */
    assert(camera_next(&s) && s.age_us >= -9000 && s.age_us < 0);
    age = 5000000;
    assert(camera_next(&s) && s.age_us == 200000);
    age = -5000000;
    assert(camera_next(&s) && s.age_us == -200000);
    age = 0;
    assert(camera_tid() == 0);
}

int main(void) {
    test_age();
    camera_forget();
    test_picture();
    test_since();
    test_fold();
    test_forget_while_waiting();
    test_slow_game();
    puts("camera ok");
    return 0;
}
