// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: synthetic marker pictures through search, game and renderer. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "marker.h"

static int look(const uint8_t *img, ar_tag *out) {
    static uint8_t half[G_HALF_STRIDE * G_HALF_H];
    const int want[G_MARKERS] = { 0, 1, 2, 3 };
    int hw, hh;
    half_picture(img, W, H, half, &hw, &hh);
    const ar_img small = { half, hw, hh, G_HALF_STRIDE }, full = { img, W, H, W };
    return ar_tags_search(&small, &full, want, G_MARKERS, out, G_MARKERS);
}

/* half_picture: 2x2 average, and a source too large for the buffer is cut, not overrun */
static void test_half(void) {
    static uint8_t half[G_HALF_STRIDE * G_HALF_H];
    uint8_t tiny[4 * 4] = { 0, 4, 100, 100, 8, 12, 100, 100, 1, 1, 255, 255, 1, 1, 255, 255 };
    int hw, hh;
    half_picture(tiny, 4, 4, half, &hw, &hh);
    assert(hw == 2 && hh == 2 && half[0] == 6 && half[1] == 100);
    assert(half[G_HALF_STRIDE] == 1 && half[G_HALF_STRIDE + 1] == 255);
    uint8_t *big = calloc(1280, 720);
    half_picture(big, 1280, 720, half, &hw, &hh);
    assert(hw == G_HALF_STRIDE && hh == G_HALF_H);
    free(big);
}

static ar_tag square(int id, float cx, float cy, float s) {
    return (ar_tag){ .id = id, .u = { cx - s / 2, cx + s / 2, cx + s / 2, cx - s / 2 },
                     .v = { cy - s / 2, cy - s / 2, cy + s / 2, cy + s / 2 } };
}

/* unknown ids are ignored; of two monsters under the crosshair the larger one is the target;
 * looking away resets the aim time */
static void test_target(void) {
    game g;
    game_init(&g);
    ar_tag bad[2] = { square(-1, 360, 270, 80), square(G_MARKERS, 360, 270, 80) };
    game_step(&g, 1000, bad, 2, 2.0f, 1440, 1080);
    for (int i = 0; i < G_MARKERS; i++) assert(!g.m[i].placed);
    ar_tag two[2] = { square(0, 360, 270, 60), square(1, 360, 270, 120) };
    game_step(&g, 2000, two, 2, 2.0f, 1440, 1080);
    assert(g.target == 1);
    ar_tag away = square(1, 50, 50, 60);
    game_step(&g, 2000 + G_AIM_US - 1, &away, 1, 2.0f, 1440, 1080);
    assert(g.target == 0 && g.m[1].hp == G_HP && g.m[0].hp == G_HP);
}

static void test_testcard(void) {
    static uint32_t px[640 * 360];
    game_draw_testcard(px, 640, 360);
    assert(px[0] == 0xFFC2255Cu && px[640 * 360 - 1] == 0xFFC2255Cu);
    assert(px[30 * 640 + 30] == 0xFF101418u && px[180 * 640 + 320] == 0xFFFFD43Bu);
}

int main(void) {
    test_testcard();
    test_half();
    test_target();
    uint8_t *img = malloc(W * H);
    ar_tag t[G_MARKERS];
    int checked = 0;
    for (int id = 0; id < 4; id++)
        for (int size = 40; size <= 200; size += 40)
            for (int turn = 0; turn < 6; turn++) {
                memset(img, 110, W * H);
                marker(img, id, 360, 270, (float)size, (float)turn * 1.05f);
                int n = look(img, t);
                if (n != 1 || t[0].id != id) { printf("FAIL id %d size %d turn %d: n=%d\n", id, size, turn, n); return 1; }
                float x = 0, y = 0;
                for (int c = 0; c < 4; c++) x += t[0].u[c] / 4, y += t[0].v[c] / 4;
                assert(fabsf(x - 360) < 1.5f && fabsf(y - 270) < 1.5f);
                checked++;
            }
    printf("markers: %d pictures read correctly\n", checked);
    memset(img, 110, W * H);
    assert(look(img, t) == 0);
    for (int i = 0; i < W * H; i++) img[i] = (uint8_t)(rand() & 255);
    assert(look(img, t) == 0);
    puts("markers: none found in empty and noise pictures");

    game g;
    game_init(&g);
    memset(img, 110, W * H);
    marker(img, 2, 360, 270, 80, 0);
    assert(look(img, t) == 1);
    uint64_t now = 1000000;
    for (int i = 0; i < 40; i++, now += 33000) game_step(&g, now, t, 1, 2.0f, 1440, 1080);
    assert(g.kills == 1 && g.m[2].hp == 0);
    now += G_RESPAWN_US;
    game_step(&g, now, t, 1, 2.0f, 1440, 1080);
    assert(g.m[2].hp == G_HP);
    uint32_t *px = malloc(1440 * 1080 * 4);
    game_draw(&g, now, px, 1440, 1080);
    FILE *f = fopen("frame.ppm", "wb");
    fprintf(f, "P6 1440 1080 255\n");
    for (int i = 0; i < 1440 * 1080; i++) {
        unsigned char c[3] = { px[i] >> 16, px[i] >> 8, px[i] };
        if (!(px[i] >> 24)) c[0] = c[1] = c[2] = 110;
        fwrite(c, 1, 3, f);
    }
    fclose(f);
    game_step(&g, now + G_HOLD_US + 1, t, 0, 2.0f, 1440, 1080);
    assert(g.target == -1);
    /* monsters partly off the card must not write outside it */
    g.m[0] = (g_monster){ .x = -50, .y = 1100, .size = 900, .seen = now, .hp = 3, .placed = true };
    g.m[1] = (g_monster){ .x = 1460, .y = -20, .size = 900, .seen = now, .hp = 3, .placed = true };
    g.kills = 4294967295u;
    game_draw(&g, now, px, 1440, 1080);
    puts("game: aim, shot, respawn, loss and clipping ok");
    free(px), free(img);
    return 0;
}
