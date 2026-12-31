// SPDX-License-Identifier: AGPL-3.0-or-later
/* See anchor.h. */
#include "anchor.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "art.h"
#include "bridge.h"
#include "camera.h"
#include "draw.h"
#include "overlay.h"
#include "plane.h"
#include "render.h"

static bool want_late, want_plane, want_measured;
static bool plane_taken;   /* we opened it; it may have been given back since (plane.c) */
static bool plane_gave_up; /* not to be had: left alone until the switch was off */
static char marker[300];

/* what a drawing was made from and for */
typedef struct {
    int slot;       /* the monster, -1 none */
    uint64_t at;    /* when the camera picture was taken */
    uint64_t ahead; /* the look-ahead it was drawn with */
    uint64_t delay; /* from handing it over to the screen */
    float k;        /* card px per tracker px */
    int w, h;       /* the card */
} moment;

static const game *drawn_game;
static moment drawn; /* the picture now being drawn */

/* what is on the plane, for the camera thread to move; under mu */
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static struct {
    bool active;
    game g; /* a copy: the main thread goes on with the real one */
    moment m;
    int side, x, y; /* x, y: the plane's top left without any late shift */
} on_plane;

static struct {
    unsigned long applied;
    float px;
} late;

/* The monster that moves: alive and shown. -1: none. */
static int living(const game *g, uint64_t now) {
    for (int i = 0; i < G_MONSTERS; i++)
        if (!g->a[i].died && game_present(&g->a[i], now)) return i;
    return -1;
}

/* How far the monster has to move for the pictures taken since the one it was drawn for. The part of
 * the look-ahead that is left reaches from the newest of them to the moment it will be on the screen. */
static bool shift_for(const game *g, const moment *m, float *dx, float *dy) {
    motion newer;
    uint64_t newest;
    if (m->slot < 0 || !camera_since(m->at, &newer, &newest)) return false;
    newer.tx *= m->k;
    newer.ty *= m->k;
    const float left = (float)(int64_t)(now_us() + m->delay - newest);
    const float remain = m->ahead ? fmaxf(0, fminf(1, left / (float)m->ahead)) : 0;
    game_late(g, &g->a[m->slot], newer, remain, m->w, m->h, dx, dy);
    return true;
}

static void count(float dx, float dy) {
    const float d = hypotf(dx, dy);
    if (d >= 1) {
        late.applied++;
        late.px += d;
    }
}

/* The card's late correction (render.h). With the monster on its plane too: its target lock, the
 * fireballs and the pick-ups are on the card and have to move with it. */
static bool on_card(void *ctx, float *dx, float *dy) {
    (void)ctx;
    if (!shift_for(drawn_game, &drawn, dx, dy)) return false;
    if (drawn_game->on_plane) return true; /* counted where the plane is moved */
    pthread_mutex_lock(&mu);
    count(*dx, *dy);
    pthread_mutex_unlock(&mu);
    return true;
}

static int clamp(int v, int max) { return v < 0 ? 0 : v > max ? max : v; }

/* the camera thread, after each picture: the plane follows while the next one is drawn */
static void follow(void) {
    pthread_mutex_lock(&mu);
    float dx, dy;
    if (on_plane.active && shift_for(&on_plane.g, &on_plane.m, &dx, &dy) &&
        plane_move(clamp(on_plane.x + (int)lroundf(dx), SCREEN_W - on_plane.side),
                   clamp(on_plane.y + (int)lroundf(dy), SCREEN_H - on_plane.side)))
        count(dx, dy);
    pthread_mutex_unlock(&mu);
}

void anchor_start(const char *run_dir) {
    snprintf(marker, sizeof marker, "%s/arhome.stopped", run_dir);
    plane_restore(marker);
}

static void plane_take(void) {
    char why[100];
    plane_taken = plane_open(marker, why, sizeof why);
    plane_gave_up = !plane_taken;
    if (plane_taken)
        vlog("plane: GFX1 taken, dji_arhome stopped, the goggles' UI is above");
    else
        vlog("plane: %s; the monster stays on the card", why);
}

static void plane_leave(void) {
    pthread_mutex_lock(&mu);
    on_plane.active = false;
    pthread_mutex_unlock(&mu);
    plane_close();
    plane_taken = false;
}

void anchor_apply(const settings *set) {
    want_late = set->late;
    want_plane = set->plane;
    want_measured = set->measured_delay;
    if (plane_taken && !plane_check()) { /* refused too often, or in the way */
        plane_taken = false;
        plane_gave_up = true;
    }
    if (!want_plane) {
        plane_gave_up = false;
        if (plane_taken) plane_leave();
    } else if (!plane_taken && !plane_gave_up)
        plane_take();
    camera_on_picture(want_late && plane_taken ? follow : NULL);
    if (!want_late) game_late_hook(NULL, NULL);
}

/* the side of the square picture that holds a monster of this size with its bar; 0: too large */
static int side_for(float size) {
    const int need = (int)(size * 1.5f) + 16;
    const int side = (need + 127) / 128 * 128;
    return side <= PLANE_MAX_SIDE ? side : 0;
}

/* A picture handed over is shown from the top to the bottom of the screen: half of that at 100 Hz. */
#define SCAN_US 5000u

uint64_t anchor_delay(uint64_t set_us) {
    const uint64_t measured = want_measured && plane_is_open() ? plane_wait_us() : 0;
    return measured ? measured + SCAN_US : set_us;
}

void anchor_before_draw(game *g, uint64_t now, uint64_t at, uint64_t ahead_us, uint64_t delay_us, float k,
                        int w, int h) {
    const int slot = living(g, now);
    drawn_game = g;
    drawn = (moment){ slot, at, ahead_us, delay_us, k, w, h };
    g->on_plane =
        want_plane && slot >= 0 && plane_is_open() && side_for(game_seen(g, &g->a[slot], w, h).size) > 0;
    game_late_hook(want_late && slot >= 0 ? on_card : NULL, NULL);
}

/* everything the picture on the plane depends on */
typedef struct {
    int kind, view, frame, flash, hit, side, x, y, size, hp, max_hp, coarse, lean, ground;
    uint64_t growing, shade; /* 64 bit, both: no gaps, it is compared with memcmp */
} content;

bool anchor_after_draw(const game *g, uint64_t now) {
    static uint32_t px[PLANE_MAX_SIDE * PLANE_MAX_SIDE];
    static uint8_t dirty[GFX_TILES];
    static content last;
    static bool have_last;
    pthread_mutex_lock(&mu);
    on_plane.active = false; /* the camera thread waits for the new one */
    pthread_mutex_unlock(&mu);
    const int slot = drawn.slot, w = drawn.w, h = drawn.h;
    if (!g->on_plane || slot < 0 || !g->a[slot].used || g->a[slot].died) {
        plane_hide();
        have_last = false;
        return false;
    }
    g_monster a = game_seen(g, &g->a[slot], w, h);
    const int side = side_for(a.size);
    if (!side) {
        plane_hide();
        have_last = false;
        return false;
    }
    float dx = 0, dy = 0;
    if (want_late && shift_for(g, &drawn, &dx, &dy)) {
        pthread_mutex_lock(&mu);
        count(dx, dy);
        pthread_mutex_unlock(&mu);
    }
    /* where the monster's centre is on the screen, and the plane around it */
    const int sx = (int)lroundf(a.x) + (SCREEN_W - w) / 2,
              sy = (int)lroundf(a.y + draw_bob(&a, slot, now)) + (SCREEN_H - h) / 2;
    const int x = sx - side / 2, y = sy - side / 2;
    const int px0 = clamp(x + (int)lroundf(dx), SCREEN_W - side),
              py0 = clamp(y + (int)lroundf(dy), SCREEN_H - side);
    content c;
    memset(&c, 0, sizeof c); /* compared with memcmp */
    c.kind = a.kind;
    c.view = g->view;
    c.side = side;
    c.hp = a.hp;
    c.max_hp = a.max_hp;
    c.coarse = g->coarse;
    c.frame = draw_frame(&a, slot, now);
    c.hit = a.hit_at && now - a.hit_at < HIT_SHOW_US ? 1 + (int)((now - a.hit_at) / 30000u) : 0;
    c.flash = a.hit_at && now - a.hit_at < 120000u;
    c.x = sx + (int)lroundf(dx) - px0;
    c.y = sy + (int)lroundf(dy) - py0; /* the middle, unless at an edge */
    c.size = (int)(a.size / 4) * 4;
    c.lean = (int)lroundf(a.lean * 57.3f); /* whole degrees: not a new picture for every tremble */
    c.ground = (int)lroundf(a.ground * 20);
    c.shade = (uint64_t)a.shade[0] << 16 | (uint64_t)a.shade[1] << 8 | a.shade[2];
    c.growing = now - a.born < ART_SPAWN_US ? now : 0;
    bool ok;
    /* moving fails when the plane was hidden meanwhile: then the picture is shown again */
    const bool same = have_last && !memcmp(&c, &last, sizeof c);
    if (same && plane_move(px0, py0))
        ok = true;
    else {
        memset(px, 0, (size_t)side * (size_t)side * 4);
        const surface s = { px, side, side, dirty };
        a.x = (float)c.x;
        a.y = (float)c.y;
        a.size = (float)c.size;
        a.lean = (float)c.lean / 57.3f;
        a.ground = (float)c.ground / 20;
        draw_monster_bobbed(s, &a, slot, now, g->view, g->coarse, 0);
        ok = plane_show(px, side, px0, py0);
        have_last = ok;
        last = c;
    }
    if (ok) {
        pthread_mutex_lock(&mu);
        on_plane.g = *g;
        on_plane.m = drawn;
        on_plane.side = side;
        /* what the follower moves from: without the shift just applied, which it works out again */
        on_plane.x = x;
        on_plane.y = y;
        on_plane.active = want_late && px0 == x + (int)lroundf(dx) && py0 == y + (int)lroundf(dy);
        pthread_mutex_unlock(&mu);
    }
    return ok;
}

void anchor_hide(void) {
    pthread_mutex_lock(&mu);
    on_plane.active = false;
    pthread_mutex_unlock(&mu);
    plane_hide();
    game_late_hook(NULL, NULL);
}

void anchor_report(void) {
    const plane_counts_t p = plane_counts();
    pthread_mutex_lock(&mu);
    const unsigned long n = late.applied;
    const int mean = n ? (int)(late.px / (float)n) : 0;
    late.applied = 0;
    late.px = 0;
    pthread_mutex_unlock(&mu);
    vlog("anchor: late correction %d (%lu since the last line, mean %d px); plane %d, open %d "
         "(in all: %lu pictures, %lu moves, %lu dropped, %lu %s)",
         want_late, n, mean, want_plane, plane_is_open(), p.pushed, p.moves, p.dropped, p.errors,
         p.errors ? "errors" : "faults"); /* "error" marks the line red in tinkerglass */
    if (p.waits)
        vlog("anchor: on the screen %.1f ms after it was handed over (mean of %u, longest %.1f); used %d",
             (double)p.wait_us / p.waits / 1000, p.waits, (double)p.longest_us / 1000, want_measured);
}

void anchor_stop(void) {
    camera_on_picture(NULL);
    anchor_hide();
    plane_close();
    plane_taken = false;
}
