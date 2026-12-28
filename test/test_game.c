// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: spawning, following the camera, aiming, ammunition and the renderer. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "card_write.h"
#include "art.h"
#include "game.h"
#include "render.h"

#define W 1440
#define H 1080
#define STEP 33000u


static int count(const game *g) {
    int n = 0;
    for (int i = 0; i < G_ALIENS; i++) n += g->a[i].used && !g->a[i].died;
    return n;
}

static void test_spawn(void) {
    game g;
    game_init(&g, 0);
    assert(g.ammo == G_MAG && g.target == -1 && g.rng == 1);
    game_init(&g, 7);
    uint64_t now = 1000000;
    game_step(&g, now, W, H);
    assert(count(&g) == 0);                                  /* a moment of peace first */
    for (int i = 0; i < 400; i++, now += STEP) {
        game_step(&g, now, W, H);
        assert(count(&g) <= G_LIVE);
    }
    assert(count(&g) == 1 && G_LIVE == 1 && g.spawned == 1 && g.shots == 0);
    for (int i = 0; i < G_ALIENS; i++) {
        const g_alien *a = &g.a[i];
        if (!a->used) continue;
        assert(a->x > 0 && a->x < W && a->y > 0 && a->y < H && a->size >= 0.14f * H && a->size <= 0.24f * H);
        assert(fabsf(a->x - W / 2) >= a->size || fabsf(a->y - H / 2) >= a->size);
    }
    /* the same seed gives the same game, another seed another one */
    game a, b;
    game_init(&a, 3), game_init(&b, 4);
    game_step(&a, 1, W, H), game_step(&b, 1, W, H);
    game_step(&a, G_SPAWN_US, W, H), game_step(&b, G_SPAWN_US, W, H);
    assert(a.a[0].used && b.a[0].used && (a.a[0].x != b.a[0].x || a.a[0].y != b.a[0].y));
}

static void one(game *g, float x, float y, float size) {
    game_init(g, 1);
    g->next_spawn = G_NEVER;
    g->a[0] = (g_alien){ .x = x, .y = y, .size = size, .hp = G_HP, .used = true };
}

static void test_move(void) {
    game g;
    one(&g, 720 + 100, 540, 120);
    game_move(&g, (motion){ 1, 0, 3, -2 }, 4, W, H);        /* shift, in tracker px */
    assert(g.a[0].x == 832 && g.a[0].y == 532 && g.a[0].size == 120);
    one(&g, 720 + 100, 540, 120);
    game_move(&g, (motion){ 0, 1, 0, 0 }, 4, W, H);         /* a quarter turn about the centre */
    assert(fabsf(g.a[0].x - 720) < .01f && fabsf(g.a[0].y - 640) < .01f);
    game_move(&g, (motion){ 2, 0, 0, 0 }, 4, W, H);         /* closer: farther out and bigger */
    assert(fabsf(g.a[0].y - 740) < .01f && fabsf(g.a[0].size - 240) < .01f);
    for (int i = 0; i < 9; i++) game_move(&g, (motion){ 2, 0, 0, 0 }, 4, W, H);
    assert(g.a[0].size == H);
    for (int i = 0; i < 9; i++) game_move(&g, (motion){ .25f, 0, 0, 0 }, 4, W, H);
    assert(g.a[0].size == 36);
}

static void test_away(void) {
    game g;
    one(&g, -100, 500, 100);
    uint64_t now = 1000;
    game_step(&g, now, W, H);
    game_step(&g, now + G_FORGET_US - 1, W, H);
    assert(g.a[0].used);                                     /* it waits outside the picture */
    g.a[0].x = 300;
    game_step(&g, now + G_FORGET_US, W, H);
    g.a[0].x = -100;
    game_step(&g, now + G_FORGET_US + 1, W, H);
    game_step(&g, now + 2 * G_FORGET_US, W, H);
    assert(g.a[0].used);                                     /* coming back restarted the clock */
    game_step(&g, now + 2 * G_FORGET_US + 1, W, H);
    assert(!g.a[0].used);
    one(&g, 9000, 500, 100);
    game_step(&g, now, W, H);
    assert(!g.a[0].used);                                    /* far too far */

    /* out of sight for a while: after a pause a new one takes its place */
    game_init(&g, 3);
    now = 1000000;
    for (int i = 0; i < 100; i++, now += STEP) game_step(&g, now, W, H);
    assert(count(&g) == 1 && g.spawned == 1);
    for (int i = 0; i < G_ALIENS; i++)
        if (g.a[i].used) g.a[i].x = -500;
    const uint64_t left = now;
    while (g.spawned == 1) {
        assert(count(&g) == 1 && now - left < G_AWAY_US + G_PAUSE_MAX_US + 2 * STEP);
        now += STEP;
        game_step(&g, now, W, H);
    }
    assert(now - left >= G_AWAY_US + G_PAUSE_MIN_US && count(&g) == 1);
}

/* after a kill there are a few seconds without a monster */
static void test_pause(void) {
    for (uint32_t seed = 1; seed < 9; seed++) {
        game g;
        game_init(&g, seed);
        uint64_t now = 1000000, gone = 0;
        while (g.kills < 1) {
            for (int i = 0; i < G_ALIENS; i++)          /* hold it under the crosshair */
                if (g.a[i].used && !g.a[i].died) g.a[i].x = W / 2, g.a[i].y = H / 2;
            now += STEP;
            game_step(&g, now, W, H);
            assert(now < 60000000u);
        }
        gone = now;
        while (g.spawned == 1) now += STEP, game_step(&g, now, W, H);
        assert(now - gone >= G_PAUSE_MIN_US && now - gone <= G_PAUSE_MAX_US + 2 * STEP);
    }
}

/* aliens are noted per remembered view and put back when it is recognised again */
static void test_places(void) {
    game g;
    one(&g, 820, 540, 120);
    const motion from = { 1, 0, 5, 0 };                      /* the view was taken 5 tracker px ago */
    game_place(&g, 2, 7, from, false, 4, W, H);
    assert(g.a[0].home[2].serial == 7 && fabsf(g.a[0].home[2].x - 800) < .01f && g.a[0].x == 820);
    game_move(&g, (motion){ 1, 0, 40, 3 }, 4, W, H);         /* drifted */
    game_place(&g, 2, 7, motion_still(), false, 4, W, H);    /* same view, not recognised again: nothing moves */
    assert(g.a[0].x == 980);
    game_place(&g, 2, 7, (motion){ 1, 0, -2, 1 }, true, 4, W, H);
    assert(fabsf(g.a[0].x - 792) < .01f && fabsf(g.a[0].y - 544) < .01f && fabsf(g.a[0].size - 120) < .01f);
    game_place(&g, 2, 8, motion_still(), true, 4, W, H);     /* the slot holds another view now */
    assert(g.a[0].home[2].serial == 8 && fabsf(g.a[0].x - 792) < .01f);
    game_place(&g, -1, 9, motion_still(), true, 4, W, H);
    game_place(&g, T_PLACES, 9, motion_still(), true, 4, W, H);
    /* a lens setting is undone on the way */
    one(&g, 1200, 800, 120);
    g.k1 = 0.1f;
    game_place(&g, 0, 1, from, false, 4, W, H);
    game_place(&g, 0, 1, from, true, 4, W, H);
    assert(fabsf(g.a[0].x - 1200) < .5f && fabsf(g.a[0].y - 800) < .5f);
}

/* the lead shifts what is shown and aimed at, not where the alien is */
static void test_lead(void) {
    game g;
    one(&g, 920, 540, 150);
    g.lead = (motion){ 1, 0, -200, 0 }, g.led = true;
    float x, y;
    game_shown(&g, &g.a[0], W, H, &x, &y);
    assert(fabsf(x - 720) < .01f && fabsf(y - 540) < .01f);
    game_step(&g, 1000000, W, H);
    assert(g.target == 0 && g.a[0].x == 920);
    g.led = false;
    game_step(&g, 1000000 + STEP, W, H);
    assert(g.target == -1);
}

static void test_shoot(void) {
    game g;
    one(&g, 720, 540, 200);
    uint64_t now = 1000000;
    game_step(&g, now, W, H);
    assert(g.target == 0 && g.shots == 0);
    game_step(&g, now + G_AIM_US - 1, W, H);
    assert(g.shots == 0);
    now += G_AIM_US;
    game_step(&g, now, W, H);
    assert(g.shots == 1 && g.ammo == G_MAG - 1 && g.a[0].hp == G_HP - 1);
    game_step(&g, now + G_SHOT_US - 1, W, H);
    assert(g.shots == 1);
    for (int i = 1; i < G_HP; i++) game_step(&g, now + (uint64_t)i * G_SHOT_US, W, H);
    assert(g.kills == 1 && g.hits == G_HP && g.a[0].used && g.a[0].died);
    game_step(&g, g.a[0].died + G_BURST_US, W, H);
    assert(!g.a[0].used && g.target == -1);

    /* the magazine empties, then reloads by itself; no shot meanwhile */
    one(&g, 720, 540, 200);
    g.a[0].hp = 100;
    for (now = 1000000; !g.reload_at; now += STEP) game_step(&g, now, W, H);
    assert(g.ammo == 0 && g.shots == G_MAG);
    const uint64_t empty = g.reload_at;
    game_step(&g, empty + G_RELOAD_US - 1, W, H);
    assert(g.ammo == 0 && g.shots == G_MAG);
    game_step(&g, empty + G_RELOAD_US, W, H);
    assert(!g.reload_at && g.shots == G_MAG + 1 && g.ammo == G_MAG - 1);

    /* a growing alien cannot be hit; of two under the crosshair the larger one is aimed at */
    one(&g, 720, 540, 100);
    g.a[1] = (g_alien){ .x = 720, .y = 540, .size = 200, .hp = G_HP, .used = true };
    g.a[2] = (g_alien){ .x = 720, .y = 540, .size = 400, .born = 5000000, .hp = G_HP, .used = true };
    game_step(&g, 5000000, W, H);
    assert(g.target == 1);
    g.a[1].x = 100;
    game_step(&g, 5000000 + STEP, W, H);
    assert(g.target == 0 && g.shots == 0);
}

/* kills unlock weapons, weapons bring heavier aliens, heavier ones are worth more */
static void test_weapons(void) {
    game g;
    game_init(&g, 5);
    g.next_spawn = G_NEVER;
    uint64_t now = 1000000;
    unsigned seen = 0;
    for (int i = 0; i < 4000 && g.kills < 20; i++, now += STEP) {
        if (!g.a[0].used)
            g.a[0] = (g_alien){ .x = 720, .y = 540, .size = 200, .hp = G_HP, .max_hp = G_HP, .used = true };
        game_step(&g, now, W, H);
        assert(g.ammo >= 0 && g.ammo <= G_ARMS[g.weapon].mag);
        assert(g.weapon == (g.kills >= 12 ? 2 : g.kills >= 5 ? 1 : 0));
        seen |= 1u << g.weapon;
        if (g.weapon && g.unlocked_at == now) assert(g.ammo == G_ARMS[g.weapon].mag && !g.reload_at);
    }
    assert(g.kills == 20 && seen == 7 && g.score == 20 * G_POINTS);

    /* which aliens come: none heavy at first, brutes with the second weapon, overlords with the third */
    for (int weapon = 0; weapon < G_WEAPONS; weapon++) {
        unsigned kinds = 0;
        game_init(&g, 2);
        g.weapon = weapon;
        now = 1000000;
        game_step(&g, now, W, H);
        for (int i = 0; i < 40; i++) {
            now += G_SPAWN_US;
            game_step(&g, now, W, H);
            for (int k = 0; k < G_ALIENS; k++) {
                const g_alien *a = &g.a[k];
                if (!a->used) continue;
                kinds |= 1u << a->kind;
                assert(a->max_hp == (a->kind == 4 ? G_LORD_HP : a->kind == 3 ? G_BRUTE_HP : G_HP) && a->hp == a->max_hp);
                g.a[k].used = false;
            }
        }
        assert(kinds == (weapon == 0 ? 7u : weapon == 1 ? 15u : 31u));
    }
    /* a strong shot takes three and never leaves less than none; a brute scores three times */
    one(&g, 720, 540, 200);
    g.weapon = 2, g.ammo = 6, g.kills = 30;
    g.a[0].kind = 3, g.a[0].hp = 4;
    game_step(&g, 1000000, W, H);
    game_step(&g, 1000000 + G_AIM_US, W, H);
    assert(g.a[0].hp == 1);
    game_step(&g, 1000000 + G_AIM_US + G_ARMS[2].shot_us, W, H);
    assert(g.a[0].hp == 0 && g.a[0].died && g.score == 3 * G_POINTS);

    /* every weapon with its shot, reload and banner stays inside the card, and they look different */
    uint32_t *a = malloc((size_t)W * H * 4), *b = malloc((size_t)W * H * 4);
    for (int weapon = 0; weapon < G_WEAPONS; weapon++) {
        one(&g, 720, 540, 300);
        g.a[0].kind = 4, g.a[0].max_hp = G_LORD_HP, g.a[0].hp = 7;
        g.weapon = weapon, g.ammo = G_ARMS[weapon].mag, g.shots = 1, g.shot_at = 3000000, g.unlocked_at = 2500000;
        game_canvas_reset();
        game_draw(&g, 3000000, a, W, H);
        assert(!weapon || memcmp(a, b, (size_t)W * H * 4));
        memcpy(b, a, (size_t)W * H * 4);
        g.reload_at = 3000000;
        game_draw(&g, 3000000 + G_BANNER_US, a, W, H);
    }
    free(a), free(b);
}

static void save(const uint32_t *px) {
    FILE *f = fopen("frame.ppm", "wb");
    assert(f);
    fprintf(f, "P6 %d %d 255\n", W, H);
    for (int i = 0; i < W * H; i++) {
        unsigned char c[3] = { px[i] >> 16, px[i] >> 8, px[i] };
        if (!(px[i] >> 24)) c[0] = c[1] = c[2] = 110;
        fwrite(c, 1, 3, f);
    }
    fclose(f);
}

static void test_draw(void) {
    uint32_t *px = malloc((size_t)W * H * 4);
    game g;
    one(&g, 400, 400, 200);
    g.tracking = true;
    g.score = 1200, g.ammo = 5, g.shots = 1, g.shot_at = 2000000;
    g.a[1] = (g_alien){ .x = 1000, .y = 450, .size = 150, .hp = 1, .used = true };
    g.a[2] = (g_alien){ .x = -200, .y = 600, .size = 150, .hp = 3, .used = true };
    game_draw(&g, 2000000, px, W, H);
    save(px);
    assert(px[58 * W + 60] == 0xFF3DFFA2u);                                   /* tracking light */
    assert(px[600 * W + 14] == 0xFFFF3B5Cu);                                   /* arrow to the alien outside */
    assert(px[(H - 80) * W + W - 360 + 24 + 10] == 0xFF38E1FFu);              /* first cell left */
    assert(px[(H - 80) * W + W - 360 + 24 + 7 * 35 + 10] == 0xFF2A3440u);     /* eighth cell gone */
    g.tracking = false, g.reload_at = 2000000, g.ammo = 0;
    game_draw(&g, 2000000 + G_RELOAD_US / 2, px, W, H);
    assert(px[58 * W + 60] == 0xFFFF3B5Cu);
    assert(px[(H - 90) * W + W - 360 + 30] == 0xFFFFC043u);                   /* reload bar, half full */
    assert(px[(H - 90) * W + W - 360 + 290] == 0xFF2A3440u);
    game_draw(&g, 2000000 + 9 * G_RELOAD_US, px, W, H);                       /* late: bar stays inside */
    /* growing, dying, partly or wholly outside: nothing is written beyond the card */
    g.a[0] = (g_alien){ .x = -50, .y = 1100, .size = 900, .hp = 3, .used = true };
    g.a[1] = (g_alien){ .x = 1460, .y = -20, .size = 900, .hp = 3, .used = true, .died = 2000000 };
    g.a[2] = (g_alien){ .x = 700, .y = 5000, .size = 10, .born = 2000000, .hp = 3, .used = true };
    g.score = 4294967295u;
    game_draw(&g, 2000000 + 100000, px, W, H);
    free(px);
}

/* drawing only what changed gives the same picture, on the canvas and on the card, as drawing all */
static void test_partial(void) {
    uint32_t *a = malloc((size_t)W * H * 4), *b = malloc((size_t)W * H * 4);
    const size_t len = sizeof(tg_popup_hdr) + (size_t)W * H * 4;
    tg_popup_hdr *part = calloc(1, len), *full = calloc(1, len);
    part->w = full->w = W, part->h = full->h = H;
    game g;
    game_init(&g, 9);
    g.tracking = true;
    uint64_t now = 1000000;
    game_canvas_reset();
    for (int i = 0; i < 120; i++, now += 90000u) {
        game_move(&g, (motion){ 1, 0, i % 40 < 20 ? 9.0f : -9.0f, 1 }, 2, W, H);
        game_step(&g, now, W, H);
        if (i == 30) g.a[0] = (g_alien){ .x = 720, .y = 540, .size = 220, .hp = G_HP, .used = true };
        game_draw(&g, now, a, W, H);
        card_write_tiles(part, a, game_changed());
        if (i % 7) continue;
        tg_popup_write_card(full, a, W, 0);
        assert(!memcmp(tg_popup_pixels(part), tg_popup_pixels(full), (size_t)W * H * 4));
        memcpy(b, a, (size_t)W * H * 4);
        game_canvas_reset();
        game_draw(&g, now, a, W, H);
        assert(!memcmp(a, b, (size_t)W * H * 4));            /* no leftovers of earlier pictures */
    }
    assert(g.shots > 0);
    const uint32_t seq = part->seq;
    static uint8_t none[GFX_TILES];
    card_write_tiles(part, a, none);
    assert(part->seq == seq);
    free(a), free(b), free(part), free(full);
}

static void test_layers(void) {
    uint32_t *a = malloc((size_t)W * H * 4);
    game g;
    one(&g, 300, 400, 200);
    game_canvas_reset();
    game_draw(&g, 1000000, a, W, H);
    game_draw(&g, 1000000, a, W, H);
    int tiles = 0;
    for (int i = 0; i < GFX_TILES; i++) tiles += game_changed()[i];
    const int cols = (W + GFX_TILE - 1) / GFX_TILE;
    assert(!game_changed()[(H - 40) / GFX_TILE * cols + W / 2 / GFX_TILE]);   /* the resting gun */
    assert(tiles > 0 && tiles < cols * ((H + GFX_TILE - 1) / GFX_TILE) / 2);
    g.score = 700;                                                            /* the HUD changes */
    game_draw(&g, 1000000, a, W, H);
    assert(game_changed()[(H - 100) / GFX_TILE * cols + 60 / GFX_TILE]);
    uint32_t *b = malloc((size_t)W * H * 4);
    memcpy(b, a, (size_t)W * H * 4);
    game_canvas_reset();
    game_draw(&g, 1000000, a, W, H);
    assert(!memcmp(a, b, (size_t)W * H * 4));
    /* the small gun covers less */
    g.small_gun = true;
    game_draw(&g, 1000000, b, W, H);
    assert(memcmp(a, b, (size_t)W * H * 4));
    assert(a[(size_t)(H - 10) * W + 520] >> 24 && !(b[(size_t)(H - 10) * W + 520] >> 24));
    free(a), free(b);
}

static void test_testcard(void) {
    static uint32_t px[640 * 360];
    game_draw_testcard(px, 640, 360);
    assert(px[0] == 0xFFC2255Cu && px[640 * 360 - 1] == 0xFFC2255Cu);
    assert(px[30 * 640 + 30] == 0xFF101418u && px[180 * 640 + 320] == 0xFFFFD43Bu);
}

/* sideways movement for `n` pictures of `us`, `px` card px each */
static void fly(game *g, uint64_t *now, float px, int n, uint64_t us) {
    for (int i = 0; i < n; i++) {
        game_move(g, (motion){ 1, 0, px / 4, 0 }, 4, W, H);
        *now += us, game_step(g, *now, W, H);
    }
}

static void test_turn(void) {
    static const uint64_t RATE[] = { 33000, 130000 };       /* fast and slow picture rates */
    for (int r = 0; r < 2; r++) {
        const uint64_t us = RATE[r];
        const float per = (float)us / 1e6f * W;             /* px per picture at 1 width/s */
        const int sec = (int)(1000000 / us) + 1;
        game g;
        game_init(&g, 1);
        g.next_spawn = G_NEVER;
        uint64_t now = 1000000;
        game_step(&g, now, W, H);
        fly(&g, &now, 0, sec, us);
        assert(g.view == ART_FRONT);
        fly(&g, &now, .4f * per, sec, us);                  /* scene goes right: the drone flies left */
        assert(g.view == ART_LEFT);
        fly(&g, &now, 0, 2 * sec, us);
        assert(g.view == ART_FRONT);
        fly(&g, &now, -.4f * per, sec, us);
        assert(g.view == ART_RIGHT);
        fly(&g, &now, .4f * per, sec, us);                  /* straight over to the other side */
        assert(g.view == ART_LEFT);
        fly(&g, &now, 0, 2 * sec, us);
        for (int i = 0; i < 4 * sec; i++) {                 /* jitter and slow drift do not turn them */
            fly(&g, &now, (i & 1 ? .3f : -.3f) * per, 1, us);
            assert(us > 50000 || g.view == ART_FRONT);
        }
        fly(&g, &now, 0, 2 * sec, us);
        fly(&g, &now, .03f * per, 2 * sec, us);
        assert(g.view == ART_FRONT);
        g.turning = -1;
        fly(&g, &now, .4f * per, sec, us);
        assert(g.view == ART_RIGHT);
        g.turning = 0;
        fly(&g, &now, .4f * per, sec, us);
        assert(g.view == ART_FRONT);
    }
}

/* The size limit: what is shown and aimed at is limited, the world keeps the true size. */
static void test_size_limit(void) {
    game g;
    game_init(&g, 7);
    g.a[0] = (g_alien){ .x = W / 2, .y = H / 2, .size = 400, .born = 1, .hp = 3, .max_hp = 3, .used = true };
    assert(game_seen(&g, &g.a[0], W, H).size == 400);              /* 0: no limit */
    g.max_share = 0.5f;
    assert(game_seen(&g, &g.a[0], W, H).size == 400);
    for (int i = 0; i < 20; i++) game_move(&g, (motion){ 1.1f, 0, 0, 0 }, 1, W, H);     /* fly towards it */
    assert(g.a[0].size == H && game_seen(&g, &g.a[0], W, H).size == H / 2);
    g.led = true, g.lead = (motion){ 1.2f, 0, 0, 0 };
    assert(game_seen(&g, &g.a[0], W, H).size == H / 2);
    g.led = false;
    for (int i = 0; i < 6; i++) game_move(&g, (motion){ 1 / 1.1f, 0, 0, 0 }, 1, W, H);  /* and back */
    assert(g.a[0].size > H / 2 && game_seen(&g, &g.a[0], W, H).size == H / 2);
}

/* Soft correction: a recognised monster glides to its noted place; aim and picture go together. */
static void test_soft(void) {
    const motion still = motion_still();
    for (int soft = 0; soft < 2; soft++) {
        game g;
        game_init(&g, 7);
        g.soft = soft, g.next_spawn = G_NEVER;
        g.a[0] = (g_alien){ .x = 700, .y = 500, .size = 200, .born = 1, .hp = 99, .max_hp = 99, .used = true };
        game_place(&g, 0, 5, still, false, 1, W, H);                  /* noted */
        uint64_t now = 1000000;
        game_step(&g, now, W, H);
        g.a[0].x = 800, g.a[0].size = 240;                            /* drifted */
        game_place(&g, 0, 5, still, true, 1, W, H);                   /* recognised */
        assert(g.a[0].x == 700 && g.a[0].size == 200);                /* the world is right at once */
        if (!soft) { assert(g.a[0].ox == 0 && game_seen(&g, &g.a[0], W, H).x == 700); continue; }
        g_alien s = game_seen(&g, &g.a[0], W, H);
        assert(s.x == 800 && s.size == 240 && s.ox == 0);             /* but shown where it was */
        game_step(&g, now += 80000, W, H);                            /* half of it after 80 ms */
        s = game_seen(&g, &g.a[0], W, H);
        assert(fabsf(s.x - 750) < .1f && fabsf(s.size - 220) < .1f);
        for (int i = 0; i < 20; i++) game_step(&g, now += 33000, W, H);
        assert(g.a[0].ox == 0 && g.a[0].os == 0 && game_seen(&g, &g.a[0], W, H).x == 700);
        g.a[0].x = 1200;                                              /* too far to glide */
        game_place(&g, 0, 5, still, true, 1, W, H);
        assert(g.a[0].ox == 0 && game_seen(&g, &g.a[0], W, H).x == 700);
        g.a[0].x = 800;                                               /* switched off on the way */
        game_place(&g, 0, 5, still, true, 1, W, H);
        g.soft = false;
        game_step(&g, now += 33000, W, H);
        assert(g.a[0].ox == 0);
    }
}

/* Late correction: what is left of the look-ahead stays, the newer movement is added, capped. */
static void test_late(void) {
    game g;
    game_init(&g, 3);
    g.a[0] = (g_alien){ .x = 700, .y = 500, .size = 200, .used = true };
    float dx, dy;
    const motion right = { 1, 0, 30, 0 };
    game_late(&g, &g.a[0], right, 1, W, H, &dx, &dy);         /* no look-ahead: just the movement */
    assert(dx == 30 && dy == 0);
    g.led = true, g.lead = (motion){ 1, 0, 40, 0 };
    game_late(&g, &g.a[0], right, .25f, W, H, &dx, &dy);      /* 30 known now instead of 30 of the 40 guessed */
    assert(fabsf(dx - 0) < 1e-3f);
    game_late(&g, &g.a[0], (motion){ 1, 0, 900, -900 }, 0, W, H, &dx, &dy);
    assert(dx == W / 10 && dy == -W / 10);
}

int main(void) {
    test_late();
    test_soft();
    test_turn();
    test_testcard();
    test_partial();
    test_layers();
    test_size_limit();
    test_spawn();
    test_move();
    test_away();
    test_pause();
    test_places();
    test_lead();
    test_shoot();
    test_weapons();
    test_draw();
    puts("game: spawn, camera motion, aim, shot, reload, HUD and clipping ok");
    return 0;
}
