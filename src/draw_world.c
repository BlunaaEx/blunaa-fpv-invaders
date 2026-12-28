// SPDX-License-Identifier: AGPL-3.0-or-later
/* The scene part of the picture: monsters, target lock, off-screen arrow, gun and crosshair. */
#include "draw.h"
#include <math.h>
#include "art.h"

float draw_bob(const g_alien *a, int slot, uint64_t now) {
    return sinf((float)(now % 6283185u) / 260000.0f + (float)slot * 2) * a->size * .04f;
}

void draw_alien(surface s, const g_alien *a, int slot, uint64_t now, int view, bool coarse) {
    draw_alien_bobbed(s, a, slot, now, view, coarse, draw_bob(a, slot, now));
}

void draw_alien_bobbed(surface s, const g_alien *a, int slot, uint64_t now, int view, bool coarse, float bob) {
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
    const int frame = (int)((now / 110000u + (uint64_t)slot * 3) % ART_FRAMES);     /* 110 ms per step */
    const bool flash = a->hit_at && now - a->hit_at < 120000u;                      /* white for 120 ms */
    (coarse && size > 2 * ART_ALIEN ? gfx_sprite_coarse : gfx_sprite)(
        s, art_view(a->kind, view, frame), a->x - size / 2, a->y + bob - size / 2, size, size, flash ? 200 : 0);
    /* hit points above the head, one segment each */
    const int full = a->max_hp ? a->max_hp : G_HP;
    const float bar = a->size * .7f, step = bar / (float)full, top = a->y - a->size * .66f, gap = step * .18f;
    for (int k = 0; k < full; k++)
        draw_line(s, a->x - bar / 2 + (float)k * step + gap, top, a->x - bar / 2 + (float)(k + 1) * step - gap, top, 4,
                  k < a->hp ? (a->kind >= 3 ? COL_AMBER : COL_RED) : COL_EMPTY);
}

void draw_lock(surface s, const g_alien *a, uint64_t since, uint64_t now) {
    float t = (float)(now - since) / G_AIM_US;            /* 1: aimed long enough to shoot */
    if (t > 1) t = 1;
    const float r = a->size * (.95f - .3f * t), k = r * .35f;
    for (int i = 0; i < 4; i++) {
        const float dx = i & 1 ? 1 : -1, dy = i & 2 ? 1 : -1, x = a->x + dx * r, y = a->y + dy * r;
        draw_line(s, x, y, x - dx * k, y, 3, COL_RED);
        draw_line(s, x, y, x, y - dy * k, 3, COL_RED);
    }
}

void draw_arrow(surface s, const g_alien *a) {
    const float w = (float)s.w, h = (float)s.h;
    if (a->x >= 0 && a->x < w && a->y >= 0 && a->y < h) return;
    /* one edge only: left or right wins over top or bottom */
    const float ox = a->x < 0 ? -1 : a->x >= w ? 1 : 0, oy = ox != 0 ? 0 : a->y < 0 ? -1 : 1;
    const float x = ox < 0 ? 4 : ox > 0 ? w - 4 : a->x < 40 ? 40 : a->x > w - 40 ? w - 40 : a->x;
    const float y = oy < 0 ? 4 : oy > 0 ? h - 4 : a->y < 40 ? 40 : a->y > h - 40 ? h - 40 : a->y;
    const pt v[] = { { x, y }, { x - ox * 44 - oy * 30, y - oy * 44 - ox * 30 }, { x - ox * 26, y - oy * 26 },
                     { x - ox * 44 + oy * 30, y - oy * 44 + ox * 30 } };
    gfx_poly(s, v, 4, COL_RED, COL_RED);
}

void draw_gun(surface s, const game *g, uint64_t now) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    const uint32_t tint = arm->colour & 0xFFFFFFu;
    const bool firing = g->shots && now - g->shot_at < FIRING_US;
    const float cx = (float)s.w / 2, k = g->small_gun ? 2.0f / 3 : 1;
    float down = 40;                                /* px of the gun below the card's edge */
    if (firing) down = 40 + 26 * (1 - (float)(now - g->shot_at) / (float)FIRING_US);       /* kick back */
    else if (g->reload_at) {
        const float t = fminf((float)(now - g->reload_at) / (float)arm->reload_us, 1);
        down = 40 + 130 * sinf(t * 3.14159f);                                       /* lowered and up again */
    }
    const float top = (float)s.h - (ART_GUN_H - down) * k;
    if (firing) {                                   /* bolt to the crosshair and muzzle flash */
        const float thick = g->weapon == 2 ? 2.0f : 1.0f;
        const int barrels = g->weapon == 1 ? 2 : 1;
        const pt aim = { cx, (float)s.h / 2 };
        for (int b = 0; b < barrels; b++) {
            const pt muzzle = { cx + (barrels == 2 ? (b ? 54.0f : -54.0f) * k : 0), top + 30 * k };
            gfx_line(s, muzzle, aim, 22 * thick, 6 * thick, 0x60000000u | tint);
            gfx_line(s, muzzle, aim, 7 * thick, 2 * thick, 0xFFF0FCFFu);
            gfx_glow(s, muzzle.x, muzzle.y, 90 * thick * k, 0xF0000000u | tint);
            for (int i = 0; i < 7; i++) {
                const float turn = 3.14159f * (1.05f + (float)i * .15f);
                gfx_line(s, muzzle, (pt){ muzzle.x + cosf(turn) * 80 * thick * k, muzzle.y + sinf(turn) * 66 * thick * k },
                         7 * k, .5f, 0xE0F0FCFFu);
            }
        }
        if (g->weapon == 2) gfx_glow(s, aim.x, aim.y, 110, 0xE0000000u | tint);
    }
    gfx_sprite(s, art_gun(g->weapon), cx - ART_GUN_W * k / 2, top, ART_GUN_W * k, ART_GUN_H * k, firing ? 40 : 0);
    if (g->reload_at) gfx_glow(s, cx, top + 232 * k, 70 * k, 0xD0FFC043u);
}

void draw_crosshair(surface s, const game *g) {
    const float cx = (float)s.w / 2, cy = (float)s.h / 2;
    const uint32_t c = g->target >= 0 ? COL_RED : 0xE0E6FBFFu;
    for (int i = 0; i < 4; i++) {
        const float dx = i == 0 ? -1 : i == 1 ? 1 : 0, dy = i == 2 ? -1 : i == 3 ? 1 : 0;
        draw_line(s, cx + dx * 16, cy + dy * 16, cx + dx * 34, cy + dy * 34, 2.5f, c);
        gfx_arc(s, cx, cy, 52, 3, (float)i / 4 + .06f, (float)i / 4 + .19f, g->target >= 0 ? COL_RED : COL_DIM);
    }
    gfx_ellipse(s, cx, cy, 3.5f, 3.5f, c, c);
}
