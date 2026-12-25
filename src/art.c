// SPDX-License-Identifier: AGPL-3.0-or-later
#include "art.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>

static uint32_t aliens[ART_KINDS][ART_FRAMES][ART_ALIEN * ART_ALIEN];
static uint32_t gun[ART_GUN_W * ART_GUN_H];

#define P(x, y) ((pt){ (x), (y) })
#define POLY(s, c0, c1, ...) do { const pt v_[] = { __VA_ARGS__ }; gfx_poly(s, v_, (int)(sizeof v_ / sizeof *v_), c0, c1); } while (0)

static void eye(surface s, float x, float y, float r, uint32_t iris, float look) {
    gfx_glow(s, x, y, r * 2.2f, (iris & 0xFFFFFFu) | 0x90000000u);
    gfx_ellipse(s, x, y, r, r, 0xFFFFFFFFu, iris);
    gfx_ellipse(s, x + look, y + r * .1f, r * .28f, r * .7f, 0xFF12040Au, 0xFF12040Au);
    gfx_ellipse(s, x - r * .35f, y - r * .4f, r * .2f, r * .2f, 0xF0FFFFFFu, 0xF0FFFFFFu);
}

/* a floating jelly: glass dome over a brain, waving tentacles */
static void jelly(surface s, float w) {
    for (int i = 0; i < 6; i++) {
        const float x = 68 + (float)i * 24, phase = w + (float)i * 1.1f;
        pt a = P(x, 138);
        for (int k = 1; k <= 7; k++) {
            const pt b = P(x + sinf(phase + (float)k * .8f) * (float)k * 2.6f + ((float)i - 2.5f) * (float)k * 2.0f,
                           138 + (float)k * 13);
            gfx_line(s, a, b, 8.5f - (float)k, 7.5f - (float)k, 0xFF7C3AEDu);
            a = b;
        }
        gfx_glow(s, a.x, a.y, 10, 0xE0F0ABFCu);
    }
    const float breathe = sinf(w) * 4;
    gfx_glow(s, 128, 104, 120, 0x50A855F7u);
    gfx_ellipse(s, 128, 100, 82 + breathe, 66 - breathe / 2, 0xFFC4B5FDu, 0xFF4C1D95u);
    gfx_ellipse(s, 128, 92, 56, 36, 0xB0F472B6u, 0xB0831843u);
    for (int i = -2; i <= 2; i++) gfx_arc(s, 128 + (float)i * 20, 92, 15, 3, .55f, .95f, 0xC0FBCFE8u);
    gfx_ellipse(s, 102, 62, 30, 13, 0xA0FFFFFFu, 0x10FFFFFFu);
    for (int i = 0; i < 9; i++) gfx_ellipse(s, 62 + (float)i * 16.5f, 140 + sinf(w + (float)i) * 3, 11, 9,
                                             0xFF8B5CF6u, 0xFF3B0764u);
    eye(s, 104, 124, 15, 0xFF22D3EEu, sinf(w) * 3);
    eye(s, 152, 124, 15, 0xFF22D3EEu, sinf(w) * 3);
}

/* an armoured insect: beating wings, mandibles, segmented tail */
static void stinger(surface s, float w) {
    const float flap = sinf(w) * 30;
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side;
        POLY(s, 0x90A5F3FCu, 0x3022D3EEu, P(128 + d * 26, 104), P(128 + d * 78, 46 + flap), P(128 + d * 122, 34 + flap),
             P(128 + d * 108, 80 + flap * .6f), P(128 + d * 52, 118));
        POLY(s, 0x7067E8F9u, 0x200891B2u, P(128 + d * 28, 122), P(128 + d * 104, 122 - flap * .5f),
             P(128 + d * 92, 156 - flap * .4f), P(128 + d * 40, 142));
        for (int v = 0; v < 3; v++)
            gfx_line(s, P(128 + d * 30, 108), P(128 + d * (86 + (float)v * 14), 44 + flap + (float)v * 14), 1.6f, .6f,
                     0xD0E0F2FEu);
        const float leg = sinf(w + d) * 6;
        for (int k = 0; k < 2; k++) {
            const pt knee = P(128 + d * (62 + (float)k * 14), 150 + (float)k * 18 + leg);
            gfx_line(s, P(128 + d * 26, 130 + (float)k * 12), knee, 6, 4, 0xFF9F1239u);
            gfx_line(s, knee, P(128 + d * (54 + (float)k * 20), 196 + (float)k * 18 + leg), 4, 1, 0xFFFB7185u);
        }
    }
    for (int k = 4; k >= 0; k--)
        gfx_ellipse(s, 128 + sinf(w + (float)k * .7f) * (float)k * 2.5f, 148 + (float)k * 18, 30 - (float)k * 5,
                    17 - (float)k * 1.8f, 0xFFF43F5Eu, 0xFF4C0519u);
    POLY(s, 0xFFFB7185u, 0xFF881337u, P(128, 60), P(170, 92), P(164, 142), P(128, 160), P(92, 142), P(86, 92));
    POLY(s, 0xFFFDA4AFu, 0xFFBE123Cu, P(128, 66), P(148, 88), P(128, 102), P(108, 88));
    gfx_line(s, P(128, 104), P(128, 156), 2, 2, 0xFF4C0519u);
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side, bite = fabsf(sinf(w)) * 7;
        gfx_line(s, P(128 + d * 14, 62), P(128 + d * 34, 30), 4, 1, 0xFFFDA4AFu);
        gfx_line(s, P(128 + d * 24, 136), P(128 + d * (28 - bite), 168), 8, 4, 0xFFE2E8F0u);
        gfx_line(s, P(128 + d * (28 - bite), 168), P(128 + d * (10 - bite), 180), 4, 1, 0xFFE2E8F0u);
        eye(s, 128 + d * 24, 112, 14, 0xFFFACC15u, d * 2);
    }
}

/* a mechanical watcher: turning spikes, iris rings, plates */
static void watcher(surface s, float w, int frame) {
    const float turn = (float)frame / ART_FRAMES / 8;     /* eight spikes: one step closes the loop */
    gfx_glow(s, 128, 128, 126, 0x4022C55Eu);
    for (int i = 0; i < 8; i++) {
        const float a = ((float)i / 8 + turn) * 6.2831853f, c = cosf(a), n = sinf(a);
        POLY(s, 0xFFCBD5E1u, 0xFF475569u, P(128 + c * 70 - n * 17, 128 + n * 70 + c * 17), P(128 + c * 118, 128 + n * 118),
             P(128 + c * 70 + n * 17, 128 + n * 70 - c * 17));
        gfx_glow(s, 128 + c * 112, 128 + n * 112, 10, 0xF04ADE80u);
    }
    gfx_ellipse(s, 128, 128, 78, 78, 0xFF94A3B8u, 0xFF0F172Au);
    gfx_arc(s, 128, 128, 70, 4, .55f, .95f, 0xD0F8FAFCu);
    for (int i = 0; i < 3; i++)
        gfx_arc(s, 128, 128, 61, 7, -turn * 8 / 3 + (float)i / 3, -turn * 8 / 3 + (float)i / 3 + .22f, 0xFF4ADE80u);
    gfx_ellipse(s, 128, 128, 48, 48, 0xFF052E16u, 0xFF14532Du);
    eye(s, 128, 128, 34 + sinf(w) * 2, 0xFF4ADE80u, sinf(w) * 7);
    POLY(s, 0xFF64748Bu, 0xFF1E293Bu, P(78, 70), P(128, 52), P(178, 70), P(164, 88), P(128, 78), P(92, 88));
    POLY(s, 0xFF475569u, 0xFF0F172Au, P(90, 172), P(128, 182), P(166, 172), P(180, 188), P(128, 206), P(76, 188));
    for (int i = 0; i < 3; i++) gfx_ellipse(s, 108 + (float)i * 20, 192, 4, 4, 0xFF4ADE80u, 0xFF4ADE80u);
}

/* first-person blaster, pointing up at the crosshair */
static void blaster(surface s) {
    const float c = ART_GUN_W / 2.0f;
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side;
        /* side pod with vents */
        POLY(s, 0xFF334155u, 0xFF0B1120u, P(c + d * 96, 190), P(c + d * 196, 240), P(c + d * 232, 380), P(c + d * 96, 380));
        for (int k = 0; k < 4; k++)
            gfx_line(s, P(c + d * 124, 262 + (float)k * 24), P(c + d * (178 + (float)k * 7), 280 + (float)k * 24), 4, 4,
                     0xFF020617u);
        gfx_line(s, P(c + d * 98, 192), P(c + d * 194, 241), 2, 2, 0xFF38E1FFu);
        /* rail */
        POLY(s, 0xFFE2E8F0u, 0xFF475569u, P(c + d * 24, 22), P(c + d * 40, 18), P(c + d * 76, 210), P(c + d * 46, 214));
        gfx_line(s, P(c + d * 34, 30), P(c + d * 62, 196), 1.5f, 1.5f, 0xFF38E1FFu);
    }
    /* core between the rails */
    POLY(s, 0xFF1E293Bu, 0xFF0F172Au, P(c - 24, 40), P(c + 24, 40), P(c + 46, 214), P(c - 46, 214));
    for (int k = 0; k < 5; k++) {
        const float y = 60 + (float)k * 32, half = 20 + (float)k * 5;
        gfx_glow(s, c, y, half * 1.5f, 0x7038E1FFu);
        gfx_line(s, P(c - half, y), P(c + half, y), 4 + (float)k * .5f, 4 + (float)k * .5f, 0xFF7DD3FCu);
    }
    gfx_ellipse(s, c, 30, 22, 14, 0xFF0F172Au, 0xFF334155u);
    gfx_ellipse(s, c, 30, 11, 7, 0xFFE0F2FEu, 0xFF0284C7u);
    /* receiver */
    POLY(s, 0xFF64748Bu, 0xFF1E293Bu, P(c - 92, 196), P(c - 40, 180), P(c + 40, 180), P(c + 92, 196), P(c + 128, 380),
         P(c - 128, 380));
    POLY(s, 0xFF94A3B8u, 0xFF475569u, P(c - 62, 204), P(c + 62, 204), P(c + 76, 262), P(c - 76, 262));
    POLY(s, 0xFF0F172Au, 0xFF020617u, P(c - 48, 216), P(c + 48, 216), P(c + 56, 250), P(c - 56, 250));
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side;
        gfx_line(s, P(c + d * 90, 200), P(c + d * 122, 372), 3, 3, 0xFFCBD5E1u);
        gfx_ellipse(s, c + d * 68, 300, 8, 8, 0xFFE2E8F0u, 0xFF475569u);
        gfx_ellipse(s, c + d * 82, 350, 8, 8, 0xFFE2E8F0u, 0xFF475569u);
    }
}

void art_prepare(void) {
    static bool done;
    if (done) return;
    done = true;
    for (int f = 0; f < ART_FRAMES; f++) {
        const float w = (float)f / ART_FRAMES * 6.2831853f;
        jelly(art_alien(0, f), w);
        stinger(art_alien(1, f), w);
        watcher(art_alien(2, f), w, f);
    }
    blaster(art_gun());
}

surface art_alien(int kind, int frame) { return (surface){ aliens[kind][frame], ART_ALIEN, ART_ALIEN, NULL }; }
surface art_gun(void) { return (surface){ gun, ART_GUN_W, ART_GUN_H, NULL }; }
