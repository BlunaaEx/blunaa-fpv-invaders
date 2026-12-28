// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: blending, the shapes, clipping, lettering and the drawn pictures. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "art.h"

#define N 64
static uint32_t buf[N * N + 2];                 /* one guard word on each side */
static const surface S = { buf + 1, N, N, NULL };
static uint32_t at(int x, int y) { return S.px[y * N + x]; }
static void clear(void) { memset(buf, 0, sizeof buf); buf[0] = buf[N * N + 1] = 0x12345678u; }
static void guards(void) { assert(buf[0] == 0x12345678u && buf[N * N + 1] == 0x12345678u); }
static int painted(surface s) {
    int n = 0;
    for (int i = 0; i < s.w * s.h; i++) n += (s.px[i] >> 24) != 0;
    return n;
}

/* The coarse copy: each pixel is exactly one of the source's; blending and clipping as usual. */
static void test_coarse(void) {
    static uint32_t art_px[4] = { 0xFFFF0000u, 0xFF00FF00u, 0x80FFFFFFu, 0 };
    const surface src = { art_px, 2, 2, NULL };
    clear();
    gfx_sprite_coarse(S, src, 0, 0, N, N, 0);
    assert(at(0, 0) == art_px[0] && at(31, 31) == art_px[0] && at(32, 0) == art_px[1] && at(63, 31) == art_px[1]);
    assert(at(0, 32) == art_px[2] && !at(40, 40));
    clear();
    gfx_sprite_coarse(S, src, -200, -200, 400, 400, 0);      /* hangs over every edge */
    guards();
    assert(at(0, 0) == 0 && painted(S) == 0);                /* the clear quarter covers the view */
    clear();
    gfx_sprite_coarse(S, src, -20, -20, 100, 100, 255);      /* flash: white, alpha kept */
    guards();
    assert(at(0, 0) == 0xFFFFFFFFu);
    clear();
    gfx_sprite_coarse(S, src, 0, 0, .5f, 4, 0);              /* too small: nothing */
    assert(painted(S) == 0);
}

int main(void) {
    test_coarse();
    uint32_t d = 0;
    gfx_blend(&d, 0x80FF0000u, 255);
    assert(d == 0x80FF0000u);                   /* onto nothing: unchanged */
    gfx_blend(&d, 0xFF00FF00u, 255);
    assert(d == 0xFF00FF00u);                   /* opaque replaces */
    gfx_blend(&d, 0x80000000u, 255);
    assert(d >> 24 == 255 && (d >> 8 & 255) > 120 && (d >> 8 & 255) < 135);
    d = 5;
    gfx_blend(&d, 0xFFFFFFFFu, 0);
    assert(d == 5);

    clear();
    gfx_ellipse(S, 32, 32, 10, 10, 0xFFFF0000u, 0xFF0000FFu);
    assert((at(32, 24) >> 16 & 255) > 200 && (at(32, 40) & 255) > 200 && !at(32, 50));   /* gradient */
    gfx_ellipse(S, 32, 32, 0, 10, 0xFFFFFFFFu, 0xFFFFFFFFu);
    const pt tri[] = { { 4, 4 }, { 60, 4 }, { 4, 60 } };
    clear();
    gfx_poly(S, tri, 3, 0xFF00FF00u, 0xFF00FF00u);
    assert(at(10, 10) == 0xFF00FF00u && !at(60, 60) && at(32, 31) >> 24 > 0 && at(32, 31) >> 24 < 255);
    clear();
    gfx_line(S, (pt){ 10, 32 }, (pt){ 54, 32 }, 6, 1, 0xFFFFFFFFu);
    assert(at(12, 27) && !at(52, 27) && at(52, 31));                                     /* tapered */
    gfx_line(S, (pt){ 5, 5 }, (pt){ 5, 5 }, 2, 2, 0xFFFFFFFFu);
    assert(at(5, 5));
    clear();
    gfx_arc(S, 32, 32, 20, 4, 0, .25f, 0xFFFFFFFFu);                                     /* right to bottom */
    assert(at(46, 46) && !at(18, 18) && !at(32, 32));
    clear();
    gfx_glow(S, 32, 32, 20, 0xFFFFFFFFu);
    assert(at(32, 32) >> 24 > 240 && at(32, 46) >> 24 < 100 && !at(32, 55));
    gfx_glow(S, 32, 32, 0, 0xFFFFFFFFu);

    uint32_t four[4] = { 0xFFFF0000u, 0, 0, 0 };
    const surface F = { four, 2, 2, NULL };
    clear();
    gfx_sprite(S, F, 0, 0, 64, 64, 0);
    assert((at(10, 10) & 0xFFFFFFu) == 0xFF0000u && !at(50, 50));                        /* no dark fringe */
    assert(at(31, 8) >> 24 > 0 && at(31, 8) >> 24 < 255 && (at(31, 8) & 0xFFFFFFu) == 0xFF0000u);
    clear();
    gfx_sprite(S, F, 0, 0, 64, 64, 255);
    assert((at(10, 10) & 0xFFFFFFu) == 0xFFFFFFu);                                       /* hit flash */
    gfx_sprite(S, F, 0, 0, .5f, 64, 0);

    /* unscaled copy, and the tiles that were painted are recorded */
    static uint32_t big1[128 * 128];
    static uint8_t tiles[16];
    const surface T = { big1, 128, 128, tiles };
    gfx_sprite(T, F, 70, 40, 2, 2, 0);
    assert(big1[40 * 128 + 70] == 0xFFFF0000u && !big1[41 * 128 + 71]);
    gfx_sprite(T, F, 70, 40, 2, 2, 255);
    assert(big1[40 * 128 + 70] == 0xFFFFFFFFu);
    for (int i = 0; i < 16; i++) assert(tiles[i] == (i == 4 + 2));
    gfx_sprite(T, F, -1, -1, 2, 2, 0);
    gfx_sprite(T, F, 127, 127, 2, 2, 0);

    /* everything far outside or larger than the picture stays inside the buffer */
    clear();
    const pt big[] = { { -500, -500 }, { 500, -500 }, { 0, 500 } };
    gfx_poly(S, big, 3, 0xFFFFFFFFu, 0xFF000000u);
    gfx_ellipse(S, -5, 70, 40, 40, 0xFFFFFFFFu, 0xFFFFFFFFu);
    gfx_line(S, (pt){ -100, -100 }, (pt){ 200, 200 }, 9, 9, 0xFFFFFFFFu);
    gfx_arc(S, 64, 0, 50, 9, 0, 1, 0xFFFFFFFFu);
    gfx_glow(S, 0, 0, 500, 0x80FFFFFFu);
    gfx_sprite(S, F, -300, -300, 900, 900, 0);
    gfx_text(S, -10, 55, 40, "AZ09", 0xFFFFFFFFu);
    gfx_ellipse(S, 900, 900, 5, 5, 0xFFFFFFFFu, 0xFFFFFFFFu);
    guards();

    /* every letter and digit has strokes, others none */
    for (const char *c = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"; *c; c++) {
        const char one[2] = { *c, 0 };
        clear();
        gfx_text(S, 16, 8, 48, one, 0xFFFFFFFFu);
        assert(painted(S) > 50);
    }
    clear();
    gfx_text(S, 0, 0, 30, " -a", 0xFFFFFFFFu);
    assert(painted(S) == 0);
    assert(gfx_text_width("", 30) == 0 && gfx_text_width("AB", 30) == 50);

    /* the pictures: every frame is drawn, frames differ, the corners stay clear */
    art_prepare();
    art_prepare();
    for (int k = 0; k < ART_KINDS; k++)
        for (int f = 0; f < ART_FRAMES; f++) {
            const surface a = art_alien(k, f);
            assert(painted(a) > ART_ALIEN * ART_ALIEN / 6 && !a.px[0] && !a.px[ART_ALIEN * ART_ALIEN - 1]);
            assert(memcmp(a.px, art_alien(k, (f + 1) % ART_FRAMES).px, ART_ALIEN * ART_ALIEN * 4));
    for (int k = 0; k < ART_KINDS; k++) {                   /* the turned views */
        const size_t len = ART_ALIEN * ART_ALIEN * 4;
        assert(art_view(k, ART_FRONT, 3).px == art_alien(k, 3).px);
        for (int f = 0; f < ART_FRAMES; f++) {
            const surface l = art_view(k, ART_LEFT, f), r = art_view(k, ART_RIGHT, f);
            assert(painted(l) > 8000 && painted(r) > 8000);
            assert(memcmp(l.px, r.px, len) && memcmp(l.px, art_alien(k, f).px, len));
        }
    }
    /* the face really moves: the middle of the eyes' brightest pixels goes left and right */
    for (int k = 0; k < ART_KINDS; k++) {
        float mid[3];
        for (int view = ART_FRONT; view <= ART_RIGHT; view++) {
            const surface a = art_view(k, view, 0);
            double sum = 0, n = 0;
            for (int y = 0; y < a.h; y++)
                for (int x = 0; x < a.w; x++) {
                    const uint32_t q = a.px[y * a.w + x];
                    if (q >> 24 == 255 && (q >> 8 & 255) > 235 && (q >> 16 & 255) > 200) sum += x, n++;
                }
            assert(n > 0);
            mid[view] = (float)(sum / n);
        }
        assert(mid[ART_LEFT] < mid[ART_FRONT] - 8 && mid[ART_RIGHT] > mid[ART_FRONT] + 8);
    }
        }
    for (int i = 0; i < ART_GUNS; i++) {
        const surface g = art_gun(i);
        assert(painted(g) > ART_GUN_W * ART_GUN_H / 5 && !g.px[0] && g.px[300 * ART_GUN_W + ART_GUN_W / 2] >> 24 == 255);
        assert(!i || memcmp(g.px, art_gun(i - 1).px, ART_GUN_W * ART_GUN_H * 4));
    }
    puts("drawing: blend, shapes, clipping, lettering, sprites and art ok");
    return 0;
}
