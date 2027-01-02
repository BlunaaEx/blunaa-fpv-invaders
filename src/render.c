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
#include "art.h"
#include "draw.h"
#include "clock.h"

/* The parts of the kept layer, in the order they are painted. */
enum { PART_GUN, PART_CROSS, PART_HUD, PARTS = PART_HUD + HUD_FIELDS };
/* What one part shows. While it is unchanged, the part is not redrawn. */
typedef struct {
    unsigned v[6];
} part_key;

/* per tile: moving: painted in the front layer; moved: moving of the last picture; area: painted by
 * a part of the back layer; changed: may differ in the finished picture */
static uint8_t moving[GFX_TILES], moved[GFX_TILES], area[PARTS][GFX_TILES], changed[GFX_TILES];
static uint32_t *canvas, *front, *back; /* front: what moves; back: the kept layer */
static int canvas_w, canvas_h;
static part_key kept[PARTS];
static unsigned redrawn;  /* parts painted by the last game_draw, one bit each */
static uint64_t times[3]; /* monsters and things, gun, readouts; us */

void game_draw_times(uint64_t us[3]) {
    memcpy(us, times, sizeof times);
    memset(times, 0, sizeof times);
}

static bool (*late_fn)(void *, float *, float *);
static void *late_ctx;

void game_canvas_reset(void) { canvas = NULL; }
void game_late_hook(bool (*fn)(void *ctx, float *dx, float *dy), void *ctx) {
    late_fn = fn;
    late_ctx = ctx;
}
const uint8_t *game_changed(void) { return changed; }
unsigned game_redrawn(void) { return redrawn; }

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
        for (int k = 0; k < 8; k++) {
            t |= top[i + k];
            b |= bottom[i + k];
        }
        if (!(t >> 24))
            memcpy(out + i, bottom + i, 32);
        else if (!(b >> 24))
            memcpy(out + i, top + i, 32);
        else
            for (int k = 0; k < 8; k++) {
                out[i + k] = bottom[i + k];
                gfx_blend(out + i + k, top[i + k], 255);
            }
    }
    for (; i < n; i++) {
        out[i] = bottom[i];
        gfx_blend(out + i, top[i], 255);
    }
}

/* Moves what is painted in a layer by dx, dy px; the tiles it now covers are marked as painted too.
 * What is moved over the edge is lost, what comes in is transparent. */
static void shift_layer(surface f, int dx, int dy) {
    const int cols = (f.w + GFX_TILE - 1) / GFX_TILE, rows = (f.h + GFX_TILE - 1) / GFX_TILE;
    int x0 = f.w, y0 = f.h, x1 = 0, y1 = 0; /* the box of the painted tiles */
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
    for (int k = 0; k < ty1 - ty0; k++) { /* rows in the order that does not overwrite */
        const int y = dy > 0 ? ty1 - 1 - k : ty0 + k;
        if (tx1 > tx0)
            memmove(f.px + (size_t)y * (size_t)f.w + tx0, f.px + (size_t)(y - dy) * (size_t)f.w + (tx0 - dx),
                    (size_t)(tx1 - tx0) * 4);
    }
    /* what was left behind */
    for (int y = y0; y < y1; y++) {
        uint32_t *row = f.px + (size_t)y * (size_t)f.w;
        if (y < ty0 || y >= ty1 || tx1 <= tx0) {
            memset(row + x0, 0, (size_t)(x1 - x0) * 4);
            continue;
        }
        if (tx0 > x0) memset(row + x0, 0, (size_t)((tx0 < x1 ? tx0 : x1) - x0) * 4);
        if (tx1 < x1) {
            const int from = tx1 > x0 ? tx1 : x0;
            memset(row + from, 0, (size_t)(x1 - from) * 4);
        }
    }
    for (int j = ty0 / GFX_TILE; j * GFX_TILE < ty1; j++)
        for (int i = tx0 / GFX_TILE; i * GFX_TILE < tx1; i++) f.dirty[j * cols + i] = 1;
}

/* The sight has left the middle: then it is drawn with what moves. */
static bool sight_away(const game *g, int w, int h) {
    float x, y;
    game_sight(g, w, h, &x, &y);
    return !g->over_at && (fabsf(x - (float)w / 2) >= 1 || fabsf(y - (float)h / 2) >= 1);
}

/* The front layer: pick-ups, fireballs, monsters and the target lock, moved by the late correction;
 * then the arrows, which stay at the edge. */
static void draw_moving(surface f, const game *g, uint64_t now) {
    if (g->show_level) draw_level(f, g);
    draw_things(f, g, now);
    for (int i = 0; i < G_MONSTERS; i++) {
        const g_monster *a = &g->a[i];
        if (!game_present(a, now)) continue;
        draw_shadow_below(f, g, a, now);
        if (g->on_plane && !a->died) continue;
        const g_monster seen = game_seen(g, a, f.w, f.h);
        draw_monster(f, &seen, i, now, g->view, g->coarse);
    }
    if (g->target >= 0) {
        const g_monster seen = game_seen(g, &g->a[g->target], f.w, f.h);
        draw_lock(f, &seen, g->aim_since, now);
    }
    for (int i = 0; i < G_MONSTERS; i++) {
        const g_monster *a = &g->a[i];
        const float threat = game_present(a, now) ? game_threat(g, a, now) : -1;
        if (threat < 0) continue;
        const g_monster seen = game_seen(g, a, f.w, f.h);
        draw_threat(f, &seen, threat);
    }
    float dx = 0, dy = 0;
    if (late_fn && late_fn(late_ctx, &dx, &dy))
        shift_layer(f, (int)lroundf(dx), (int)lroundf(dy));
    else
        dx = dy = 0;
    if (sight_away(g, f.w, f.h)) { /* with the monster up and down, but not aside */
        const float s = sinf(g->skyline.lean), c = cosf(g->skyline.lean), down = dx * s + dy * c;
        float x, y;
        game_sight(g, f.w, f.h, &x, &y);
        draw_crosshair(f, g, x + down * s, y + down * c);
    }
    for (int i = 0; i < G_MONSTERS; i++) {
        const g_monster *a = &g->a[i];
        if (!game_present(a, now) || a->died) continue;
        const g_monster seen = game_seen(g, a, f.w, f.h);
        draw_arrow(f, &seen);
    }
}

/* what the readouts are told, worked out once per picture */
typedef struct {
    int bar;
    bool banner;
    int note;
} readout;

/* The values each part would show now. */
static readout keys_of(const game *g, uint64_t now, bool busy, int w, int h, part_key key[PARTS]) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    readout r = { -1, false, NOTE_NONE }; /* bar -1: not reloading */
    if (g->reload_at && arm->reload_us) {
        uint64_t done = now - g->reload_at;
        if (done > arm->reload_us) done = arm->reload_us;
        r.bar = (int)(312 * done / arm->reload_us);
    }
    r.banner = g->unlocked_at && now - g->unlocked_at < G_BANNER_US;
    if (g->marked_at && now - g->marked_at < G_NOTE_US)
        r.note = NOTE_SOUND;
    else if (g->round_at && now - g->round_at < G_ROUND_US)
        r.note = NOTE_ROUND; /* which one changes only while none is shown */
    else if (g->rose_at && now - g->rose_at < G_NOTE_US && g->row)
        r.note = NOTE_ROW;
    else if (g->took_at && now - g->took_at < G_NOTE_US)
        r.note = g->took_health ? NOTE_HEALTH : NOTE_AMMO;
    else if (g->dodged_at && now - g->dodged_at < G_NOTE_US)
        r.note = NOTE_DODGED;
    const bool over = g->over_at != 0, gun = !busy && !over;

    memset(key, 0, PARTS * sizeof *key); /* compared with memcmp */
    if (gun) key[PART_GUN] = (part_key){ { 1, (unsigned)g->weapon, g->small_gun } };
    key[PART_CROSS] = (part_key){ { g->target >= 0, sight_away(g, w, h) } };
    part_key *hud = key + PART_HUD;
    hud[HUD_TRACK] = (part_key){ { g->tracking } };
    const unsigned counts = (unsigned)game_times(g);
    hud[HUD_SCORE] = (part_key){ { g->score, counts } };
    hud[HUD_HEALTH] = (part_key){ { (unsigned)g->health } };
    hud[HUD_WEAPON] =
        (part_key){ { (unsigned)g->weapon, (unsigned)g->ammo, arm->mag ? (unsigned)g->pool[arm->pool] : 0,
                      (unsigned)r.bar, g->reload_at != 0 } };
    hud[HUD_CENTRE] =
        (part_key){ { over ? 1u + g->beaten : 0, over ? g->score : 0, over ? g->best[g->easiest] : 0,
                      !over && r.banner ? 1 + (unsigned)g->weapon : 0,
                      (unsigned)r.note | (r.note == NOTE_ROW ? counts << 8 : 0), over ? 0 : g->check } };
    return r;
}

static bool share(const uint8_t *a, const uint8_t *b) {
    for (int i = 0; i < GFX_TILES; i++)
        if (a[i] & b[i]) return true;
    return false;
}

static void add(uint8_t *to, const uint8_t *from) {
    for (int i = 0; i < GFX_TILES; i++) to[i] |= from[i];
}

/*
 * Redraws the parts of the back layer that changed. A part is always painted whole, so every part
 * that shares a tile with a cleared one is painted again too, in the fixed order; the result is the
 * same, pixel for pixel, as painting all of them.
 */
static void draw_kept(const game *g, uint64_t now, bool busy, bool fresh, int w, int h) {
    part_key key[PARTS];
    const readout r = keys_of(g, now, busy, w, h, key);
    bool redo[PARTS] = { false }, any = false;
    redrawn = 0;
    for (int p = 0; p < PARTS; p++)
        if (fresh || memcmp(&key[p], &kept[p], sizeof key[p]) != 0) {
            redo[p] = any = true;
            kept[p] = key[p];
        }
    if (!any) return;

    static uint8_t gone[GFX_TILES], painted[GFX_TILES];
    memset(gone, 0, sizeof gone);
    for (bool again = true; again;) {
        for (bool more = true; more;) { /* the neighbours of what is cleared */
            more = false;
            for (int p = 0; p < PARTS; p++)
                if (redo[p]) add(gone, area[p]);
            for (int p = 0; p < PARTS; p++)
                if (!redo[p] && share(area[p], gone)) redo[p] = more = true;
        }
        clear_tiles(back, gone, w, h);
        memset(painted, 0, sizeof painted);
        for (int p = 0; p < PARTS; p++) {
            if (!redo[p]) continue;
            memset(area[p], 0, sizeof area[p]);
            const surface b = { back, w, h, area[p] };
            if (p == PART_GUN) {
                if (!busy && !g->over_at) draw_gun(b, g, now);
            } else if (p == PART_CROSS) {
                if (!sight_away(g, w, h)) draw_crosshair(b, g, (float)w / 2, (float)h / 2);
            } else {
                const uint64_t t = clock_us();
                draw_hud_field(b, g, p - PART_HUD, r.bar, r.banner, r.note);
                times[2] += clock_us() - t;
            }
            add(painted, area[p]);
        }
        again = false; /* one grew into a part left alone: with that one too */
        for (int p = 0; p < PARTS; p++)
            if (!redo[p] && share(area[p], painted)) redo[p] = again = true;
        add(gone, painted);
    }
    add(changed, gone);
    for (int p = 0; p < PARTS; p++)
        if (redo[p]) redrawn |= 1u << p;
}

void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h) {
    const size_t len = (size_t)w * (size_t)h * 4;
    const bool fresh = px != canvas || w != canvas_w || h != canvas_h;
    if (fresh) {
        free(front);
        free(back);
        front = calloc(1, len);
        back = calloc(1, len);
        if (!front || !back) {
            canvas = NULL;
            memset(px, 0, len);
            memset(changed, 1, sizeof changed);
            return;
        }
        memset(px, 0, len);
        memset(moving, 0, sizeof moving);
        memset(area, 0, sizeof area);
        canvas = px;
        canvas_w = w;
        canvas_h = h;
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
    draw_mark(f, g, now);
    const uint64_t t2 = clock_us();
    times[0] += t1 - t0;
    times[1] += t2 - t1;

    /* what stays: only the parts in which something changed */
    memcpy(changed, moving, sizeof changed);
    for (int i = 0; i < GFX_TILES; i++) changed[i] |= moved[i];
    draw_kept(g, now, busy, fresh, w, h);
    if (fresh) memset(changed, 1, sizeof changed);

    /* put the two layers together where needed */
    const int cols = (w + GFX_TILE - 1) / GFX_TILE;
    for (int y = 0; y < h; y++)
        for (int i = 0; i < cols; i++)
            if (changed[y / GFX_TILE * cols + i]) {
                const size_t x = (size_t)i * GFX_TILE, at = (size_t)y * (size_t)w + x;
                stack(px + at, back + at, front + at, x + GFX_TILE > (size_t)w ? w - (int)x : GFX_TILE);
            }
}

void game_draw_testcard(uint32_t *px, int w, int h) {
    art_prepare();                                                          /* while the test card is up */
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) px[i] = 0xFFC2255Cu; /* magenta frame */
    for (int y = 20; y < h - 20; y++)
        for (int x = 20; x < w - 20; x++) px[(size_t)y * (size_t)w + (size_t)x] = 0xFF101418u;
    for (int y = h / 4; y < h / 4 + h / 2; y++)
        for (int x = w / 4; x < w / 4 + w / 2; x++)
            px[(size_t)y * (size_t)w + (size_t)x] = 0xFFFFD43Bu; /* yellow block */
}

void game_draw_waiting(uint32_t *px, int w, int h) {
    static const char *const LINES[] = { "FPV INVADERS", "WAITING FOR VIDEO", "SWITCH THE DRONE ON" };
    static const float SIZE[] = { 22, 30, 22 }, AT[] = { 0.24f, 0.45f, 0.68f };
    const surface s = { px, w, h, NULL };
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) px[i] = 0xD8101418u;
    for (int i = 0; i < 3; i++)
        gfx_text(s, ((float)w - gfx_text_width(LINES[i], SIZE[i])) / 2, AT[i] * (float)h, SIZE[i], LINES[i],
                 i == 1 ? 0xFFFFD43Bu : 0xFFE9ECEFu);
}
