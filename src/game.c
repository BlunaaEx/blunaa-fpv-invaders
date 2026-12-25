// SPDX-License-Identifier: AGPL-3.0-or-later
#include "game.h"
#include <math.h>
#include <string.h>

void game_init(game *g) {
    memset(g, 0, sizeof *g);
    g->target = -1;
    for (int i = 0; i < G_MARKERS; i++) g->m[i].hp = G_HP;
}

static bool alive(const g_monster *m, uint64_t now) {
    return m->placed && m->hp > 0 && now - m->seen <= G_HOLD_US;
}

void game_step(game *g, uint64_t now, const ar_tag *t, int n, float scale, int card_w, int card_h) {
    for (int i = 0; i < n; i++) {
        if (t[i].id < 0 || t[i].id >= G_MARKERS) continue;
        g_monster *m = &g->m[t[i].id];
        float x = 0, y = 0, side = 0;
        for (int c = 0; c < 4; c++) {
            x += t[i].u[c] / 4, y += t[i].v[c] / 4;
            side += hypotf(t[i].u[(c + 1) & 3] - t[i].u[c], t[i].v[(c + 1) & 3] - t[i].v[c]) / 4;
        }
        m->x = x * scale, m->y = y * scale;
        m->size = side * scale * 2.2f;
        if (m->size > (float)card_h) m->size = (float)card_h;
        m->seen = now, m->placed = true;
    }
    int hit = -1;
    for (int i = 0; i < G_MARKERS; i++) {
        g_monster *m = &g->m[i];
        if (m->hp <= 0 && now >= m->dead_until) m->hp = G_HP;
        if (!alive(m, now)) continue;
        if (fabsf(m->x - (float)card_w / 2) > m->size / 2 || fabsf(m->y - (float)card_h / 2) > m->size / 2) continue;
        if (hit < 0 || m->size > g->m[hit].size) hit = i;     /* the nearest one */
    }
    if (hit != g->target) g->target = hit, g->aim_since = now;
    if (hit >= 0 && now - g->aim_since >= G_AIM_US) {
        g_monster *m = &g->m[hit];
        m->hit_at = now, g->aim_since = now;
        if (--m->hp == 0) m->dead_until = now + G_RESPAWN_US, g->kills++, g->target = -1;
    }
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

/* 3x5 digits, one bit per pixel, row by row */
static const uint16_t DIGIT[10] = { 0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF };

void game_draw(const game *g, uint64_t now, uint32_t *px, int w, int h) {
    memset(px, 0, (size_t)w * (size_t)h * 4);
    for (int i = 0; i < G_MARKERS; i++) {
        const g_monster *m = &g->m[i];
        if (!alive(m, now)) continue;
        const bool flash = m->hit_at && now - m->hit_at < 150000u;
        const int cell = (int)(m->size / 12);
        if (cell < 1) continue;
        const int x0 = (int)m->x - cell * 6, y0 = (int)m->y - cell * 6;
        for (int r = 0; r < 12; r++)
            for (int c = 0; c < 12; c++) {
                uint32_t col;
                switch (ART[r][c]) {
                case 'B': col = 0xFF2F9E44u; break;
                case 'D': col = 0xFF0B3D1Au; break;
                case 'E': col = 0xFFFFD43Bu; break;
                case 'P': col = 0xFFC92A2Au; break;
                case 'T': col = 0xFFF1F3F5u; break;
                default: continue;
                }
                rect(px, w, h, x0 + c * cell, y0 + r * cell, cell, cell, flash ? 0xFFFFFFFFu : col);
            }
        for (int k = 0; k < m->hp; k++) rect(px, w, h, x0 + k * cell * 4, y0 - cell * 2, cell * 3, cell, 0xFFE03131u);
    }
    const uint32_t cross = g->target >= 0 ? 0xFFE03131u : 0xC0FFFFFFu;
    rect(px, w, h, w / 2 - 48, h / 2 - 3, 32, 6, cross);
    rect(px, w, h, w / 2 + 16, h / 2 - 3, 32, 6, cross);
    rect(px, w, h, w / 2 - 3, h / 2 - 48, 6, 32, cross);
    rect(px, w, h, w / 2 - 3, h / 2 + 16, 6, 32, cross);
    /* one box per marker id, left to right 0..3: green while the camera reads it */
    for (int i = 0; i < G_MARKERS; i++) {
        const g_monster *m = &g->m[i];
        const bool read = m->placed && now - m->seen <= G_HOLD_US;
        const int x = w / 2 - 134 + i * 72, y = h - 120;
        rect(px, w, h, x, y, 52, 52, 0xC0FFFFFFu);
        rect(px, w, h, x + 6, y + 6, 40, 40, read ? 0xFF2F9E44u : 0xFF101418u);
    }
    char d[10];
    int n = 0;
    unsigned v = g->kills;
    do d[n++] = (char)(v % 10), v /= 10; while (v && n < 10);
    for (int i = 0; i < n; i++) {
        const uint16_t bits = DIGIT[(int)d[n - 1 - i]];
        for (int b = 0; b < 15; b++)
            if (bits >> (14 - b) & 1) rect(px, w, h, w / 2 - n * 20 + i * 40 + (b % 3) * 10, 120 + (b / 3) * 10, 10, 10, 0xFFFFD43Bu);
    }
}

void game_draw_testcard(uint32_t *px, int w, int h) {
    for (size_t i = 0; i < (size_t)w * (size_t)h; i++) px[i] = 0xFFC2255Cu;      /* magenta frame */
    rect(px, w, h, 20, 20, w - 40, h - 40, 0xFF101418u);
    rect(px, w, h, w / 4, h / 4, w / 2, h / 2, 0xFFFFD43Bu);                     /* yellow block */
}

void half_picture(const uint8_t *y, int w, int h, uint8_t *half, int *hw, int *hh) {
    int ow = w / 2, oh = h / 2;
    if (ow > G_HALF_STRIDE) ow = G_HALF_STRIDE;
    if (oh > G_HALF_H) oh = G_HALF_H;
    memset(half, 0, (size_t)G_HALF_STRIDE * G_HALF_H);
    for (int j = 0; j < oh; j++) {
        const uint8_t *a = y + (size_t)j * 2 * (size_t)w, *b = a + w;
        for (int i = 0; i < ow; i++)
            half[j * G_HALF_STRIDE + i] = (uint8_t)((a[2 * i] + a[2 * i + 1] + b[2 * i] + b[2 * i + 1] + 2) / 4);
    }
    *hw = ow, *hh = oh;
}
