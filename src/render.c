// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Puts the picture together from two layers. What moves (monsters, lock, a firing or reloading
 * gun) is drawn anew each time; the readouts, the crosshair and the resting gun are kept and only
 * redrawn when something in them changes. Only the tiles of either that may differ are put
 * together and sent.
 */
#include "render.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "art.h"
#include "draw.h"

/* Everything the kept layer depends on. When it is unchanged, the layer is not redrawn. */
typedef struct {
    int weapon, ammo, bar, banner, locked, tracking, gun, small, health, pool, over, took;
    unsigned score, tag;
} hud_key;

/* per tile: moving/still: painted in the front/back layer; moved: moving of the last picture;
 * changed: may differ in the finished picture */
static uint8_t moving[GFX_TILES], moved[GFX_TILES], still[GFX_TILES], changed[GFX_TILES];
static uint32_t *canvas, *front, *back;          /* front: what moves; back: the kept layer */
static int canvas_w, canvas_h;
static hud_key kept;
static uint64_t times[3];                        /* monsters and things, gun, readouts; us */

static uint64_t clock_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

void game_draw_times(uint64_t us[3]) {
    memcpy(us, times, sizeof times);
    memset(times, 0, sizeof times);
}

static bool (*late_fn)(void *, float *, float *);
static void *late_ctx;

void game_canvas_reset(void) { canvas = NULL; }
void game_late_hook(bool (*fn)(void *ctx, float *dx, float *dy), void *ctx) { late_fn = fn, late_ctx = ctx; }
const uint8_t *game_changed(void) { return changed; }

/* makes the listed tiles of a layer transparent again */
static void clear_tiles(uint32_t *px, const uint8_t *tiles, int w, int h) {
    const int cols = (w + GFX_TILE - 1) / GFX_TILE;
    for (int y = 0; y < h; y++)
        for (int i = 0; i < cols; i++)
            if (tiles[y / GFX_TILE * cols + i]) {
                const int x = i * GFX_TILE, n = x + GFX_TILE > w ? w - x : GFX_TILE;
                memset(px + (size_t)y * (size_t)w + x, 0, (size_t)n * 4);
            }
}

/* out = top over bottom, n pixels; runs of 8 where one layer is empty are just copied */
static void stack(uint32_t *out, const uint32_t *top, const uint32_t *bottom, int n) {
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        uint32_t t = 0, b = 0;
        for (int k = 0; k < 8; k++) t |= top[i + k], b |= bottom[i + k];
        if (!(t >> 24)) memcpy(out + i, bottom + i, 32);
        else if (!(b >> 24)) memcpy(out + i, top + i, 32);
        else
            for (int k = 0; k < 8; k++) {
                out[i + k] = bottom[i + k];
                gfx_blend(out + i + k, top[i + k], 255);
            }
    }
    for (; i < n; i++) out[i] = bottom[i], gfx_blend(out + i, top[i], 255);
}

/* Moves what is painted in a layer by dx, dy px; the tiles it now covers are marked as painted too.
 * What is moved over the edge is lost, what comes in is transparent. */
static void shift_layer(surface f, int dx, int dy) {
    const int cols = (f.w + GFX_TILE - 1) / GFX_TILE, rows = (f.h + GFX_TILE - 1) / GFX_TILE;
    int x0 = f.w, y0 = f.h, x1 = 0, y1 = 0;                  /* the box of the painted tiles */
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < cols; i++)
            if (f.dirty[j * cols + i]) {
                if (i * GFX_TILE < x0) x0 = i * GFX_TILE;
                if (j * GFX_TILE < y0) y0 = j * GFX_TILE;
                if ((i + 1) * GFX_TILE > x1) x1 = (i + 1) * GFX_TILE;
                if ((j + 1) * GFX_TILE > y1) y1 = (j + 1) * GFX_TILE;
            }
    if (x1 > f.w) x1 = f.w;
    if (y1 > f.h) y1 = f.h;
    if (x1 <= x0 || y1 <= y0 || (!dx && !dy)) return;
    /* where it goes, inside the layer */
    const int tx0 = x0 + dx < 0 ? 0 : x0 + dx, tx1 = x1 + dx > f.w ? f.w : x1 + dx;
    const int ty0 = y0 + dy < 0 ? 0 : y0 + dy, ty1 = y1 + dy > f.h ? f.h : y1 + dy;
    for (int k = 0; k < ty1 - ty0; k++) {                    /* rows in the order that does not overwrite */
        const int y = dy > 0 ? ty1 - 1 - k : ty0 + k;
        if (tx1 > tx0)
            memmove(f.px + (size_t)y * (size_t)f.w + tx0, f.px + (size_t)(y - dy) * (size_t)f.w + (tx0 - dx),
                    (size_t)(tx1 - tx0) * 4);
    }
    /* what was left behind */
    for (int y = y0; y < y1; y++) {
        uint32_t *row = f.px + (size_t)y * (size_t)f.w;
        if (y < ty0 || y >= ty1 || tx1 <= tx0) { memset(row + x0, 0, (size_t)(x1 - x0) * 4); continue; }
        if (tx0 > x0) memset(row + x0, 0, (size_t)((tx0 < x1 ? tx0 : x1) - x0) * 4);
        if (tx1 < x1) { const int from = tx1 > x0 ? tx1 : x0; memset(row + from, 0, (size_t)(x1 - from) * 4); }
    }
    for (int j = ty0 / GFX_TILE; j * GFX_TILE < ty1; j++)
        for (int i = tx0 / GFX_TILE; i * GFX_TILE < tx1; i++) f.dirty[j * cols + i] = 1;
}

/* The front layer: pick-ups, fireballs, monsters with arrows and the target lock.
 */
static void draw_moving(surface f, const game *g, uint64_t now) {
    draw_things(f, g, now);
    for (int i = 0; i < G_ALIENS; i++) {
        if (!g->a[i].used) continue;
        if (g->a[i].away && now - g->a[i].away >= G_AWAY_US) continue;   /* remembered, not shown */
        const g_alien a = game_seen(g, &g->a[i], f.w, f.h);
        if (a.died || !g->on_plane) draw_alien(f, &a, i, now, g->view, g->coarse);
        if (!a.died) {
            if (!late_fn) draw_arrow(f, &a);
        }
    }
    if (g->target >= 0) {
        const g_alien a = game_seen(g, &g->a[g->target], f.w, f.h);
        draw_lock(f, &a, g->aim_since, now);
    }
    if (late_fn) {                                /* what is drawn so far moves; the arrows stay at the edge */
        float dx, dy;
        if (late_fn(late_ctx, &dx, &dy)) shift_layer(f, (int)lroundf(dx), (int)lroundf(dy));
        for (int i = 0; i < G_ALIENS; i++) {
            if (!g->a[i].used || g->a[i].died || (g->a[i].away && now - g->a[i].away >= G_AWAY_US)) continue;
            const g_alien a = game_seen(g, &g->a[i], f.w, f.h);
            draw_arrow(f, &a);
        }
    }
}

/* The values the kept layer would show now. */
static hud_key key_of(const game *g, uint64_t now, bool busy) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    hud_key key;
    memset(&key, 0, sizeof key);                    /* compared with memcmp */
    key.tag = g->tag;
    key.weapon = g->weapon, key.ammo = g->ammo, key.locked = g->target >= 0, key.tracking = g->tracking;
    key.gun = !busy, key.small = g->small_gun, key.score = g->score, key.health = g->health;
    key.pool = arm->mag ? g->pool[arm->pool] : 0;
    key.over = g->over_at != 0;
    key.bar = -1;                                   /* -1: not reloading */
    if (g->reload_at && arm->reload_us) {
        uint64_t done = now - g->reload_at;
        if (done > arm->reload_us) done = arm->reload_us;
        key.bar = (int)(312 * done / arm->reload_us);
    }
    key.banner = g->unlocked_at && now - g->unlocked_at < G_BANNER_US;
    key.took = g->took_at && now - g->took_at < 900000u ? 1 + g->took_health : 0;
    return key;
}

void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h) {
    const size_t len = (size_t)w * (size_t)h * 4;
    const bool fresh = px != canvas || w != canvas_w || h != canvas_h;
    if (fresh) {
        free(front), free(back);
        front = calloc(1, len), back = calloc(1, len);
        if (!front || !back) { canvas = NULL; memset(px, 0, len); memset(changed, 1, sizeof changed); return; }
        memset(px, 0, len);
        memset(moving, 0, sizeof moving), memset(still, 0, sizeof still);
        canvas = px, canvas_w = w, canvas_h = h;
    }
    art_prepare();

    /* what moves: wipe where it was, draw it where it is */
    memcpy(moved, moving, sizeof moved);
    clear_tiles(front, moving, w, h);
    memset(moving, 0, sizeof moving);
    const surface f = { front, w, h, moving };
    const uint64_t t0 = clock_us();
    draw_moving(f, g, now);
    const uint64_t t1 = clock_us();
    const bool busy = draw_gun_moves(g, now);
    if (busy && !g->over_at) draw_gun(f, g, now);
    draw_hurt(f, g, now);
    const uint64_t t2 = clock_us();
    times[0] += t1 - t0, times[1] += t2 - t1;

    /* what stays: only when something in it changed */
    const hud_key key = key_of(g, now, busy);
    memcpy(changed, moving, sizeof changed);
    for (int i = 0; i < GFX_TILES; i++) changed[i] |= moved[i];
    if (fresh || memcmp(&key, &kept, sizeof key)) {
        memcpy(&kept, &key, sizeof key);
        for (int i = 0; i < GFX_TILES; i++) changed[i] |= still[i];
        clear_tiles(back, still, w, h);
        memset(still, 0, sizeof still);
        const surface b = { back, w, h, still };
        if (!busy && !g->over_at) draw_gun(b, g, now);
        draw_crosshair(b, g);
        const uint64_t t3 = clock_us();
        draw_hud(b, g, key.bar, key.banner, key.took);
        times[2] += clock_us() - t3;
        for (int i = 0; i < GFX_TILES; i++) changed[i] |= still[i];
    }
    if (fresh) memset(changed, 1, sizeof changed);

    /* put the two layers together where needed */
    const int cols = (w + GFX_TILE - 1) / GFX_TILE;
    for (int y = 0; y < h; y++)
        for (int i = 0; i < cols; i++)
            if (changed[y / GFX_TILE * cols + i]) {
                const size_t x = (size_t)(i * GFX_TILE), at = (size_t)y * (size_t)w + x;
                stack(px + at, back + at, front + at, x + GFX_TILE > (size_t)w ? w - (int)x : GFX_TILE);
            }
}

void game_draw_testcard(uint32_t *px, int w, int h) {
    art_prepare();                                  /* while the test card is up */
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) px[i] = 0xFFC2255Cu;      /* magenta frame */
    for (int y = 20; y < h - 20; y++)
        for (int x = 20; x < w - 20; x++) px[(size_t)y * (size_t)w + (size_t)x] = 0xFF101418u;
    for (int y = h / 4; y < h / 4 + h / 2; y++)
        for (int x = w / 4; x < w / 4 + w / 2; x++) px[(size_t)y * (size_t)w + (size_t)x] = 0xFFFFD43Bu;   /* yellow block */
}
