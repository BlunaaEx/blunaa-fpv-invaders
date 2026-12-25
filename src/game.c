// SPDX-License-Identifier: AGPL-3.0-or-later
#include "game.h"
#include "art.h"
#include <math.h>
#include <string.h>

const g_weapon G_ARMS[G_WEAPONS] = {
    { "PULSE", 1, G_MAG, 0, G_SHOT_US, G_RELOAD_US, 0xFF38E1FFu },
    { "TWIN", 1, 16, 5, 170000u, G_RELOAD_US, 0xFF3DFFA2u },
    { "NOVA", 3, 6, 12, 420000u, 1800000u, 0xFFFF7BE5u },
};

void game_init(game *g, uint32_t seed) {
    memset(g, 0, sizeof *g);
    g->target = -1;
    g->ammo = G_MAG;
    g->rng = seed ? seed : 1;
}

/* xorshift: 0 <= result < 1 */
static float chance(game *g) {
    g->rng ^= g->rng << 13, g->rng ^= g->rng >> 17, g->rng ^= g->rng << 5;
    return (float)(g->rng >> 8) / 16777216.0f;
}

void game_move(game *g, motion m, float k, int card_w, int card_h) {
    const float cx = (float)card_w / 2, cy = (float)card_h / 2, zoom = hypotf(m.a, m.b);
    for (int i = 0; i < G_ALIENS; i++) {
        g_alien *a = &g->a[i];
        if (!a->used) continue;
        const float x = a->x - cx, y = a->y - cy;
        a->x = cx + m.a * x - m.b * y + m.tx * k;
        a->y = cy + m.b * x + m.a * y + m.ty * k;
        a->size *= zoom;
        if (a->size > (float)card_h) a->size = (float)card_h;
        if (a->size < 36) a->size = 36;
    }
}

static bool alive(const g_alien *a) { return a->used && !a->died; }

static void spawn(game *g, uint64_t now, int w, int h) {
    for (int i = 0; i < G_ALIENS; i++) {
        g_alien *a = &g->a[i];
        if (a->used) continue;
        const float size = (float)h * (0.14f + 0.10f * chance(g));
        float x, y;
        int tries = 0;
        do {                                       /* never right under the crosshair */
            x = (float)w * (0.12f + 0.76f * chance(g));
            y = (float)h * (0.18f + 0.50f * chance(g));
        } while (fabsf(x - (float)w / 2) < size && fabsf(y - (float)h / 2) < size && ++tries < 20);
        /* with better weapons heavier ones join: every 4th a brute, every 5th an overlord */
        const unsigned n = g->spawned;
        const int kind = g->weapon >= 2 && n % 5 == 4 ? 4 : g->weapon >= 1 && n % 4 == 3 ? 3 : (int)(n % 3);
        const int hp = kind == 4 ? G_LORD_HP : kind == 3 ? G_BRUTE_HP : G_HP;
        const float grown = size * (kind == 4 ? 1.7f : kind == 3 ? 1.35f : 1.0f);
        *a = (g_alien){ .x = x, .y = y, .size = grown, .born = now, .hp = hp, .max_hp = hp, .kind = kind, .used = true };
        g->spawned++;
        return;
    }
}

void game_step(game *g, uint64_t now, int card_w, int card_h) {
    const float w = (float)card_w, h = (float)card_h;
    int live = 0;
    for (int i = 0; i < G_ALIENS; i++) {
        g_alien *a = &g->a[i];
        if (!a->used) continue;
        if (a->died) {
            if (now - a->died >= G_BURST_US) a->used = false;
            continue;
        }
        if (a->x >= 0 && a->x < w && a->y >= 0 && a->y < h) a->away = 0;
        else if (!a->away) a->away = now;
        if ((a->away && now - a->away >= G_AWAY_US) || fabsf(a->x - w / 2) > 2 * w || fabsf(a->y - h / 2) > 2 * w) {
            a->used = false;
            continue;
        }
        live++;
    }
    if (!g->next_spawn) g->next_spawn = now + G_SPAWN_US / 2;
    if (live >= G_LIVE) g->next_spawn = now + G_SPAWN_US;
    else if (now >= g->next_spawn) spawn(g, now, card_w, card_h), g->next_spawn = now + G_SPAWN_US;

    const g_weapon *arm = &G_ARMS[g->weapon];
    if (g->reload_at && now - g->reload_at >= arm->reload_us) g->ammo = arm->mag, g->reload_at = 0;

    int under = -1;
    for (int i = 0; i < G_ALIENS; i++) {
        const g_alien *a = &g->a[i];
        if (!alive(a) || now - a->born < G_GROW_US) continue;
        if (fabsf(a->x - w / 2) > a->size / 2 || fabsf(a->y - h / 2) > a->size / 2) continue;
        if (under < 0 || a->size > g->a[under].size) under = i;    /* the nearest one */
    }
    if (under != g->target) g->target = under, g->aim_since = now;
    if (under < 0 || !g->ammo || now - g->aim_since < G_AIM_US || (g->shots && now - g->shot_at < arm->shot_us)) return;
    g_alien *a = &g->a[under];
    g->ammo--, g->shots++, g->hits++, g->shot_at = now, a->hit_at = now;
    a->hp -= arm->damage;
    if (a->hp <= 0) {
        a->hp = 0, a->died = now, g->kills++, g->target = -1;
        g->score += G_POINTS * (a->kind == 4 ? 6 : a->kind == 3 ? 3 : 1);
    }
    if (!g->ammo) g->reload_at = now;
    if (g->weapon + 1 < G_WEAPONS && g->kills >= G_ARMS[g->weapon + 1].from_kills) {   /* a new weapon */
        g->weapon++;
        g->ammo = G_ARMS[g->weapon].mag, g->reload_at = 0, g->unlocked_at = now;
    }
}

#define WHITE 0xFFF1F5F9u
#define CYAN 0xFF38E1FFu
#define AMBER 0xFFFFC043u
#define RED 0xFFFF3B5Cu
#define GREEN 0xFF3DFFA2u
#define EMPTY 0xFF2A3440u
#define PANEL 0xA8060D18u
#define DIM 0x8038E1FFu

static void number(char *out, unsigned v) {
    char d[12];
    int n = 0;
    do d[n++] = (char)('0' + v % 10), v /= 10; while (v);
    for (int i = 0; i < n; i++) out[i] = d[n - 1 - i];
    out[n] = 0;
}

static void line(surface s, float x0, float y0, float x1, float y1, float r, uint32_t c) {
    gfx_line(s, (pt){ x0, y0 }, (pt){ x1, y1 }, r, r, c);
}

/* glass panel with cut corners */
static void panel_draw(surface s, float x, float y, float w, float h) {
    const float k = 18;
    const pt v[] = { { x + k, y }, { x + w, y }, { x + w, y + h - k }, { x + w - k, y + h }, { x, y + h }, { x, y + k } };
    gfx_poly(s, v, 6, PANEL, PANEL);
    for (int i = 0, j = 5; i < 6; j = i++) line(s, v[j].x, v[j].y, v[i].x, v[i].y, 1, DIM);
    line(s, x + k, y, x + k + w * .3f, y, 2.5f, CYAN);
    line(s, x, y + k, x + k, y, 2.5f, CYAN);
}

/* panels never change: each size is drawn once and then copied */
static void panel(surface s, float x, float y, int w, int h) {
    static uint32_t store[4][424 * 168];
    static int size[4][2];
    int i = 0;
    while (i < 3 && size[i][0] && (size[i][0] != w || size[i][1] != h)) i++;
    const surface p = { store[i], w + 4, h + 4, NULL };
    if (size[i][0] != w || size[i][1] != h) {
        memset(store[i], 0, sizeof store[i]);
        panel_draw(p, 2, 2, (float)w, (float)h);
        size[i][0] = w, size[i][1] = h;
    }
    gfx_sprite(s, p, x - 2, y - 2, (float)p.w, (float)p.h, 0);
}

static void draw_alien(surface s, const g_alien *a, int slot, uint64_t now) {
    float size = a->size * 1.35f;                                   /* the body fills about three quarters of its picture */
    if (now - a->born < G_GROW_US) size *= (float)(now - a->born) / (float)G_GROW_US;
    if (a->died) {                                 /* flash, shock ring, sparks */
        const float t = (float)(now - a->died) / G_BURST_US, keep = t >= 1 ? 0 : 1 - t;
        const uint32_t alpha = (uint32_t)(255 * keep) << 24;
        gfx_glow(s, a->x, a->y, a->size * (.5f + t * .4f), alpha | 0xFFE9A8u);
        gfx_arc(s, a->x, a->y, a->size * (.2f + t), 3 + 9 * keep, 0, 1, alpha | 0x38E1FFu);
        for (int k = 0; k < 18; k++) {
            const float turn = (float)k * .349f + (float)slot, reach = a->size * t * (.7f + (float)(k % 4) * .2f);
            const float c = cosf(turn), n = sinf(turn);
            gfx_line(s, (pt){ a->x + c * reach * .7f, a->y + n * reach * .7f }, (pt){ a->x + c * reach, a->y + n * reach },
                     .5f, 1 + 5 * keep, alpha | (k & 1 ? 0xFF5C8Au : 0xFFC043u));
        }
        return;
    }
    const int frame = (int)((now / 110000u + (uint64_t)slot * 3) % ART_FRAMES);
    const float bob = sinf((float)(now % 6283185u) / 260000.0f + (float)slot * 2) * a->size * .04f;
    const bool flash = a->hit_at && now - a->hit_at < 120000u;
    gfx_sprite(s, art_alien(a->kind, frame), a->x - size / 2, a->y + bob - size / 2, size, size, flash ? 200 : 0);
    const int full = a->max_hp ? a->max_hp : G_HP;
    const float bar = a->size * .7f, step = bar / (float)full, top = a->y - a->size * .66f, gap = step * .18f;
    for (int k = 0; k < full; k++)
        line(s, a->x - bar / 2 + (float)k * step + gap, top, a->x - bar / 2 + (float)(k + 1) * step - gap, top, 4,
             k < a->hp ? (a->kind >= 3 ? AMBER : RED) : EMPTY);
}

/* corners closing in on the alien under the crosshair */
static void draw_lock(surface s, const g_alien *a, uint64_t since, uint64_t now) {
    float t = (float)(now - since) / G_AIM_US;
    if (t > 1) t = 1;
    const float r = a->size * (.95f - .3f * t), k = r * .35f;
    for (int i = 0; i < 4; i++) {
        const float dx = i & 1 ? 1 : -1, dy = i & 2 ? 1 : -1, x = a->x + dx * r, y = a->y + dy * r;
        line(s, x, y, x - dx * k, y, 3, RED);
        line(s, x, y, x, y - dy * k, 3, RED);
    }
}

/* a chevron at the edge points to an alien that is out of the picture */
static void draw_arrow(surface s, const g_alien *a) {
    const float w = (float)s.w, h = (float)s.h;
    if (a->x >= 0 && a->x < w && a->y >= 0 && a->y < h) return;
    const float ox = a->x < 0 ? -1 : a->x >= w ? 1 : 0, oy = ox != 0 ? 0 : a->y < 0 ? -1 : 1;
    const float x = ox < 0 ? 4 : ox > 0 ? w - 4 : a->x < 40 ? 40 : a->x > w - 40 ? w - 40 : a->x;
    const float y = oy < 0 ? 4 : oy > 0 ? h - 4 : a->y < 40 ? 40 : a->y > h - 40 ? h - 40 : a->y;
    const pt v[] = { { x, y }, { x - ox * 44 - oy * 30, y - oy * 44 - ox * 30 }, { x - ox * 26, y - oy * 26 },
                     { x - ox * 44 + oy * 30, y - oy * 44 + ox * 30 } };
    gfx_poly(s, v, 4, RED, RED);
}

static void draw_gun(surface s, const game *g, uint64_t now) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    const uint32_t tint = arm->colour & 0xFFFFFFu;
    const bool firing = g->shots && now - g->shot_at < 100000u;
    const float cx = (float)s.w / 2;
    float down = 40;
    if (firing) down = 40 + 26 * (1 - (float)(now - g->shot_at) / 100000.0f);       /* kick back */
    else if (g->reload_at) {
        const float t = fminf((float)(now - g->reload_at) / (float)arm->reload_us, 1);
        down = 40 + 130 * sinf(t * 3.14159f);                                       /* lowered and up again */
    }
    const float top = (float)s.h - ART_GUN_H + down;
    if (firing) {                                   /* bolt to the crosshair and muzzle flash */
        const float thick = g->weapon == 2 ? 2.0f : 1.0f;
        const int barrels = g->weapon == 1 ? 2 : 1;
        const pt aim = { cx, (float)s.h / 2 };
        for (int b = 0; b < barrels; b++) {
            const pt muzzle = { cx + (barrels == 2 ? (b ? 54.0f : -54.0f) : 0), top + 30 };
            gfx_line(s, muzzle, aim, 22 * thick, 6 * thick, 0x60000000u | tint);
            gfx_line(s, muzzle, aim, 7 * thick, 2 * thick, 0xFFF0FCFFu);
            gfx_glow(s, muzzle.x, muzzle.y, 90 * thick, 0xF0000000u | tint);
            for (int k = 0; k < 7; k++) {
                const float turn = 3.14159f * (1.05f + (float)k * .15f);
                gfx_line(s, muzzle, (pt){ muzzle.x + cosf(turn) * 80 * thick, muzzle.y + sinf(turn) * 66 * thick }, 7, .5f,
                         0xE0F0FCFFu);
            }
        }
        if (g->weapon == 2) gfx_glow(s, aim.x, aim.y, 110, 0xE0000000u | tint);
    }
    gfx_sprite(s, art_gun(g->weapon), cx - ART_GUN_W / 2.0f, top, ART_GUN_W, ART_GUN_H, firing ? 40 : 0);
    if (g->reload_at) gfx_glow(s, cx, top + 232, 70, 0xD0FFC043u);
}

static void draw_crosshair(surface s, const game *g) {
    const float cx = (float)s.w / 2, cy = (float)s.h / 2;
    const uint32_t c = g->target >= 0 ? RED : 0xE0E6FBFFu;
    for (int i = 0; i < 4; i++) {
        const float dx = i == 0 ? -1 : i == 1 ? 1 : 0, dy = i == 2 ? -1 : i == 3 ? 1 : 0;
        line(s, cx + dx * 16, cy + dy * 16, cx + dx * 34, cy + dy * 34, 2.5f, c);
        gfx_arc(s, cx, cy, 52, 3, (float)i / 4 + .06f, (float)i / 4 + .19f, g->target >= 0 ? RED : DIM);
    }
    gfx_ellipse(s, cx, cy, 3.5f, 3.5f, c, c);
}

/* what the last picture painted, so only that has to be cleared and sent again */
static uint8_t painted[GFX_TILES], changed[GFX_TILES];
static uint32_t *canvas;
static int canvas_w, canvas_h;

void game_canvas_reset(void) { canvas = NULL; }
const uint8_t *game_changed(void) { return changed; }

static void clear_painted(uint32_t *px, int w, int h) {
    if (px != canvas || w != canvas_w || h != canvas_h) {
        memset(px, 0, (size_t)w * (size_t)h * 4);
        memset(changed, 1, sizeof changed);
        canvas = px, canvas_w = w, canvas_h = h;
        return;
    }
    memcpy(changed, painted, sizeof changed);
    const int cols = (w + GFX_TILE - 1) / GFX_TILE;
    for (int y = 0; y < h; y++)
        for (int i = 0; i < cols; i++)
            if (painted[y / GFX_TILE * cols + i]) {
                const int x = i * GFX_TILE, n = x + GFX_TILE > w ? w - x : GFX_TILE;
                memset(px + (size_t)y * (size_t)w + x, 0, (size_t)n * 4);
            }
}

void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h) {
    clear_painted(px, w, h);
    memset(painted, 0, sizeof painted);
    art_prepare();
    const surface s = { px, w, h, painted };
    unsigned live = 0;
    for (int i = 0; i < G_ALIENS; i++) {
        const g_alien *a = &g->a[i];
        if (!a->used) continue;
        draw_alien(s, a, i, now);
        if (!a->died) live++, draw_arrow(s, a);
    }
    if (g->target >= 0) draw_lock(s, &g->a[g->target], g->aim_since, now);
    draw_gun(s, g, now);
    draw_crosshair(s, g);

    char n[12];
    const float fw = (float)w, fh = (float)h;
    /* top left: is the picture being followed */
    panel(s, 36, 36, 250, 58);
    gfx_glow(s, 64, 64, 24, g->tracking ? 0x903DFFA2u : 0x90FF3B5Cu);
    gfx_ellipse(s, 64, 64, 11, 11, g->tracking ? GREEN : RED, g->tracking ? GREEN : RED);
    gfx_text(s, 92, 53, 24, g->tracking ? "TRACK" : "LOST", WHITE);
    /* top middle: aliens alive */
    panel(s, fw / 2 - 150, 36, 300, 58);
    gfx_text(s, fw / 2 - 126, 54, 22, "HOSTILES", WHITE);
    number(n, live);
    gfx_text(s, fw / 2 + 100, 48, 34, n, AMBER);
    /* bottom left: weapon and score */
    panel(s, 36, fh - 200, 320, 164);
    const g_weapon *arm = &G_ARMS[g->weapon];
    gfx_text(s, 60, fh - 178, 28, arm->name, arm->colour);
    if (g->weapon + 1 < G_WEAPONS) {                 /* kills until the next weapon */
        const unsigned want = G_ARMS[g->weapon + 1].from_kills;
        number(n, want > g->kills ? want - g->kills : 0);
        gfx_text(s, 232, fh - 138, 16, "NEXT", DIM | 0xFF000000u);
        gfx_text(s, 306, fh - 142, 22, n, WHITE);
    }
    gfx_text(s, 60, fh - 138, 16, "SCORE", DIM | 0xFF000000u);
    number(n, g->score);
    gfx_text(s, 60, fh - 108, 48, n, AMBER);
    /* bottom right: energy cells or reload */
    const float right = fw - 360;
    panel(s, right, fh - 200, 320, 164);
    if (g->reload_at) {
        uint64_t done = now - g->reload_at;
        if (done > arm->reload_us) done = arm->reload_us;
        gfx_text(s, right + 160 - gfx_text_width("RELOAD", 36) / 2, fh - 164, 36, "RELOAD", AMBER);
        const float end = right + 24 + 272 * (float)done / (float)arm->reload_us;
        const pt back[] = { { right + 24, fh - 100 }, { right + 296, fh - 100 }, { right + 296, fh - 72 }, { right + 24, fh - 72 } };
        const pt part[] = { back[0], { end, fh - 100 }, { end, fh - 72 }, back[3] };
        gfx_poly(s, back, 4, EMPTY, EMPTY);
        if (done) gfx_poly(s, part, 4, AMBER, AMBER);
    } else {
        const uint32_t col = g->ammo > 2 ? arm->colour : RED;
        gfx_text(s, right + 24, fh - 170, 20, "ENERGY", WHITE);
        number(n, (unsigned)g->ammo);
        gfx_text(s, right + 296 - gfx_text_width(n, 54), fh - 180, 54, n, col);
        const float pitch = 280.0f / (float)arm->mag, wide = pitch * .69f, lean = wide / 4;
        for (int i = 0; i < arm->mag; i++) {
            const float x = right + 24 + (float)i * pitch;
            const pt cell[] = { { x + lean, fh - 100 }, { x + wide, fh - 100 }, { x + wide - lean, fh - 64 }, { x, fh - 64 } };
            const uint32_t c = i < g->ammo ? col : EMPTY;
            gfx_poly(s, cell, 4, c, c);
        }
    }
    if (g->unlocked_at && now - g->unlocked_at < G_BANNER_US) {
        panel(s, fw / 2 - 210, 140, 420, 96);
        gfx_text(s, fw / 2 - gfx_text_width("NEW WEAPON", 26) / 2, 154, 26, "NEW WEAPON", WHITE);
        gfx_text(s, fw / 2 - gfx_text_width(arm->name, 34) / 2, 192, 34, arm->name, arm->colour);
    }
    for (int i = 0; i < GFX_TILES; i++) changed[i] |= painted[i];
}

void game_draw_testcard(uint32_t *px, int w, int h) {
    art_prepare();                                  /* while the test card is up */
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) px[i] = 0xFFC2255Cu;      /* magenta frame */
    for (int y = 20; y < h - 20; y++)
        for (int x = 20; x < w - 20; x++) px[(size_t)y * (size_t)w + (size_t)x] = 0xFF101418u;
    for (int y = h / 4; y < h / 4 + h / 2; y++)
        for (int x = w / 4; x < w / 4 + w / 2; x++) px[(size_t)y * (size_t)w + (size_t)x] = 0xFFFFD43Bu;   /* yellow block */
}
