// SPDX-License-Identifier: AGPL-3.0-or-later
/* The readouts: tracking state, monsters present, weapon and score, energy or reload, banner. */
#include "draw.h"
#include <string.h>

/* decimal digits of v; out needs 11 bytes */
static void number(char *out, unsigned v) {
    char d[12];
    int n = 0;
    do d[n++] = (char)('0' + v % 10), v /= 10; while (v);
    for (int i = 0; i < n; i++) out[i] = d[n - 1 - i];
    out[n] = 0;
}

/* glass panel with cut corners */
static void panel_draw(surface s, float x, float y, float w, float h) {
    const float k = 18;                           /* size of the cut */
    const pt v[] = { { x + k, y }, { x + w, y }, { x + w, y + h - k }, { x + w - k, y + h }, { x, y + h }, { x, y + k } };
    gfx_poly(s, v, 6, COL_PANEL, COL_PANEL);
    for (int i = 0, j = 5; i < 6; j = i++) draw_line(s, v[j].x, v[j].y, v[i].x, v[i].y, 1, COL_DIM);
    draw_line(s, x + k, y, x + k + w * .3f, y, 2.5f, COL_CYAN);
    draw_line(s, x, y + k, x + k, y, 2.5f, COL_CYAN);
}

/* Panels never change: each size is drawn once and then copied. Four sizes at most, none larger
 * than 420x164 (plus a 2 px margin). */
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

/* Everything shown here must be part of hud_key in render.c, or it will not be redrawn. */
void draw_hud(surface s, const game *g, uint64_t now, unsigned live, int bar, bool banner) {
    const int w = s.w, h = s.h;
    const g_weapon *arm = &G_ARMS[g->weapon];
    char n[12];
    const float fw = (float)w, fh = (float)h;
    /* top left: is the picture being followed */
    panel(s, 36, 36, 250, 58);
    gfx_glow(s, 64, 64, 24, g->tracking ? 0x903DFFA2u : 0x90FF3B5Cu);
    gfx_ellipse(s, 64, 64, 11, 11, g->tracking ? COL_GREEN : COL_RED, g->tracking ? COL_GREEN : COL_RED);
    gfx_text(s, 92, 53, 24, g->tracking ? "TRACK" : "LOST", COL_WHITE);
    /* top middle: aliens alive */
    panel(s, fw / 2 - 150, 36, 300, 58);
    gfx_text(s, fw / 2 - 126, 54, 22, "HOSTILES", COL_WHITE);
    number(n, live);
    gfx_text(s, fw / 2 + 100, 48, 34, n, COL_AMBER);
    /* bottom left: weapon and score */
    panel(s, 36, fh - 200, 320, 164);
    gfx_text(s, 60, fh - 178, 28, arm->name, arm->colour);
    if (g->weapon + 1 < G_WEAPONS) {                 /* kills until the next weapon */
        const unsigned want = G_ARMS[g->weapon + 1].from_kills;
        number(n, want > g->kills ? want - g->kills : 0);
        gfx_text(s, 232, fh - 138, 16, "NEXT", COL_DIM | 0xFF000000u);
        gfx_text(s, 306, fh - 142, 22, n, COL_WHITE);
    }
    gfx_text(s, 60, fh - 138, 16, "SCORE", COL_DIM | 0xFF000000u);
    number(n, g->score);
    gfx_text(s, 60, fh - 108, 48, n, COL_AMBER);
    /* bottom right: energy cells or reload */
    const float right = fw - 360;
    panel(s, right, fh - 200, 320, 164);
    if (g->reload_at) {
        gfx_text(s, right + 160 - gfx_text_width("RELOAD", 36) / 2, fh - 164, 36, "RELOAD", COL_AMBER);
        const float end = right + 24 + (float)bar;
        const pt back[] = { { right + 24, fh - 100 }, { right + 296, fh - 100 }, { right + 296, fh - 72 }, { right + 24, fh - 72 } };
        const pt part[] = { back[0], { end, fh - 100 }, { end, fh - 72 }, back[3] };
        gfx_poly(s, back, 4, COL_EMPTY, COL_EMPTY);
        if (bar) gfx_poly(s, part, 4, COL_AMBER, COL_AMBER);
    } else {
        const uint32_t col = g->ammo > 2 ? arm->colour : COL_RED;       /* red: nearly empty */
        gfx_text(s, right + 24, fh - 170, 20, "ENERGY", COL_WHITE);
        number(n, (unsigned)g->ammo);
        gfx_text(s, right + 296 - gfx_text_width(n, 54), fh - 180, 54, n, col);
        const float pitch = 280.0f / (float)arm->mag, wide = pitch * .69f, lean = wide / 4;
        for (int i = 0; i < arm->mag; i++) {         /* one slanted cell per shot */
            const float x = right + 24 + (float)i * pitch;
            const pt cell[] = { { x + lean, fh - 100 }, { x + wide, fh - 100 }, { x + wide - lean, fh - 64 }, { x, fh - 64 } };
            const uint32_t c = i < g->ammo ? col : COL_EMPTY;
            gfx_poly(s, cell, 4, c, c);
        }
    }
    if (g->tag & TAG_SHOWN) {                        /* Lab: which variant is running, for recordings */
        const char *t = (g->tag & TAG_LATE) ? ((g->tag & TAG_PLANE) ? "LAB 38 40" : "LAB 38")
                                             : ((g->tag & TAG_PLANE) ? "LAB 40" : "LAB");
        panel(s, fw - 286, 36, 250, 58);
        gfx_text(s, fw - 260, 53, 24, t, COL_AMBER);
    }
    if (banner) {
        panel(s, fw / 2 - 210, 140, 420, 96);
        gfx_text(s, fw / 2 - gfx_text_width("NEW WEAPON", 26) / 2, 154, 26, "NEW WEAPON", COL_WHITE);
        gfx_text(s, fw / 2 - gfx_text_width(arm->name, 34) / 2, 192, 34, arm->name, arm->colour);
    }
}
