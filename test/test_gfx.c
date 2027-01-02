// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: blending, the shapes, clipping, lettering and the drawn pictures. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "art.h"

#define N 64
static uint32_t buf[N * N + 2]; /* one guard word on each side */
static const surface S = { buf + 1, N, N, NULL };
static uint32_t at(int x, int y) { return S.px[y * N + x]; }
static void clear(void) {
    memset(buf, 0, sizeof buf);
    buf[0] = buf[N * N + 1] = 0x12345678u;
}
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
    assert(at(0, 0) == art_px[0] && at(31, 31) == art_px[0] && at(32, 0) == art_px[1] &&
           at(63, 31) == art_px[1]);
    assert(at(0, 32) == art_px[2] && !at(40, 40));
    clear();
    gfx_sprite_coarse(S, src, -200, -200, 400, 400, 0); /* hangs over every edge */
    guards();
    assert(at(0, 0) == 0 && painted(S) == 0); /* the clear quarter covers the view */
    clear();
    gfx_sprite_coarse(S, src, -20, -20, 100, 100, 255); /* flash: white, alpha kept */
    guards();
    assert(at(0, 0) == 0xFFFFFFFFu);
    clear();
    gfx_sprite_coarse(S, src, 0, 0, .5f, 4, 0); /* too small: nothing */
    assert(painted(S) == 0);
}

/* An arc is drawn in pieces; it has to look as if every pixel of the picture had been asked, and only the tiles along
 * it may be marked. */
static void test_arc(void) {
    enum { SIDE = 512, COLS = SIDE / GFX_TILE };
    static uint32_t px[SIDE * SIDE];
    static uint8_t dirty[COLS * COLS];
    const surface s = { px, SIDE, SIDE, dirty };
    unsigned seed = 5;
    for (int n = 0; n < 60; n++) {
        float v[6];
        for (int i = 0; i < 6; i++) {
            seed = seed * 1103515245u + 12345u;
            v[i] = (float)(seed >> 16 & 0x7FFF) / 32768;
        }
        const float cx = 600 * v[0] - 40, cy = 600 * v[1] - 40, r = 5 + 295 * v[2], thick = 1 + 8 * v[3];
        const float a0 = 2 * v[4] - 1, a1 = n % 5 ? a0 + .01f + .98f * v[5] : a0 + 1;
        memset(px, 0, sizeof px);
        memset(dirty, 0, sizeof dirty);
        gfx_arc(s, cx, cy, r, thick, a0, a1, 0x80FFFFFFu);
        int off = 0;
        for (int y = 0; y < SIDE; y++)
            for (int x = 0; x < SIDE; x++) {
                const float dx = (float)x + .5f - cx, dy = (float)y + .5f - cy;
                const float beside = fabsf(sqrtf(dx * dx + dy * dy) - r) - thick / 2;
                float turn = atan2f(dy, dx) / 6.2831853f - a0;
                turn -= floorf(turn);
                const float cover = turn > a1 - a0 ? 0 : fminf(fmaxf(.5f - beside, 0), 1);
                const int want = (int)(128 * cover), is = (int)(px[y * SIDE + x] >> 24);
                off += abs(is - want) > 2;
                if (is) assert(dirty[y / GFX_TILE * COLS + x / GFX_TILE]);
            }
        assert(off == 0);
        int marked = 0;
        for (int i = 0; i < COLS * COLS; i++) marked += dirty[i];
        assert((float)marked <= 12 + 4 * (a1 - a0) * 6.3f * r / GFX_TILE);
    }
    gfx_arc(s, 100, 100, 50, 4, .5f, .5f, 0xFFFFFFFFu); /* nothing */
}

/* Turned: upright it is the plain copy, by a quarter turn its lower end is on the right. */
static void test_turned(void) {
    static uint32_t block[8 * 8], plain_px[N * N];
    for (int y = 5; y < 8; y++) /* below the middle, half seen through */
        for (int x = 3; x < 5; x++) block[y * 8 + x] = 0x80FF0000u;
    const surface src = { block, 8, 8, NULL }, plain = { plain_px, N, N, NULL };
    for (int coarse = 0; coarse < 2; coarse++) {
        clear();
        memset(plain_px, 0, sizeof plain_px);
        gfx_sprite_turned(S, src, 30, 26, 40, 40, 0, 0, coarse);
        (coarse ? gfx_sprite_coarse : gfx_sprite)(plain, src, 10, 6, 40, 40, 0);
        long off = 0;
        for (int i = 0; i < N * N; i++) off += labs((long)(S.px[i] >> 24) - (long)(plain_px[i] >> 24));
        assert(painted(S) > 100 && off < 64 * 40); /* the edge of the block by less than a pixel */
    }
    clear();
    gfx_sprite_turned(S, src, 32, 32, 48, 48, 1.5707963f, 0, false); /* the drone's right side is down */
    assert(at(48, 32) == 0x80FF0000u && !at(32, 48) && !at(16, 32) && !at(32, 16));
    clear();
    gfx_sprite_turned(S, src, 32, 32, 48, 48, -1.5707963f, 255, true); /* flash: white, alpha kept */
    assert(at(16, 32) == 0x80FFFFFFu && !at(48, 32));
    /* a shadow: darkest in the middle, wider than high, turned with the ground */
    clear();
    gfx_shadow(S, 32, 32, 24, 7, 0, 150);
    assert(at(32, 32) == 150u << 24 && at(52, 32) >> 24 > 0 && at(52, 32) >> 24 < 150 && !at(32, 42));
    clear();
    gfx_shadow(S, 32, 32, 24, 7, 1.5707963f, 150);
    assert(at(32, 52) >> 24 > 0 && !at(42, 32));
    /* hanging over the edges, far outside, too small */
    clear();
    for (int i = 0; i < 120; i++) {
        const float lean = (float)i * .33f;
        gfx_sprite_turned(S, src, -200 + (float)i * 4, 250 - (float)i * 3, 300, 200, lean, 0, i & 1);
        gfx_shadow(S, -90 + (float)i * 2, 160 - (float)i * 2, 100, 40, lean, 255);
    }
    guards();
    assert(painted(S) > 0);
    clear();
    gfx_sprite_turned(S, src, 32, 32, .5f, 40, 1, 0, false);
    gfx_sprite_turned(S, (surface){ 0 }, 32, 32, 40, 40, 1, 0, false);
    gfx_shadow(S, 32, 32, .5f, 40, 1, 255);
    gfx_shadow(S, 900, 900, 40, 40, 1, 255);
    assert(painted(S) == 0);
}

/* A monster in the light of the video: every colour times its share, the soles fading into the ground. */
static void test_lit(void) {
    const uint8_t plain[3] = { 16, 16, 16 }, dusk[3] = { 12, 10, 8 }, sun[3] = { 18, 18, 18 };
    const surface art = art_view(1, ART_FRONT, 0);
    assert(art_lit(1, ART_FRONT, 0, plain, 0).px == art.px); /* nothing to do: the same picture */
    const surface dim = art_lit(1, ART_FRONT, 0, dusk, 0);
    const surface bright = art_lit(1, ART_FRONT, 0, sun, 0);
    for (int i = 0; i < ART_SIDE * ART_SIDE; i++) {
        const uint32_t a = art.px[i], b = dim.px[i], c = bright.px[i];
        assert(a >> 24 == b >> 24 && a >> 24 == c >> 24);
        if (!(a >> 24)) continue;
        for (int k = 0; k < 3; k++) {
            const uint32_t v = a >> (8 * k) & 255, up = v * 18 / 16;
            assert((b >> (8 * k) & 255) == v * dusk[k] / 16 && (c >> (8 * k) & 255) == (up > 255 ? 255 : up));
        }
    }
    assert(art_lit(1, ART_FRONT, 0, dusk, 0).px == dim.px); /* kept */
    /* the soles: gone at the lowest row, whole above the fading rows, thinner and thinner between */
    const int feet = 200;
    const surface soft = art_lit(1, ART_FRONT, 0, plain, feet);
    unsigned long before = 0, after = 0, low = 0, low_after = 0;
    for (int y = 0; y < ART_SIDE; y++)
        for (int x = 0; x < ART_SIDE; x++) {
            const unsigned a = art.px[y * ART_SIDE + x] >> 24, b = soft.px[y * ART_SIDE + x] >> 24;
            assert(b <= a);
            if (y < feet - ART_FADE - 4) before += a, after += b;
            if (y >= feet) low += a, low_after += b;
        }
    assert(before == after && low > 0 && low_after < low / 3);
    /* five others later it is made again, and is the same */
    static uint32_t copy[ART_SIDE * ART_SIDE];
    memcpy(copy, soft.px, sizeof copy);
    for (int i = 0; i < 5; i++) art_lit(i, ART_LEFT_SIDE, 1, dusk, 0);
    assert(!memcmp(copy, art_lit(1, ART_FRONT, 0, plain, feet).px, sizeof copy));
}

int main(void) {
    test_lit();
    test_coarse();
    test_turned();
    test_arc();
    uint32_t d = 0;
    gfx_blend(&d, 0x80FF0000u, 255);
    assert(d == 0x80FF0000u); /* onto nothing: unchanged */
    gfx_blend(&d, 0xFF00FF00u, 255);
    assert(d == 0xFF00FF00u); /* opaque replaces */
    gfx_blend(&d, 0x80000000u, 255);
    assert(d >> 24 == 255 && (d >> 8 & 255) > 120 && (d >> 8 & 255) < 135);
    d = 5;
    gfx_blend(&d, 0xFFFFFFFFu, 0);
    assert(d == 5);

    clear();
    gfx_ellipse(S, 32, 32, 10, 10, 0xFFFF0000u, 0xFF0000FFu);
    assert((at(32, 24) >> 16 & 255) > 200 && (at(32, 40) & 255) > 200 && !at(32, 50)); /* gradient */
    gfx_ellipse(S, 32, 32, 0, 10, 0xFFFFFFFFu, 0xFFFFFFFFu);
    const pt tri[] = { { 4, 4 }, { 60, 4 }, { 4, 60 } };
    clear();
    gfx_poly(S, tri, 3, 0xFF00FF00u, 0xFF00FF00u);
    assert(at(10, 10) == 0xFF00FF00u && !at(60, 60) && at(32, 31) >> 24 > 0 && at(32, 31) >> 24 < 255);
    clear();
    gfx_line(S, (pt){ 10, 32 }, (pt){ 54, 32 }, 6, 1, 0xFFFFFFFFu);
    assert(at(12, 27) && !at(52, 27) && at(52, 31)); /* tapered */
    gfx_line(S, (pt){ 5, 5 }, (pt){ 5, 5 }, 2, 2, 0xFFFFFFFFu);
    assert(at(5, 5));
    clear();
    gfx_arc(S, 32, 32, 20, 4, 0, .25f, 0xFFFFFFFFu); /* right to bottom */
    assert(at(46, 46) && !at(18, 18) && !at(32, 32));
    clear();
    gfx_glow(S, 32, 32, 20, 0xFFFFFFFFu);
    assert(at(32, 32) >> 24 > 240 && at(32, 46) >> 24 < 100 && !at(32, 55));
    gfx_glow(S, 32, 32, 0, 0xFFFFFFFFu);

    uint32_t four[4] = { 0xFFFF0000u, 0, 0, 0 };
    const surface F = { four, 2, 2, NULL };
    clear();
    gfx_sprite(S, F, 0, 0, 64, 64, 0);
    assert((at(10, 10) & 0xFFFFFFu) == 0xFF0000u && !at(50, 50)); /* no dark fringe */
    assert(at(31, 8) >> 24 > 0 && at(31, 8) >> 24 < 255 && (at(31, 8) & 0xFFFFFFu) == 0xFF0000u);
    clear();
    gfx_sprite(S, F, 0, 0, 64, 64, 255);
    assert((at(10, 10) & 0xFFFFFFu) == 0xFFFFFFu); /* hit flash */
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

    /* every packed picture unpacks */
    art_prepare();
    art_prepare();
    for (int n = 0; n < PK_IMAGE_N; n++) {
        int x, y;
        const surface p = art_picture(n, &x, &y);
        assert(p.px && p.w > 0 && p.h > 0);
    }
    assert(!art_picture(-1, NULL, NULL).px && !art_picture(PK_IMAGE_N, NULL, NULL).px);
    /* monsters: every frame of every view is drawn, the corners stay clear, they walk and turn */
    const size_t len = (size_t)ART_SIDE * ART_SIDE * 4;
    static uint32_t keep[ART_SIDE * ART_SIDE], cells[PK_GRID * PK_GRID];
    for (int k = 0; k < ART_KINDS; k++) {
        for (int v = ART_FRONT; v <= ART_RIGHT_SIDE; v++)
            for (int f = 0; f < ART_FRAMES; f++) {
                const surface a = art_view(k, v, f);
                assert(painted(a) > 3000 && !a.px[0] && !a.px[ART_SIDE * ART_SIDE - 1]);
                art_cells(k, v, f, cells);
                int n = 0;
                for (int i = 0; i < PK_GRID * PK_GRID; i++) n += cells[i] != 0;
                assert(n > 100);
            }
        memcpy(keep, art_view(k, ART_FRONT, 0).px, len);
        assert(memcmp(keep, art_view(k, ART_LEFT, 0).px, len) &&
               memcmp(keep, art_view(k, ART_RIGHT, 0).px, len));
        assert(memcmp(art_view(k, ART_LEFT, 0).px, art_view(k, ART_RIGHT, 0).px, len));
        assert(memcmp(keep, art_view(k, ART_FRONT, 6).px, len)); /* attacking looks different */
    }
    /* cubes: a lit upper edge, a shadow to the right; the spectre is half seen through */
    const surface ghost = art_view(7, ART_FRONT, 0);
    for (int i = 0; i < ART_SIDE * ART_SIDE; i++) assert(!(ghost.px[i] >> 24) || ghost.px[i] >> 24 == 0x6E);
    /* kept pictures are not built twice; when the room is full the oldest makes way */
    const surface first = art_view(0, ART_FRONT, 0);
    const unsigned built = art_builds();
    assert(art_view(0, ART_FRONT, 0).px == first.px && art_builds() == built);
    for (int i = 0; i < ART_CACHE; i++) art_view(1 + i / 8, ART_FRONT, i % 8);
    art_view(0, ART_FRONT, 0);
    assert(art_builds() > built);
    art_worst_us();
    assert(art_worst_us() == 0);
    /* guns: all have a resting picture, they stand on the bottom edge */
    for (int i = 0; i < PK_GUNS; i++) {
        int x, y;
        const surface g = art_gun(i, ART_IDLE, 0, &x, &y);
        assert(g.px && painted(g) > 200 && y + g.h <= 2 && x < 0 && x + g.w > 0);
        for (int group = ART_FIRE; group <= ART_PUMP; group++)
            assert(!art_gun(i, group, 7, &x, &y).px == !PK_GUN[i].n[group]);
    }
    puts("drawing: blend, shapes, clipping, lettering, sprites and art ok");
    return 0;
}
