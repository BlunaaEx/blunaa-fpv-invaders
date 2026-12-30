// SPDX-License-Identifier: AGPL-3.0-or-later
/* See lab.h. */
#include "lab.h"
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

static bool want_late, want_plane, want_tag, plane_gave_up;
static char marker[300];

/* what the picture now being drawn was made from */
static struct { const game *g; uint64_t at, ahead; float k; int w, h, slot; } now_drawn;

/* what is on the plane, for the camera thread to move; under mu */
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static struct {
    bool active;
    game g;                              /* a copy: the main thread goes on with the real one */
    int slot, w, h, side, x, y;          /* x, y: the plane's top left without any late shift */
    float k;
    uint64_t at, ahead;
} on_plane;

static struct { unsigned long applied; float px; } late;

static void probe(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { vlog("probe: %s cannot be read", path); return; }
    char line[200];
    for (int n = 0; n < 60 && fgets(line, sizeof line, f); n++) {
        line[strcspn(line, "\n")] = 0;
        vlog("probe: %s", line);
    }
    fclose(f);
}

/* The monster that moves: alive and shown. -1: none. */
static int living(const game *g, uint64_t now) {
    for (int i = 0; i < G_ALIENS; i++)
        if (g->a[i].used && !g->a[i].died && !(g->a[i].away && now - g->a[i].away >= G_AWAY_US)) return i;
    return -1;
}

/* How far the monster has to move for the pictures taken since `at`. */
static bool shift_for(const game *g, int slot, uint64_t at, uint64_t ahead, float k, int w, int h,
                      float *dx, float *dy) {
    motion m;
    uint64_t newest;
    if (slot < 0 || !camera_since(at, &m, &newest)) return false;
    m.tx *= k, m.ty *= k;
    const float passed = (float)(newest - at);
    const float remain = ahead && passed < (float)ahead ? 1 - passed / (float)ahead : 0;
    game_late(g, &g->a[slot], m, remain, w, h, dx, dy);
    return true;
}

static void count(float dx, float dy) {
    const float d = hypotf(dx, dy);
    if (d >= 1) late.applied++, late.px += d;
}

/* the card's late correction (render.h) */
static bool on_card(void *ctx, float *dx, float *dy) {
    (void)ctx;
    if (!shift_for(now_drawn.g, now_drawn.slot, now_drawn.at, now_drawn.ahead, now_drawn.k, now_drawn.w,
                   now_drawn.h, dx, dy)) return false;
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
    if (on_plane.active && shift_for(&on_plane.g, on_plane.slot, on_plane.at, on_plane.ahead, on_plane.k,
                                     on_plane.w, on_plane.h, &dx, &dy) &&
        plane_move(clamp(on_plane.x + (int)lroundf(dx), SCREEN_W - on_plane.side),
                   clamp(on_plane.y + (int)lroundf(dy), SCREEN_H - on_plane.side)))
        count(dx, dy);
    pthread_mutex_unlock(&mu);
}

void lab_start(const char *run_dir) {
    snprintf(marker, sizeof marker, "%s/arhome.stopped", run_dir);
    plane_restore(marker);
    probe("/proc/display/plane");
    probe("/proc/display/feature");
}

void lab_apply(const settings *set, game *g) {
    want_late = set->late, want_tag = set->tag;
    if (!set->plane) plane_gave_up = false;          /* switching off and on again tries again */
    want_plane = set->plane;
    if (!want_plane && plane_is_open()) {
        pthread_mutex_lock(&mu);
        on_plane.active = false;
        pthread_mutex_unlock(&mu);
        plane_close();
    } else if (want_plane && !plane_is_open() && !plane_gave_up) {
        char why[100];
        if (plane_open(marker, why, sizeof why)) vlog("plane: GFX1 taken, dji_arhome stopped");
        else vlog("plane: %s; the monster stays on the card", why), plane_gave_up = true;
    }
    camera_on_picture(want_late && want_plane ? follow : NULL);
    if (!want_late) game_late_hook(NULL, NULL);
    (void)g;
}

/* the side of the square picture that holds a monster of this size with its bar; 0: too large */
static int side_for(float size) {
    const int need = (int)(size * 1.45f) + 16;
    const int side = (need + 127) / 128 * 128;
    return side <= PLANE_MAX_SIDE ? side : 0;
}

void lab_before_draw(game *g, uint64_t at, uint64_t ahead_us, float k, int w, int h) {
    const int slot = living(g, now_us());
    now_drawn.g = g, now_drawn.at = at, now_drawn.ahead = ahead_us, now_drawn.k = k;
    now_drawn.w = w, now_drawn.h = h, now_drawn.slot = slot;
    g->on_plane = want_plane && plane_is_open() && slot >= 0 &&
                  side_for(game_seen(g, &g->a[slot], w, h).size) > 0;
    g->tag = want_tag ? TAG_SHOWN | (want_late ? TAG_LATE : 0) | (g->on_plane || (want_plane && plane_is_open()) ? TAG_PLANE : 0) : 0;
    game_late_hook(want_late && !g->on_plane && slot >= 0 ? on_card : NULL, NULL);
}

/* everything the picture on the plane depends on */
typedef struct { int kind, view, frame, flash, hit, side, x, y, size, hp, max_hp, coarse; uint64_t growing; } content;

bool lab_after_draw(const game *g, uint64_t now) {
    static uint32_t px[PLANE_MAX_SIDE * PLANE_MAX_SIDE];
    static uint8_t dirty[GFX_TILES];
    static content last;
    static bool have_last;
    pthread_mutex_lock(&mu);
    on_plane.active = false;                          /* the camera thread waits for the new one */
    pthread_mutex_unlock(&mu);
    const int slot = now_drawn.slot, w = now_drawn.w, h = now_drawn.h;
    if (!g->on_plane || slot < 0 || !g->a[slot].used || g->a[slot].died) {
        plane_hide(), have_last = false;
        return false;
    }
    g_alien a = game_seen(g, &g->a[slot], w, h);
    const int side = side_for(a.size);
    if (!side) { plane_hide(), have_last = false; return false; }
    float dx = 0, dy = 0;
    if (want_late && shift_for(g, slot, now_drawn.at, now_drawn.ahead, now_drawn.k, w, h, &dx, &dy)) {
        pthread_mutex_lock(&mu);
        count(dx, dy);
        pthread_mutex_unlock(&mu);
    }
    /* where the monster's centre is on the screen, and the plane around it */
    const int sx = (int)lroundf(a.x) + (SCREEN_W - w) / 2, sy = (int)lroundf(a.y + draw_bob(&a, slot, now)) + (SCREEN_H - h) / 2;
    const int x = sx - side / 2, y = sy - side / 2;
    const int px0 = clamp(x + (int)lroundf(dx), SCREEN_W - side), py0 = clamp(y + (int)lroundf(dy), SCREEN_H - side);
    content c;
    memset(&c, 0, sizeof c);                          /* compared with memcmp */
    c.kind = a.kind, c.view = g->view, c.side = side, c.hp = a.hp, c.max_hp = a.max_hp, c.coarse = g->coarse;
    c.frame = draw_frame(&a, slot, now);
    c.hit = a.hit_at && now - a.hit_at < HIT_SHOW_US ? 1 + (int)((now - a.hit_at) / 30000u) : 0;
    c.flash = a.hit_at && now - a.hit_at < 120000u;
    c.x = sx + (int)lroundf(dx) - px0, c.y = sy + (int)lroundf(dy) - py0;      /* the middle, unless at an edge */
    c.size = (int)(a.size / 4) * 4;
    c.growing = now - a.born < ART_SPAWN_US ? now : 0;
    bool ok;
    if (have_last && !memcmp(&c, &last, sizeof c)) ok = plane_move(px0, py0);
    else {
        memset(px, 0, (size_t)side * (size_t)side * 4);
        const surface s = { px, side, side, dirty };
        a.x = (float)c.x, a.y = (float)c.y, a.size = (float)c.size;
        draw_alien_bobbed(s, &a, slot, now, g->view, g->coarse, 0);
        ok = plane_show(px, side, px0, py0);
        if (ok) last = c, have_last = true;
    }
    if (ok) {
        pthread_mutex_lock(&mu);
        on_plane.g = *g;
        on_plane.slot = slot, on_plane.w = w, on_plane.h = h, on_plane.side = side;
        /* what the follower moves from: without the shift just applied, which it works out again */
        on_plane.x = x, on_plane.y = y;
        on_plane.k = now_drawn.k, on_plane.at = now_drawn.at, on_plane.ahead = now_drawn.ahead;
        on_plane.active = want_late && px0 == x + (int)lroundf(dx) && py0 == y + (int)lroundf(dy);
        pthread_mutex_unlock(&mu);
    }
    return ok;
}

void lab_hide(void) {
    pthread_mutex_lock(&mu);
    on_plane.active = false;
    pthread_mutex_unlock(&mu);
    plane_hide();
    game_late_hook(NULL, NULL);
}

void lab_report(void) {
    const plane_counts_t p = plane_counts();
    pthread_mutex_lock(&mu);
    const unsigned long n = late.applied;
    const int mean = n ? (int)(late.px / (float)n) : 0;
    late.applied = 0, late.px = 0;
    pthread_mutex_unlock(&mu);
    vlog("lab: late %d (%lu corrections since the last line, mean %d px); plane %d, open %d "
         "(in all: %lu pictures, %lu moves, %lu dropped, %lu errors)", want_late, n, mean, want_plane,
         plane_is_open(), p.pushed, p.moves, p.dropped, p.errors);
}

void lab_stop(void) {
    camera_on_picture(NULL);
    lab_hide();
    plane_close();
}
