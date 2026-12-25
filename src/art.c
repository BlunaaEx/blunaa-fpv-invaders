// SPDX-License-Identifier: AGPL-3.0-or-later
#include "art.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>

static uint32_t aliens[ART_KINDS][ART_FRAMES][ART_ALIEN * ART_ALIEN];
static uint32_t gun[ART_GUNS][ART_GUN_W * ART_GUN_H];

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

/* a heavy armoured crab: claws open and close, thick shell */
static void brute(surface s, float w) {
    const float snap = (sinf(w) + 1) * 9, bob = sinf(w) * 3;
    gfx_glow(s, 128, 132, 124, 0x45F97316u);
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side;
        for (int k = 0; k < 3; k++) {
            const float lift = sinf(w + (float)k * 2 + d) * 7;
            const pt knee = P(128 + d * (84 + (float)k * 6), 146 + (float)k * 20 - lift);
            gfx_line(s, P(128 + d * 46, 140 + (float)k * 12), knee, 10, 7, 0xFF7C2D12u);
            gfx_line(s, knee, P(128 + d * (92 + (float)k * 4), 194 + (float)k * 16), 7, 2, 0xFFEA580Cu);
        }
        gfx_line(s, P(128 + d * 52, 108), P(128 + d * 88, 72 + bob), 15, 12, 0xFF9A3412u);
        POLY(s, 0xFFFDBA74u, 0xFFC2410Cu, P(128 + d * 76, 78), P(128 + d * (88 - snap), 24), P(128 + d * 108, 40),
             P(128 + d * 118, 80));
        POLY(s, 0xFFFB923Cu, 0xFF9A3412u, P(128 + d * 108, 76), P(128 + d * (108 + snap), 26), P(128 + d * 126, 52),
             P(128 + d * 124, 92));
    }
    POLY(s, 0xFFFB923Cu, 0xFF431407u, P(70, 98), P(104, 72), P(152, 72), P(186, 98), P(194, 146), P(160, 186), P(96, 186),
         P(62, 146));
    POLY(s, 0xFFFED7AAu, 0xFFEA580Cu, P(104, 78), P(152, 78), P(166, 102), P(128, 114), P(90, 102));
    for (int k = 0; k < 3; k++) gfx_line(s, P(84 + (float)k * 5, 150 + (float)k * 11), P(172 - (float)k * 5, 150 + (float)k * 11),
                                         3, 3, 0xFF431407u);
    for (int i = 0; i < 4; i++) eye(s, 92 + (float)i * 24, 124 + (i == 1 || i == 2 ? 6.0f : 0), 10, 0xFFFDE047u, sinf(w) * 2);
}

/* the biggest: a crowned machine with orbiting shards and a burning core */
static void overlord(surface s, float w, int frame) {
    const float turn = (float)frame / ART_FRAMES / 6;
    gfx_glow(s, 128, 128, 127, 0x70E11D48u);
    for (int i = 0; i < 6; i++) {
        const float a = ((float)i / 6 + turn) * 6.2831853f, c = cosf(a), n = sinf(a);
        POLY(s, 0xFFFDA4AFu, 0xFF9F1239u, P(128 + c * 96, 128 + n * 96), P(128 + c * 108 - n * 10, 128 + n * 108 + c * 10),
             P(128 + c * 124, 128 + n * 124), P(128 + c * 108 + n * 10, 128 + n * 108 - c * 10));
    }
    gfx_arc(s, 128, 128, 88, 5, turn * 6, turn * 6 + .7f, 0xC0FB7185u);
    POLY(s, 0xFFFDE68Au, 0xFFB45309u, P(70, 86), P(62, 28), P(98, 60), P(128, 14), P(158, 60), P(194, 28), P(186, 86));
    POLY(s, 0xFF475569u, 0xFF020617u, P(64, 84), P(192, 84), P(204, 142), P(166, 200), P(128, 222), P(90, 200), P(52, 142));
    POLY(s, 0xFF64748Bu, 0xFF1E293Bu, P(76, 92), P(180, 92), P(166, 112), P(128, 104), P(90, 112));
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side;
        eye(s, 128 + d * 36, 124, 17, 0xFFEF4444u, -d * 3);
        gfx_line(s, P(128 + d * 66, 132), P(128 + d * 36, 186), 3, 3, 0xFFF43F5Eu);
    }
    const float heat = 15 + sinf(w) * 5;
    gfx_glow(s, 128, 170, heat * 2.6f, 0xE0F97316u);
    gfx_ellipse(s, 128, 170, heat, heat, 0xFFFEF9C3u, 0xFFF97316u);
}

/* two barrels side by side */
static void twin(surface s) {
    const float c = ART_GUN_W / 2.0f;
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side, x = c + d * 54;
        POLY(s, 0xFFCBD5E1u, 0xFF334155u, P(x - 18, 28), P(x + 18, 28), P(x + 36, 230), P(x - 36, 230));
        POLY(s, 0xFF0F172Au, 0xFF1E293Bu, P(x - 7, 40), P(x + 7, 40), P(x + 15, 222), P(x - 15, 222));
        for (int k = 0; k < 6; k++) {
            const float y = 56 + (float)k * 28;
            gfx_glow(s, x, y, 20, 0x803DFFA2u);
            gfx_line(s, P(x - 9 - (float)k, y), P(x + 9 + (float)k, y), 3.5f, 3.5f, 0xFF86EFACu);
        }
        gfx_ellipse(s, x, 30, 18, 11, 0xFF0F172Au, 0xFF334155u);
        gfx_ellipse(s, x, 30, 8, 5, 0xFFDCFCE7u, 0xFF16A34Au);
        POLY(s, 0xFF334155u, 0xFF0B1120u, P(c + d * 92, 200), P(c + d * 210, 256), P(c + d * 250, 380), P(c + d * 92, 380));
        gfx_line(s, P(c + d * 94, 202), P(c + d * 208, 257), 2, 2, 0xFF3DFFA2u);
        for (int k = 0; k < 3; k++)
            gfx_line(s, P(c + d * 130, 290 + (float)k * 28), P(c + d * 210, 306 + (float)k * 28), 6, 6, 0xFF020617u);
    }
    POLY(s, 0xFF64748Bu, 0xFF1E293Bu, P(c - 110, 208), P(c + 110, 208), P(c + 140, 380), P(c - 140, 380));
    POLY(s, 0xFF94A3B8u, 0xFF475569u, P(c - 80, 220), P(c + 80, 220), P(c + 66, 282), P(c - 66, 282));
    gfx_ellipse(s, c, 320, 34, 34, 0xFF0F172Au, 0xFF020617u);
    gfx_arc(s, c, 320, 34, 5, 0, 1, 0xFF3DFFA2u);
}

/* a wide cannon with a charged orb in the muzzle */
static void nova(surface s) {
    const float c = ART_GUN_W / 2.0f;
    for (int side = -1; side <= 1; side += 2) {
        const float d = (float)side;
        POLY(s, 0xFFF1F5F9u, 0xFF64748Bu, P(c + d * 46, 18), P(c + d * 84, 40), P(c + d * 108, 214), P(c + d * 74, 214));
        POLY(s, 0xFF3B0764u, 0xFF12031Fu, P(c + d * 112, 150), P(c + d * 238, 270), P(c + d * 268, 380), P(c + d * 112, 380));
        gfx_line(s, P(c + d * 114, 152), P(c + d * 236, 270), 2.5f, 2.5f, 0xFFFF7BE5u);
        for (int k = 0; k < 3; k++)
            gfx_ellipse(s, c + d * (156 + (float)k * 22), 300 + (float)k * 24, 11, 11, 0xFFF5D0FEu, 0xFFA21CAFu);
    }
    POLY(s, 0xFF581C87u, 0xFF1E0533u, P(c - 48, 40), P(c + 48, 40), P(c + 80, 222), P(c - 80, 222));
    for (int k = 0; k < 4; k++) gfx_arc(s, c, 96 + (float)k * 34, 50 + (float)k * 9, 7, .08f, .42f, 0xFFE879F9u);
    gfx_glow(s, c, 46, 74, 0xF0FF7BE5u);
    gfx_ellipse(s, c, 46, 30, 30, 0xFFFFFFFFu, 0xFFC026D3u);
    POLY(s, 0xFF64748Bu, 0xFF1E293Bu, P(c - 118, 206), P(c + 118, 206), P(c + 152, 380), P(c - 152, 380));
    POLY(s, 0xFF94A3B8u, 0xFF475569u, P(c - 84, 220), P(c + 84, 220), P(c + 96, 278), P(c - 96, 278));
    for (int k = 0; k < 5; k++)
        gfx_line(s, P(c - 60 + (float)k * 30, 232), P(c - 66 + (float)k * 33, 266), 7, 7, 0xFF3B0764u);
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
        brute(art_alien(3, f), w);
        overlord(art_alien(4, f), w, f);
    }
    blaster(art_gun(0));
    twin(art_gun(1));
    nova(art_gun(2));
}

surface art_alien(int kind, int frame) { return (surface){ aliens[kind][frame], ART_ALIEN, ART_ALIEN, NULL }; }
surface art_gun(int which) { return (surface){ gun[which], ART_GUN_W, ART_GUN_H, NULL }; }
