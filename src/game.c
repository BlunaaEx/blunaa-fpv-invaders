// SPDX-License-Identifier: AGPL-3.0-or-later
#include "game.h"
#include <math.h>
#include <string.h>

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
        *a = (g_alien){ .x = x, .y = y, .size = size, .born = now, .hp = G_HP, .used = true };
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

    if (g->reload_at && now - g->reload_at >= G_RELOAD_US) g->ammo = G_MAG, g->reload_at = 0;

    int under = -1;
    for (int i = 0; i < G_ALIENS; i++) {
        const g_alien *a = &g->a[i];
        if (!alive(a) || now - a->born < G_GROW_US) continue;
        if (fabsf(a->x - w / 2) > a->size / 2 || fabsf(a->y - h / 2) > a->size / 2) continue;
        if (under < 0 || a->size > g->a[under].size) under = i;    /* the nearest one */
    }
    if (under != g->target) g->target = under, g->aim_since = now;
    if (under < 0 || !g->ammo || now - g->aim_since < G_AIM_US || (g->shots && now - g->shot_at < G_SHOT_US)) return;
    g_alien *a = &g->a[under];
    g->ammo--, g->shots++, g->hits++, g->shot_at = now, a->hit_at = now;
    if (--a->hp == 0) a->died = now, g->kills++, g->target = -1;
    if (!g->ammo) g->reload_at = now;
}

static void rect(uint32_t *px, int w, int h, int x, int y, int rw, int rh, uint32_t c) {
    if (x < 0) rw += x, x = 0;
    if (y < 0) rh += y, y = 0;
    if (x + rw > w) rw = w - x;
    if (y + rh > h) rh = h - y;
    for (int j = 0; j < rh; j++)
        for (int i = 0; i < rw; i++) px[(size_t)(y + j) * (size_t)w + (size_t)(x + i)] = c;
}

/* own pixel art: . clear, B body, D outline, E eye, P pupil, T tooth */
static const char *const ART[12] = {
    "..D......D..",
    "..DD....DD..",
    "...DDDDDD...",
    "..DBBBBBBD..",
    ".DBEEBBEEBD.",
    ".DBEPBBPEBD.",
    "DBBBBBBBBBBD",
    "DBDTDTDTDDBD",
    "DBDDDDDDDDBD",
    ".DBTDTDTDBD.",
    "..DBBBBBBD..",
    "..DD....DD..",
};

/* 5x7 letters and digits, one byte per row, bit 4 is the left column */
static const struct { char c; uint8_t r[7]; } FONT[] = {
    { '0', { 14, 17, 19, 21, 25, 17, 14 } }, { '1', { 4, 12, 4, 4, 4, 4, 14 } },  { '2', { 14, 17, 1, 2, 4, 8, 31 } },
    { '3', { 31, 2, 4, 2, 1, 17, 14 } },     { '4', { 2, 6, 10, 18, 31, 2, 2 } }, { '5', { 31, 16, 30, 1, 1, 17, 14 } },
    { '6', { 6, 8, 16, 30, 17, 17, 14 } },   { '7', { 31, 1, 2, 4, 8, 8, 8 } },   { '8', { 14, 17, 17, 14, 17, 17, 14 } },
    { '9', { 14, 17, 17, 15, 1, 2, 12 } },   { 'A', { 14, 17, 17, 31, 17, 17, 17 } },
    { 'B', { 30, 17, 17, 30, 17, 17, 30 } }, { 'C', { 14, 17, 16, 16, 16, 17, 14 } },
    { 'D', { 30, 17, 17, 17, 17, 17, 30 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } },
    { 'I', { 14, 4, 4, 4, 4, 4, 14 } },      { 'K', { 17, 18, 20, 24, 20, 18, 17 } },
    { 'L', { 16, 16, 16, 16, 16, 16, 31 } }, { 'M', { 17, 27, 21, 21, 17, 17, 17 } },
    { 'N', { 17, 17, 25, 21, 19, 17, 17 } }, { 'O', { 14, 17, 17, 17, 17, 17, 14 } },
    { 'R', { 30, 17, 17, 30, 20, 18, 17 } }, { 'S', { 15, 16, 16, 14, 1, 1, 30 } },
    { 'T', { 31, 4, 4, 4, 4, 4, 4 } },
};

static int text_width(const char *s, int px_size) { return (int)strlen(s) * 6 * px_size - px_size; }

static void text(uint32_t *px, int w, int h, int x, int y, int size, const char *s, uint32_t col) {
    for (; *s; s++, x += 6 * size)
        for (size_t i = 0; i < sizeof FONT / sizeof *FONT; i++) {
            if (FONT[i].c != *s) continue;
            for (int r = 0; r < 7; r++)
                for (int c = 0; c < 5; c++)
                    if (FONT[i].r[r] >> (4 - c) & 1) rect(px, w, h, x + c * size, y + r * size, size, size, col);
        }
}

static void number(char *out, unsigned v) {
    char d[12];
    int n = 0;
    do d[n++] = (char)('0' + v % 10), v /= 10; while (v);
    for (int i = 0; i < n; i++) out[i] = d[n - 1 - i];
    out[n] = 0;
}

#define WHITE 0xFFF1F3F5u
#define AMBER 0xFFFFD43Bu
#define RED 0xFFE03131u
#define GREEN 0xFF2F9E44u
#define PANEL 0xB0101418u

static void panel(uint32_t *px, int w, int h, int x, int y, int rw, int rh) {
    rect(px, w, h, x, y, rw, rh, PANEL);
    rect(px, w, h, x, y, rw, 4, 0xFF4C9AD4u);
}

static void draw_alien(uint32_t *px, int w, int h, const g_alien *a, uint64_t now) {
    float size = a->size;
    if (now - a->born < G_GROW_US) size *= (float)(now - a->born) / (float)G_GROW_US;
    const int cell = (int)(size / 12);
    if (cell < 1) return;
    const int x0 = (int)a->x - cell * 6, y0 = (int)a->y - cell * 6;
    if (a->died) {                                  /* pieces fly apart */
        const int far = (int)((float)(now - a->died) / G_BURST_US * a->size);
        for (int k = 0; k < 12; k++) {
            const float turn = (float)k * 0.5236f;
            rect(px, w, h, (int)(a->x + cosf(turn) * (float)far), (int)(a->y + sinf(turn) * (float)far), cell, cell,
                 k & 1 ? GREEN : AMBER);
        }
        return;
    }
    const bool flash = a->hit_at && now - a->hit_at < 120000u;
    for (int r = 0; r < 12; r++)
        for (int c = 0; c < 12; c++) {
            uint32_t col;
            switch (ART[r][c]) {
            case 'B': col = GREEN; break;
            case 'D': col = 0xFF0B3D1Au; break;
            case 'E': col = AMBER; break;
            case 'P': col = 0xFFC92A2Au; break;
            case 'T': col = WHITE; break;
            default: continue;
            }
            rect(px, w, h, x0 + c * cell, y0 + r * cell, cell, cell, flash ? 0xFFFFFFFFu : col);
        }
    for (int k = 0; k < a->hp; k++) rect(px, w, h, x0 + k * cell * 4, y0 - cell * 2, cell * 3, cell, RED);
}

/* a red mark at the edge points to an alien that is out of the picture */
static void draw_arrow(uint32_t *px, int w, int h, const g_alien *a) {
    if (a->x >= 0 && a->x < (float)w && a->y >= 0 && a->y < (float)h) return;
    int x = a->x < 0 ? 0 : a->x >= (float)w ? w - 16 : (int)a->x - 30;
    int y = a->y < 0 ? 0 : a->y >= (float)h ? h - 16 : (int)a->y - 30;
    const bool side = a->x < 0 || a->x >= (float)w;
    rect(px, w, h, x, y, side ? 16 : 60, side ? 60 : 16, RED);
}

static void draw_gun(uint32_t *px, int w, int h, const game *g, uint64_t now) {
    const bool firing = g->shots && now - g->shot_at < 100000u;
    const int cx = w / 2, down = firing ? 24 : g->reload_at ? 90 : 0, top = h - 250 + down;
    if (firing) {
        rect(px, w, h, cx - 50, top - 70, 100, 70, 0xD0FF922Bu);
        rect(px, w, h, cx - 24, top - 100, 48, 110, AMBER);
    }
    rect(px, w, h, cx - 30, top, 60, 110, 0xFF495057u);           /* barrel */
    rect(px, w, h, cx - 38, top, 76, 18, 0xFF868E96u);
    rect(px, w, h, cx - 70, top + 100, 140, 80, 0xFF343A40u);     /* body */
    rect(px, w, h, cx - 54, top + 116, 108, 14, g->reload_at ? AMBER : 0xFF4C9AD4u);
    rect(px, w, h, cx - 100, top + 170, 200, 200, 0xFF212529u);   /* grip, down to the edge */
}

void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h) {
    memset(px, 0, (size_t)w * (size_t)h * 4);
    unsigned live = 0;
    for (int i = 0; i < G_ALIENS; i++) {
        const g_alien *a = &g->a[i];
        if (!a->used) continue;
        draw_alien(px, w, h, a, now);
        if (!a->died) live++, draw_arrow(px, w, h, a);
    }
    draw_gun(px, w, h, g, now);
    const uint32_t cross = g->target >= 0 ? RED : 0xC0FFFFFFu;
    rect(px, w, h, w / 2 - 48, h / 2 - 3, 32, 6, cross);
    rect(px, w, h, w / 2 + 16, h / 2 - 3, 32, 6, cross);
    rect(px, w, h, w / 2 - 3, h / 2 - 48, 6, 32, cross);
    rect(px, w, h, w / 2 - 3, h / 2 + 16, 6, 32, cross);

    char n[12];
    /* top left: is the picture being followed */
    panel(px, w, h, 40, 40, 220, 60);
    rect(px, w, h, 56, 58, 28, 28, g->tracking ? GREEN : RED);
    text(px, w, h, 100, 60, 4, g->tracking ? "TRACK" : "LOST", WHITE);
    /* top middle: aliens alive */
    panel(px, w, h, w / 2 - 140, 40, 280, 60);
    text(px, w, h, w / 2 - 120, 58, 4, "ALIENS", WHITE);
    number(n, live);
    text(px, w, h, w / 2 + 70, 58, 4, n, AMBER);
    /* bottom left: weapon and score */
    panel(px, w, h, 40, h - 200, 320, 160);
    text(px, w, h, 60, h - 175, 5, "BLASTER", WHITE);
    text(px, w, h, 60, h - 110, 3, "SCORE", WHITE);
    number(n, g->kills * G_POINTS);
    text(px, w, h, 180, h - 116, 6, n, AMBER);
    /* bottom right: ammunition or reload */
    const int right = w - 360;
    panel(px, w, h, right, h - 200, 320, 160);
    if (g->reload_at) {
        uint64_t done = now - g->reload_at;
        if (done > G_RELOAD_US) done = G_RELOAD_US;
        text(px, w, h, right + 160 - text_width("RELOAD", 5) / 2, h - 165, 5, "RELOAD", AMBER);
        rect(px, w, h, right + 24, h - 100, 272, 28, 0xFF495057u);
        rect(px, w, h, right + 24, h - 100, (int)(272 * done / G_RELOAD_US), 28, AMBER);
    } else {
        text(px, w, h, right + 24, h - 165, 4, "AMMO", WHITE);
        number(n, (unsigned)g->ammo);
        text(px, w, h, right + 296 - text_width(n, 8), h - 175, 8, n, g->ammo > 2 ? AMBER : RED);
        for (int i = 0; i < G_MAG; i++)
            rect(px, w, h, right + 24 + i * 35, h - 100, 24, 36, i < g->ammo ? AMBER : 0xFF495057u);
    }
}

void game_draw_testcard(uint32_t *px, int w, int h) {
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) px[i] = 0xFFC2255Cu;      /* magenta frame */
    rect(px, w, h, 20, 20, w - 40, h - 40, 0xFF101418u);
    rect(px, w, h, w / 4, h / 4, w / 2, h / 2, 0xFFFFD43Bu);                     /* yellow block */
}
