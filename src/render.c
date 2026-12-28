// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Puts the picture together from two layers. What moves (monsters, lock, a firing or reloading
 * gun) is drawn anew each time; the readouts, the crosshair and the resting gun are kept and only
 * redrawn when something in them changes. Only the tiles of either that may differ are put
 * together and sent.
 */
#include "render.h"
#include <stdlib.h>
#include <string.h>
#include "art.h"
#include "draw.h"

/* Everything the kept layer depends on. When it is unchanged, the layer is not redrawn. */
typedef struct {
    int weapon, ammo, bar, banner, locked, tracking, gun, small;
    unsigned live, score, next;
} hud_key;

/* per tile: moving/still: painted in the front/back layer; moved: moving of the last picture;
 * changed: may differ in the finished picture */
static uint8_t moving[GFX_TILES], moved[GFX_TILES], still[GFX_TILES], changed[GFX_TILES];
static uint32_t *canvas, *front, *back;          /* front: what moves; back: the kept layer */
static int canvas_w, canvas_h;
static hud_key kept;

void game_canvas_reset(void) { canvas = NULL; }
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

/* The front layer: monsters with arrows, the target lock and the gun while it fires or reloads.
 * Returns how many living monsters are shown. */
static unsigned draw_moving(surface f, const game *g, uint64_t now) {
    unsigned live = 0;
    for (int i = 0; i < G_ALIENS; i++) {
        if (!g->a[i].used) continue;
        if (g->a[i].away && now - g->a[i].away >= G_AWAY_US) continue;   /* remembered, not shown */
        const g_alien a = game_seen(g, &g->a[i], f.w, f.h);
        draw_alien(f, &a, i, now, g->view, g->coarse);
        if (!a.died) live++, draw_arrow(f, &a);
    }
    if (g->target >= 0) {
        const g_alien a = game_seen(g, &g->a[g->target], f.w, f.h);
        draw_lock(f, &a, g->aim_since, now);
    }
    return live;
}

/* The values the kept layer would show now. */
static hud_key key_of(const game *g, uint64_t now, unsigned live, bool busy) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    hud_key key;
    memset(&key, 0, sizeof key);                    /* compared with memcmp */
    key.weapon = g->weapon, key.ammo = g->ammo, key.locked = g->target >= 0, key.tracking = g->tracking;
    key.gun = !busy, key.small = g->small_gun, key.live = live, key.score = g->score;
    key.next = g->weapon + 1 < G_WEAPONS && G_ARMS[g->weapon + 1].from_kills > g->kills
                   ? G_ARMS[g->weapon + 1].from_kills - g->kills : 0;
    key.bar = -1;                                   /* -1: not reloading */
    if (g->reload_at) {
        uint64_t done = now - g->reload_at;
        if (done > arm->reload_us) done = arm->reload_us;
        key.bar = (int)(272 * done / arm->reload_us);
    }
    key.banner = g->unlocked_at && now - g->unlocked_at < G_BANNER_US;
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
    const unsigned live = draw_moving(f, g, now);
    const bool busy = (g->shots && now - g->shot_at < FIRING_US) || g->reload_at;   /* the gun moves */
    if (busy) draw_gun(f, g, now);

    /* what stays: only when something in it changed */
    const hud_key key = key_of(g, now, live, busy);
    memcpy(changed, moving, sizeof changed);
    for (int i = 0; i < GFX_TILES; i++) changed[i] |= moved[i];
    if (fresh || memcmp(&key, &kept, sizeof key)) {
        memcpy(&kept, &key, sizeof key);
        for (int i = 0; i < GFX_TILES; i++) changed[i] |= still[i];
        clear_tiles(back, still, w, h);
        memset(still, 0, sizeof still);
        const surface b = { back, w, h, still };
        if (!busy) draw_gun(b, g, now);
        draw_crosshair(b, g);
        draw_hud(b, g, now, live, key.bar, key.banner);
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
