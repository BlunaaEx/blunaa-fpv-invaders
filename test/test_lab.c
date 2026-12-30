// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the two Lab switches. The plane and the camera history are stand-ins. */
#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "camera.h"
#include "lab.h"
#include "plane.h"
#include "render.h"

#define W 1440
#define H 1080

void vlog(const char *fmt, ...) { (void)fmt; }
static uint64_t clock_us = 10000000;
uint64_t now_us(void) { return clock_us; }

/* ---- the plane ---- */
static int open_, shows, moves, hides, closes, px_x, px_y, side_, painted, refuse;
bool plane_open(const char *m, char *why, size_t n) { if (refuse) { snprintf(why, n, "no"); return false; } open_ = 1; return true; }
bool plane_is_open(void) { return open_; }
bool plane_show(const uint32_t *px, int side, int x, int y) {
    shows++, side_ = side, px_x = x, px_y = y, painted = 0;
    for (int i = 0; i < side * side; i++) painted += (px[i] >> 24) != 0;
    return true;
}
bool plane_move(int x, int y) { moves++, px_x = x, px_y = y; return true; }
void plane_hide(void) { hides++; }
void plane_close(void) { open_ = 0, closes++; }
void plane_restore(const char *m) {}
plane_counts_t plane_counts(void) { return (plane_counts_t){ 0 }; }

/* ---- the camera history ---- */
static motion newer;
static uint64_t newer_at;
static void (*on_picture)(void);
bool camera_since(uint64_t after, motion *step, uint64_t *newest) {
    if (newer_at <= after) return false;
    *step = newer, *newest = newer_at;
    return true;
}
void camera_on_picture(void (*fn)(void)) { on_picture = fn; }

static void one(game *g, float x, float y) {
    game_init(g, 1);
    g->next_spawn = G_NEVER;
    g->a[0] = (g_alien){ .x = x, .y = y, .size = 200, .born = 1, .hp = 5, .max_hp = 5, .used = true, .next_attack = G_NEVER };
}

/* one picture through the lab, as main.c does it; returns where the card has the monster's paint */
static bool draw(game *g, uint32_t *card, uint64_t at) {
    lab_before_draw(g, at, 100000, 6, W, H);
    game_draw(g, clock_us, card, W, H);
    return lab_after_draw(g, clock_us);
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
    for (int y = 300; y < 480; y++)                        /* above the crosshair */
        for (int x = 400; x < 1100; x++)
            if (card[y * W + x] >> 24) sum += x, n++;
    return (float)(sum / n);
}

int main(void) {
    static uint32_t card[W * H];
    settings set = { .monster_size = 100 };
    game g;
    lab_start(".");

    /* both off: the card holds the monster, the plane is not touched */
    one(&g, 700, 500);
    lab_apply(&set, &g);
    game_canvas_reset();
    assert(!draw(&g, card, clock_us) && !g.on_plane && !g.tag && !open_ && !shows);
    assert(painted_in(card, 620, 420, 780, 580) > 4000);
    const float unmoved = middle(card);

    /* late correction on the card: newer pictures moved 10 tracker px = 60 card px to the right */
    set.late = 1;
    lab_apply(&set, &g);
    newer = (motion){ 1, 0, 10, 0 }, newer_at = clock_us + 50000;
    clock_us += 33000;
    game_canvas_reset();
    draw(&g, card, clock_us - 1000);
    assert(fabsf(middle(card) - unmoved - 60) < 8);
    assert(g.a[0].x == 700);                                   /* the world itself is not moved */
    set.late = 0;
    lab_apply(&set, &g);
    newer_at = 0;

    /* own plane: the monster is on it and not on the card; the same picture is only moved */
    set.plane = 1, set.tag = 1;
    lab_apply(&set, &g);
    assert(open_ && !on_picture);
    game_canvas_reset();
    assert(draw(&g, card, clock_us) && g.on_plane && g.tag == (TAG_SHOWN | TAG_PLANE));
    assert(shows == 1 && side_ == 384 && painted > 4000);
    assert(painted_in(card, 620, 420, 670, 480) == 0);       /* where its body was */
    const int x0 = px_x, y0 = px_y;
    assert(x0 == 700 + 240 - 192 && abs(y0 - (500 - 192)) <= 9);
    g.a[0].x = 710;                                            /* moved, same look */
    assert(draw(&g, card, clock_us) && shows == 1 && moves == 1 && px_x == x0 + 10);
    g.a[0].hp = 4;                                             /* hit: drawn anew */
    assert(draw(&g, card, clock_us) && shows == 2);
    g.a[0].x = -300;                                           /* far left: kept inside the screen */
    assert(draw(&g, card, clock_us) && px_x == 0);

    /* with late correction too, the plane follows the camera between two drawn pictures */
    set.late = 1;
    lab_apply(&set, &g);
    assert(on_picture);
    g.a[0].x = 700;
    newer_at = 0;
    assert(draw(&g, card, clock_us));
    const int before = px_x, m0 = moves;
    newer = (motion){ 1, 0, -5, 0 }, newer_at = clock_us + 30000;
    on_picture();
    assert(moves == m0 + 1 && px_x == before - 30);
    assert(g.tag == (TAG_SHOWN | TAG_LATE | TAG_PLANE));
    lab_report();

    /* hidden: nothing follows any more */
    lab_hide();
    on_picture();
    assert(moves == m0 + 1);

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
    lab_apply(&set, &g);
    assert(!open_ && closes == 1);
    refuse = 1, set.plane = 1;
    lab_apply(&set, &g);
    refuse = 0;
    lab_apply(&set, &g);
    assert(!open_);
    set.plane = 0, lab_apply(&set, &g), set.plane = 1, lab_apply(&set, &g);
    assert(open_);
    lab_stop();
    assert(!open_ && !on_picture);
    puts("lab: late correction on card and plane, plane content and movement, switches ok");
    return 0;
}
