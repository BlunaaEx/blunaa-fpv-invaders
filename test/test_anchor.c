// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: late correction and own plane. The plane and the camera history are stand-ins. */
#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "anchor.h"
#include "camera.h"
#include "plane.h"
#include "render.h"

#define W 1440
#define H 1080

void vlog(const char *fmt, ...) { (void)fmt; }
static uint64_t clock_us = 10000000;
uint64_t now_us(void) { return clock_us; }

/* ---- the plane ---- */
static int open_, opens, visible, shows, moves, hides, closes, px_x, px_y, side_, painted, edge, refuse;
bool plane_open(const char *m, char *why, size_t n) {
    opens++;
    if (refuse) {
        snprintf(why, n, "no");
        return false;
    }
    open_ = 1;
    return true;
}
bool plane_is_open(void) { return open_; }
bool plane_check(void) { return open_; }
bool plane_show(const uint32_t *px, int side, int x, int y) {
    visible = 1;
    shows++;
    side_ = side;
    px_x = x;
    px_y = y;
    painted = 0;
    edge = 0; /* what reaches the edge would be cut off there */
    for (int i = 0; i < side * side; i++) {
        if (!(px[i] >> 24)) continue;
        painted++;
        edge += i < side || i >= side * (side - 1) || i % side == 0 || i % side == side - 1;
    }
    return true;
}
bool plane_move(int x, int y) {
    if (!visible) return false; /* as the real one */
    moves++;
    px_x = x;
    px_y = y;
    return true;
}
void plane_hide(void) {
    visible = 0;
    hides++;
}
void plane_close(void) {
    open_ = 0;
    visible = 0;
    closes++;
}
static uint64_t wait_;
uint64_t plane_wait_us(void) { return wait_; }
void plane_restore(const char *m) {}
plane_counts_t plane_counts(void) { return (plane_counts_t){ 0 }; }

/* ---- the camera history ---- */
static motion newer;
static uint64_t newer_at;
static void (*on_picture)(void);
bool camera_since(uint64_t after, motion *step, uint64_t *newest) {
    if (newer_at <= after) return false;
    *step = newer;
    *newest = newer_at;
    return true;
}
void camera_on_picture(void (*fn)(void)) { on_picture = fn; }

static void one(game *g, float x, float y) {
    game_init(g, 1);
    g->next_spawn = G_NEVER;
    g->a[0] = (g_monster){
        .x = x, .y = y, .size = 200, .born = 1, .hp = 5, .max_hp = 5, .used = true, .next_attack = G_NEVER
    };
}

/* one picture, as main.c does it; true: the monster is on the plane */
static bool draw(game *g, uint32_t *card, uint64_t at) {
    anchor_before_draw(g, clock_us, at, 100000, 10000, 6, W, H);
    game_draw(g, clock_us, card, W, H);
    return anchor_after_draw(g, clock_us);
}

static int painted_in(const uint32_t *card, int x0, int y0, int x1, int y1) {
    int n = 0;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) n += (card[y * W + x] >> 24) != 0;
    return n;
}

/* the middle of what is painted around the monster */
static float middle(const uint32_t *card) {
    double sum = 0, n = 0;
    for (int y = 300; y < 480; y++) /* above the crosshair */
        for (int x = 400; x < 1100; x++)
            if (card[y * W + x] >> 24) {
                sum += x;
                n++;
            }
    return (float)(sum / n);
}

/* a monster on the plane leans with the drone: a new picture for every degree, never cut off */
static void test_leaning(uint32_t *card) {
    game g;
    one(&g, 700, 500);
    g.a[0].size = 330;
    game_horizon(&g, (horizon){ 100, 0 }, true, W, H);
    game_canvas_reset();
    newer_at = 0;
    assert(draw(&g, card, clock_us) && !edge);
    const int s0 = shows;
    g.skyline.lean = .004f; /* a tremble of a quarter degree */
    assert(draw(&g, card, clock_us) && shows == s0);
    for (int kind = 0; kind < G_KINDS; kind++)
        for (int i = 0; i < 12; i++) {
            g.a[0].kind = kind;
            g.skyline.lean = (float)i * .55f;
            const int before = shows;
            assert(draw(&g, card, clock_us) && shows == before + (kind || i) && painted > 4000);
            assert(!edge);
        }
    /* other light, or it stands still: another picture; the same again: none */
    int now = shows;
    g.shade[0] = g.shade[1] = g.shade[2] = 12;
    assert(draw(&g, card, clock_us) && shows == ++now);
    assert(draw(&g, card, clock_us) && shows == now);
    /* no readings: it stands upright in the picture */
    game_horizon(&g, (horizon){ 100, 2 }, false, W, H);
    assert(game_seen(&g, &g.a[0], W, H).lean == 0);
}

int main(void) {
    static uint32_t card[W * H];
    settings set = { .monster_size = 100 };
    game g;
    anchor_start(".");

    /* both off: the card holds the monster, the plane is not touched */
    one(&g, 700, 500);
    anchor_apply(&set);
    game_canvas_reset();
    assert(!draw(&g, card, clock_us) && !g.on_plane && !open_ && !shows);
    assert(painted_in(card, 620, 420, 780, 580) > 4000);
    const float unmoved = middle(card);

    /* late correction on the card: newer pictures moved 10 tracker px = 60 card px to the right */
    set.late = 1;
    anchor_apply(&set);
    newer = (motion){ 1, 0, 10, 0 };
    newer_at = clock_us + 50000;
    clock_us += 33000;
    game_canvas_reset();
    draw(&g, card, clock_us - 1000);
    assert(fabsf(middle(card) - unmoved - 60) < 8);
    assert(g.a[0].x == 700); /* the world itself is not moved */
    set.late = 0;
    anchor_apply(&set);
    newer_at = 0;

    /* own plane: the monster is on it and not on the card; the same picture is only moved */
    set.plane = 1;
    anchor_apply(&set);
    assert(open_ && !on_picture);
    game_canvas_reset();
    assert(draw(&g, card, clock_us) && g.on_plane);
    assert(shows == 1 && side_ == 384 && painted > 4000);
    assert(painted_in(card, 620, 420, 670, 480) == 0); /* where its body was */
    const int x0 = px_x, y0 = px_y;
    assert(x0 == 700 + 240 - 192 && abs(y0 - (500 - 192)) <= 9);
    g.a[0].x = 710; /* moved, same look */
    assert(draw(&g, card, clock_us) && shows == 1 && moves == 1 && px_x == x0 + 10);
    g.a[0].hp = 4; /* hit: drawn anew */
    assert(draw(&g, card, clock_us) && shows == 2);
    g.a[0].x = -300; /* far left: kept inside the screen */
    assert(draw(&g, card, clock_us) && px_x == 0);

    /* with late correction too, the plane follows the camera between two drawn pictures */
    set.late = 1;
    anchor_apply(&set);
    assert(on_picture);
    g.a[0].x = 700;
    newer_at = 0;
    assert(draw(&g, card, clock_us));
    const int before = px_x, m0 = moves;
    newer = (motion){ 1, 0, -5, 0 };
    newer_at = clock_us + 30000;
    on_picture();
    assert(moves == m0 + 1 && px_x == before - 30);
    anchor_report();

    /* the measured delay is used with the plane and its switch on, else the setting */
    assert(anchor_delay(12000) == 12000);
    wait_ = 9000, set.measured_delay = 1;
    anchor_apply(&set);
    assert(anchor_delay(12000) == 14000);
    set.measured_delay = 0;
    anchor_apply(&set);
    assert(anchor_delay(12000) == 12000);

    /* The look-ahead covers the time up to the screen. A picture from 40 ms ago that shows no movement,
     * 10 ms delay: 50 of the 100 ms are left, so half of the look-ahead of 80 px is taken back. */
    g.led = true, g.lead = (motion){ 1, 0, 80, 0 };
    newer_at = 0;
    assert(draw(&g, card, clock_us));
    const int led = px_x;
    newer = motion_still(), newer_at = clock_us + 1;
    clock_us += 40001;
    on_picture();
    assert(px_x == led - 40);
    g.led = false;
    newer_at = 0;
    assert(draw(&g, card, clock_us));
    const int m1 = moves;

    /* hidden: nothing follows any more */
    anchor_hide();
    on_picture();
    assert(moves == m1);

    /* the video was lost and is back: the same picture as before is shown again, not just moved */
    newer_at = 0;
    const int s0 = shows;
    assert(draw(&g, card, clock_us) && shows == s0 + 1 && visible);
    assert(draw(&g, card, clock_us) && shows == s0 + 1);

    /* what is on the card for this monster, the target lock, follows it too */
    static uint32_t lock_card[W * H];
    g.target = 0;
    g.a[0].x = 500; /* clear of the crosshair */
    newer_at = 0;
    game_canvas_reset();
    draw(&g, card, clock_us);
    newer = (motion){ 1, 0, 10, 0 };
    newer_at = clock_us + 30000;
    game_canvas_reset();
    draw(&g, lock_card, clock_us);
    int same = 0, all = 0;
    for (int y = 350; y < 650; y++)
        for (int x = 300; x < 600; x++) /* 60 px further: still left of the crosshair */
            if (card[y * W + x] >> 24) {
                all++;
                same += lock_card[y * W + x + 60] == card[y * W + x];
            }
    assert(all > 200 && same == all);
    g.target = -1;
    g.a[0].x = 700;

    test_leaning(card);

    /* dead or gone: the plane is hidden */
    newer_at = 0;
    g.a[0].used = false;
    const int h0 = hides;
    assert(!draw(&g, card, clock_us) && !g.on_plane && hides > h0);

    /* too large for the plane: back on the card */
    one(&g, 700, 500);
    g.a[0].size = 900;
    assert(!draw(&g, card, clock_us) && !g.on_plane);

    /* switched off: given back. Refused: the card, and no second try until switched again */
    set.plane = 0;
    anchor_apply(&set);
    assert(!open_ && closes == 1);
    refuse = 1;
    set.plane = 1;
    anchor_apply(&set);
    refuse = 0;
    anchor_apply(&set);
    assert(!open_);
    /* given back by plane.c after too many refusals: not taken again every second */
    set.plane = 0;
    anchor_apply(&set);
    set.plane = 1;
    anchor_apply(&set);
    assert(open_);
    open_ = 0;
    const int o0 = opens;
    anchor_apply(&set);
    anchor_apply(&set);
    assert(!open_ && opens == o0 && !on_picture);
    set.plane = 0;
    anchor_apply(&set);
    set.plane = 1;
    anchor_apply(&set);
    assert(open_);
    anchor_stop();
    assert(!open_ && !on_picture);
    puts("anchor: late correction on card and plane, plane content, lean and movement, switches ok");
    return 0;
}
