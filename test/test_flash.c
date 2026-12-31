// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host test: how much of the picture flashes, for people who are sensitive to it.
 * A flash is a pair of opposing changes: of the relative luminance by a tenth or more with the darker
 * end below .8, or to and from a saturated red. More than three a second are too many where they cover
 * - a fifth of the screen: Xbox Accessibility Guideline 118. Kept in any case.
 * - a quarter of any 10 degree field of view: WCAG 2.2, "general flash and red flash thresholds".
 *   Fast guns are beyond that; with "Fewer flashes" it is kept.
 */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "render.h"

#define W    1440
#define H    1080
#define SKIP 5 /* every 5th pixel each way is looked at */
#define CW   (W / SKIP)
#define CH   (H / SKIP)
#define N    (CW * CH)
#define STEP 16667u
/* 10 degrees wide in Goggles 3 (44 degrees across the diagonal of 1920x1080), in WCAG's shape of 341x256 */
#define FIELD_W (500 / SKIP)
#define FIELD_H (375 / SKIP)

static uint32_t card[W * H];
static float linear[256];

/* one measure of every pixel looked at: its lowest and highest value since the last turn */
typedef struct {
    float lo[N], hi[N];
    unsigned char way[N]; /* 1 up, 2 down, 0 neither yet */
    unsigned char turns[N];
} measure;
/* over a dark and over a bright video picture */
static const int GREY[] = { 40, 200 };
#define GREYS 2
static measure light[GREYS], red[GREYS];

static void take(measure *m, int k, float v, float by, float below) {
    if (v > m->hi[k]) m->hi[k] = v;
    if (v < m->lo[k]) m->lo[k] = v;
    if (m->way[k] != 1 && v - m->lo[k] >= by && m->lo[k] < below) {
        m->way[k] = 1;
        m->hi[k] = v;
        m->turns[k]++;
    } else if (m->way[k] != 2 && m->hi[k] - v >= by && v < below) {
        m->way[k] = 2;
        m->lo[k] = v;
        m->turns[k]++;
    }
}

/* the card over video picture v */
static void look(int v, bool first) {
    for (int k = 0; k < N; k++) {
        const uint32_t c = card[k / CW * SKIP * W + k % CW * SKIP];
        const int a = (int)(c >> 24), over = GREY[v] * (255 - a);
        const float r = linear[((int)(c >> 16 & 255) * a + over) / 255],
                    g = linear[((int)(c >> 8 & 255) * a + over) / 255],
                    b = linear[((int)(c & 255) * a + over) / 255];
        const float l = .2126f * r + .7152f * g + .0722f * b;
        /* how red, 0..320, counted only where it is saturated */
        const float s = r + g + b > 0 && r / (r + g + b) >= .8f ? fmaxf((r - g - b) * 320, 0) : 0;
        if (first) {
            light[v].lo[k] = light[v].hi[k] = l;
            red[v].lo[k] = red[v].hi[k] = s;
        }
        take(&light[v], k, l, .1f, .8f);
        take(&red[v], k, s, 20, 1000);
    }
}

/* the share in % of the card and of the worst field in which more than three flashes a second were */
static void result(int v, float *whole, float *worst) {
    static int sum[CH + 1][CW + 1];
    int all = 0, most = 0;
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            const int bad = light[v].turns[y * CW + x] > 6 || red[v].turns[y * CW + x] > 6;
            all += bad;
            sum[y + 1][x + 1] = bad + sum[y][x + 1] + sum[y + 1][x] - sum[y][x];
        }
    for (int y = 0; y + FIELD_H <= CH; y++)
        for (int x = 0; x + FIELD_W <= CW; x++) {
            const int in =
                sum[y + FIELD_H][x + FIELD_W] - sum[y][x + FIELD_W] - sum[y + FIELD_H][x] + sum[y][x];
            if (in > most) most = in;
        }
    *whole = 100.0f * (float)all / N;
    *worst = 100.0f * (float)most / (FIELD_W * FIELD_H);
}

/* one second of steady fire at a monster of this size; most: the highest shares so far */
static void fire_for_a_second(int weapon, float size, bool calm, float most[2]) {
    game g;
    game_init(&g, 1);
    g.next_spawn = G_NEVER;
    g.spawned = 1;
    g.calm = calm;
    g.weapon = weapon;
    g.ammo = G_ARMS[weapon].mag * 9; /* no reloading in between */
    g.a[0] = (g_monster){ .x = W / 2,
                          .y = H / 2,
                          .size = size,
                          .hp = 100000,
                          .max_hp = 100000,
                          .kind = 14,
                          .used = true,
                          .next_attack = G_NEVER };
    game_canvas_reset();
    memset(light, 0, sizeof light);
    memset(red, 0, sizeof red);
    uint64_t now = 5000000;
    for (int i = 0; i < 100; i++) {
        game_step(&g, now += STEP, W, H);
        game_draw(&g, now, card, W, H);
        for (int v = 0; v < GREYS && i >= 39; v++) look(v, i == 39);
    }
    assert(g.shots > 0);
    for (int v = 0; v < GREYS; v++) {
        float whole, worst;
        result(v, &whole, &worst);
        most[0] = fmaxf(most[0], whole);
        most[1] = fmaxf(most[1], worst);
    }
}

int main(void) {
    for (int i = 0; i < 256; i++) {
        const float v = (float)i / 255;
        linear[i] = v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f);
    }
    float most[2][2] = { { 0 } }; /* [calm][whole, worst field] */
    for (int calm = 0; calm < 2; calm++)
        for (int weapon = 0; weapon < G_WEAPONS; weapon++)
            for (int size = 300; size <= 540; size += 240)
                fire_for_a_second(weapon, (float)size, calm, most[calm]);
    printf("flash: more than 3 a second on up to %.1f %% of the picture, %.1f %% of a 10 degree field; "
           "fewer flashes: %.1f %%, %.1f %%\n",
           (double)most[0][0], (double)most[0][1], (double)most[1][0], (double)most[1][1]);
    assert(most[0][0] < 20);
    assert(most[0][1] > 25); /* or the setting would not be needed */
    assert(most[1][0] < 5 && most[1][1] < 22);
    return 0;
}
