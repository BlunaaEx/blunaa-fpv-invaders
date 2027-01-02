// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: spawning, following the camera, aiming, ammunition and the renderer. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "card_write.h"
#include "art.h"
#include "check.h"
#include "draw.h"
#include "game.h"
#include "render.h"

#define W    1440
#define H    1080
#define STEP 33000u
#define HP   3 /* of the first monster */

static int count(const game *g) {
    int n = 0;
    for (int i = 0; i < G_MONSTERS; i++) n += g->a[i].used && !g->a[i].died;
    return n;
}

static void test_spawn(void) {
    game g;
    game_init(&g, 0);
    assert(g.ammo == G_ARMS[0].mag && g.health == G_HEALTH && g.target == -1 && g.rng == 1);
    game_init(&g, 7);
    uint64_t now = 1000000;
    game_step(&g, now, W, H);
    assert(count(&g) == 0); /* a moment of peace first */
    for (int i = 0; i < 400; i++, now += STEP) {
        game_step(&g, now, W, H);
        assert(count(&g) <= G_LIVE);
    }
    assert(count(&g) == 1 && G_LIVE == 1 && g.spawned == 1 && g.shots == 0);
    for (int i = 0; i < G_MONSTERS; i++) {
        const g_monster *a = &g.a[i];
        if (!a->used) continue;
        assert(a->x > 0 && a->x < W && a->y > 0 && a->y < H && a->size >= 0.14f * H && a->size <= 0.24f * H);
        assert(fabsf(a->x - W / 2) >= a->size || fabsf(a->y - H / 2) >= a->size);
    }
    /* the same seed gives the same game, another seed another one */
    game a, b;
    game_init(&a, 3);
    game_init(&b, 4);
    game_step(&a, 1, W, H);
    game_step(&b, 1, W, H);
    game_step(&a, G_SPAWN_US, W, H);
    game_step(&b, G_SPAWN_US, W, H);
    assert(a.a[0].used && b.a[0].used && (a.a[0].x != b.a[0].x || a.a[0].y != b.a[0].y));
}

/* a monster that never attacks */
static g_monster peaceful(float x, float y, float size, int hp) {
    return (g_monster){
        .x = x, .y = y, .size = size, .hp = hp, .max_hp = hp, .used = true, .next_attack = G_NEVER
    };
}

static void one(game *g, float x, float y, float size) {
    game_init(g, 1);
    g->next_spawn = G_NEVER;
    g->a[0] = peaceful(x, y, size, HP);
}

/* The first monster begins its attack with the next step, at `now` or later: it has taken aim already. */
static void attacks(game *g, uint64_t now) {
    g->a[0].next_attack = 0;
    g->a[0].struck = false;
    g->a[0].aims_at = now - G_LEVEL[g->level].warn - 1;
}

static void test_move(void) {
    game g;
    one(&g, 720 + 100, 540, 120);
    game_move(&g, (motion){ 1, 0, 3, -2 }, 4, W, H); /* shift, in tracker px */
    assert(g.a[0].x == 832 && g.a[0].y == 532 && g.a[0].size == 120);
    one(&g, 720 + 100, 540, 120);
    game_move(&g, (motion){ 0, 1, 0, 0 }, 4, W, H); /* a quarter turn about the centre */
    assert(fabsf(g.a[0].x - 720) < .01f && fabsf(g.a[0].y - 640) < .01f);
    game_move(&g, (motion){ 2, 0, 0, 0 }, 4, W, H); /* closer: farther out and bigger */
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
    assert(g.a[0].used); /* it waits outside the picture */
    g.a[0].x = 300;
    game_step(&g, now + G_FORGET_US, W, H);
    g.a[0].x = -100;
    game_step(&g, now + G_FORGET_US + 1, W, H);
    game_step(&g, now + 2 * G_FORGET_US, W, H);
    assert(g.a[0].used); /* coming back restarted the clock */
    game_step(&g, now + 2 * G_FORGET_US + 1, W, H);
    assert(!g.a[0].used);
    one(&g, 9000, 500, 100);
    game_step(&g, now, W, H);
    assert(!g.a[0].used); /* far too far */

    /* out of sight for a while: after a pause a new one takes its place */
    game_init(&g, 3);
    now = 1000000;
    for (int i = 0; i < 100; i++, now += STEP) game_step(&g, now, W, H);
    assert(count(&g) == 1 && g.spawned == 1);
    for (int i = 0; i < G_MONSTERS; i++)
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
            for (int i = 0; i < G_MONSTERS; i++) /* hold it under the crosshair */
                if (g.a[i].used && !g.a[i].died) {
                    g.a[i].x = W / 2;
                    g.a[i].y = H / 2;
                }
            now += STEP;
            game_step(&g, now, W, H);
            assert(now < 60000000u);
        }
        gone = now;
        while (g.spawned == 1) {
            now += STEP;
            game_step(&g, now, W, H);
        }
        assert(now - gone >= G_PAUSE_MIN_US && now - gone <= G_PAUSE_MAX_US + 2 * STEP);
    }
}

/* monsters are noted per remembered view and put back when it is recognised again */
static void test_places(void) {
    game g;
    one(&g, 820, 540, 120);
    const motion from = { 1, 0, 5, 0 }; /* the view was taken 5 tracker px ago */
    game_place(&g, 2, 7, from, false, 4, W, H);
    assert(g.a[0].home[2].serial == 7 && fabsf(g.a[0].home[2].x - 800) < .01f && g.a[0].x == 820);
    game_move(&g, (motion){ 1, 0, 40, 3 }, 4, W, H);      /* drifted */
    game_place(&g, 2, 7, motion_still(), false, 4, W, H); /* same view, not recognised again: nothing moves */
    assert(g.a[0].x == 980);
    game_place(&g, 2, 7, (motion){ 1, 0, -2, 1 }, true, 4, W, H);
    assert(fabsf(g.a[0].x - 792) < .01f && fabsf(g.a[0].y - 544) < .01f && fabsf(g.a[0].size - 120) < .01f);
    game_place(&g, 2, 8, motion_still(), true, 4, W, H); /* the slot holds another view now */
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

/* the lead shifts what is shown and aimed at, not where the monster is */
static void test_lead(void) {
    game g;
    one(&g, 920, 540, 150);
    g.lead = (motion){ 1, 0, -200, 0 };
    g.led = true;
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
    g.a[0].hp = g.a[0].max_hp = 9;
    uint64_t now = 1000000;
    game_step(&g, now, W, H);
    assert(g.target == 0 && g.shots == 0);
    game_step(&g, now + G_AIM_US - 1, W, H);
    assert(g.shots == 0);
    now += G_AIM_US;
    game_step(&g, now, W, H);
    assert(g.shots == 1 && g.ammo == 7 && g.a[0].hp == 6);
    game_step(&g, now + G_ARMS[0].shot_us - 1, W, H);
    assert(g.shots == 1);
    for (int i = 1; i < 3; i++) game_step(&g, now + (uint64_t)i * G_ARMS[0].shot_us, W, H);
    assert(g.kills == 1 && g.hits == 3 && g.a[0].used && g.a[0].died);
    game_step(&g, g.a[0].died + G_DEATH_US, W, H);
    assert(!g.a[0].used && g.target == -1);

    /* the magazine empties, then is filled from the pool by itself; no shot meanwhile */
    one(&g, 720, 540, 200);
    g.a[0].hp = g.a[0].max_hp = 1000;
    assert(g.pool[G_SHELLS] == G_POOL_FULL[G_SHELLS] - 8);
    for (now = 1000000; !g.reload_at; now += STEP) game_step(&g, now, W, H);
    assert(g.ammo == 0 && g.shots == 8);
    const uint64_t empty = g.reload_at;
    game_step(&g, empty + G_ARMS[0].reload_us - 1, W, H);
    assert(g.ammo == 0 && g.shots == 8);
    game_step(&g, empty + G_ARMS[0].reload_us, W, H);
    assert(!g.reload_at && g.shots == 9 && g.ammo == 7 && g.pool[G_SHELLS] == G_POOL_FULL[G_SHELLS] - 16);
    /* an empty pool too: the next weapon comes up, with a full magazine */
    g.weapon = 0;
    g.ammo = 0;
    g.pool[G_SHELLS] = 0;
    now = empty + 10000000u;
    game_step(&g, now, W, H);
    assert(g.weapon == 1 && g.ammo == G_ARMS[1].mag && g.unlocked_at == now && g.kills == 0);

    /* a growing monster cannot be hit; of two under the crosshair the larger one is aimed at */
    one(&g, 720, 540, 100);
    g.a[1] = peaceful(720, 540, 200, HP);
    g.a[2] = peaceful(720, 540, 400, HP);
    g.a[2].born = 5000000;
    game_step(&g, 5000000, W, H);
    assert(g.target == 1);
    g.a[1].x = 100;
    game_step(&g, 5000000 + STEP, W, H);
    assert(g.target == 0 && g.shots == 0);
}

/* the player shoots: when he pulls, whether something is in the crosshair or not */
static void test_by_hand(void) {
    game g;
    one(&g, 720, 540, 200);
    g.a[0].hp = g.a[0].max_hp = 9;
    g.by_hand = true;
    uint64_t now = 1000000;
    for (int i = 0; i < 60; i++, now += STEP) game_step(&g, now, W, H);
    assert(g.shots == 0 && g.target == 0 && g.a[0].hp == 9); /* not by itself */
    g.pulled = true;
    game_step(&g, now, W, H);
    assert(g.shots == 1 && g.hits == 1 && g.a[0].hp == 6);
    game_step(&g, now + G_ARMS[0].shot_us - 1, W, H);
    assert(g.shots == 1); /* no faster than the weapon */
    now += G_ARMS[0].shot_us;
    g.a[0].x = 100;
    game_step(&g, now, W, H);
    assert(g.shots == 2 && g.hits == 1 && g.ammo == 6 && g.nevents == 1); /* beside it: a miss, and heard */
    g.pulled = false;
    game_step(&g, now += 5000000, W, H);
    assert(g.shots == 2);
    /* he aims at once: no waiting for the crosshair to rest on it */
    g.a[0].x = 720;
    g.pulled = true;
    game_step(&g, now += STEP, W, H);
    assert(g.hits == 2 && g.a[0].hp == 3);
    /* a kill brings the next weapon, unless he chooses it himself */
    game_step(&g, now += G_ARMS[0].shot_us, W, H);
    assert(g.kills == 1 && g.weapon == 1);
    for (int own = 0; own < 2; own++) {
        one(&g, 720, 540, 200);
        g.a[0].hp = 1;
        g.by_hand = g.pulled = true;
        g.own_weapon = own;
        g.kills = 0;
        g.health = G_HEALTH;
        game_step(&g, 1000000, W, H);
        assert(g.kills == 1 && g.weapon == !own);
        assert(g.drop[0].used && !g.drop[0].health && g.drop[0].pool == G_SHELLS);
    }
    /* changing the weapon: nothing is won or lost by it, and once is once */
    game_init(&g, 1);
    g.next_spawn = G_NEVER;
    g.by_hand = g.own_weapon = true;
    now = 1000000;
    const int shells = g.pool[G_SHELLS] + g.ammo;
    for (int i = 1; i <= 2 * G_WEAPONS; i++) {
        g.swap = true;
        game_step(&g, now += STEP, W, H);
        assert(g.weapon == i % G_WEAPONS && !g.swap && g.unlocked_at == now);
        assert(g.ammo == G_ARMS[g.weapon].mag);
        game_step(&g, now += STEP, W, H);
        assert(g.weapon == i % G_WEAPONS);
    }
    assert(g.pool[G_SHELLS] + g.ammo == shells);
    /* to one there is no ammunition for: on to the one after it, by itself */
    g.pool[G_SHELLS] = 1;
    g.ammo = 0;
    g.swap = true;
    game_step(&g, now += STEP, W, H);
    assert(g.weapon == 2 && g.ammo == G_ARMS[2].mag);
    /* the saw runs while he pulls, but cuts only what is close */
    one(&g, 720, 540, 100);
    g.weapon = 8;
    g.by_hand = g.pulled = true;
    game_step(&g, 1000000, W, H);
    assert(g.shots == 1 && g.hits == 0 && g.a[0].hp == HP);
    /* a fireball is shot down only when he shoots */
    for (int pull = 0; pull < 2; pull++) {
        one(&g, 100, 540, 100);
        g.by_hand = true;
        g.pulled = pull;
        g.ball[0] = (g_ball){ 720, 540, 720, 540, 1000000, true, false, PK_S_BOOM };
        game_step(&g, 1000000 + G_BALL_US * 3 / 4, W, H);
        assert(g.ball[0].used == !pull && g.shots == (unsigned)pull);
    }
    /* a game over is not shot away, and a swap asked for then is not kept for later */
    game_init(&g, 1);
    g.by_hand = g.pulled = g.own_weapon = g.swap = true;
    g.over_at = 1000000;
    game_step(&g, 1100000, W, H);
    assert(g.shots == 0 && !g.swap && g.weapon == 0);
}

/* holding the trigger and hitting nothing: there is always something left to shoot with */
static void test_never_empty(void) {
    game g;
    game_init(&g, 1);
    g.next_spawn = G_NEVER;
    g.by_hand = g.pulled = g.own_weapon = true;
    uint64_t now = 1000000, last_shot = now;
    unsigned shots = 0;
    for (int i = 0; i < 20000; i++) {
        game_step(&g, now += STEP, W, H);
        if (g.shots != shots) {
            shots = g.shots;
            last_shot = now;
        }
        assert(now - last_shot < 3000000u);
        for (int k = 0; k < G_POOLS; k++) assert(g.pool[k] >= 0 && g.pool[k] <= G_POOL_FULL[k]);
    }
    assert(G_ARMS[g.weapon].melee); /* in the end with the saw, until he changes it or finds something */
}

/* without ever taking a pick-up a game goes on: nobody is left with an empty gun and a monster */
static void test_never_stuck(void) {
    for (uint32_t seed = 1; seed < 5; seed++) {
        game g;
        game_init(&g, seed);
        uint64_t now = 1000000, last_shot = now;
        unsigned shots = 0;
        while (g.kills < 3 * G_KINDS) {
            now += STEP;
            g.health = G_HEALTH;
            memset(g.drop, 0, sizeof g.drop);
            for (int i = 0; i < G_MONSTERS; i++)
                if (g.a[i].used && !g.a[i].died) {
                    g.a[i].x = W / 2;
                    g.a[i].y = H / 2;
                    g.a[i].size = 300;
                }
            game_step(&g, now, W, H);
            if (g.shots != shots) {
                shots = g.shots;
                last_shot = now;
            }
            assert(now - last_shot < 20000000u);
        }
    }
}

/* every kill brings the next weapon, round and round; every monster comes, easy to hard */
static void test_weapons(void) {
    game g;
    game_init(&g, 5);
    g.next_spawn = G_NEVER;
    uint64_t now = 1000000;
    unsigned seen = 0;
    for (int i = 0; i < 40000 && g.kills < 2 * G_WEAPONS; i++, now += STEP) {
        if (!g.a[0].used) g.a[0] = peaceful(720, 540, 300, HP);
        game_step(&g, now, W, H);
        const g_weapon *arm = &G_ARMS[g.weapon];
        assert(g.ammo >= 0 && g.ammo <= arm->mag && g.pool[arm->pool] >= 0);
        assert(g.weapon == (int)(g.kills % G_WEAPONS));
        seen |= 1u << g.weapon;
        if (g.unlocked_at == now) assert(g.ammo == arm->mag && !g.reload_at);
    }
    unsigned points = 0; /* never hit: kills in a row count more and more */
    for (unsigned n = 1; n <= 2 * G_WEAPONS; n++) points += G_POINTS * (n < 12 ? 1 + n / 3 : 5);
    assert(g.kills == 2 * G_WEAPONS && seen == (1u << G_WEAPONS) - 1 && g.score == points);

    unsigned kinds = 0;
    game_init(&g, 2);
    now = 1000000;
    game_step(&g, now, W, H);
    for (int i = 0; i < G_KINDS + 1; i++) {
        g.health = G_HEALTH;
        game_step(&g, now += STEP, W, H); /* notes that the last one has gone */
        game_step(&g, now += G_PAUSE_MAX_US, W, H);
        int found = 0;
        for (int k = 0; k < G_MONSTERS; k++) {
            g_monster *a = &g.a[k];
            if (!a->used) continue;
            assert(a->kind == i % G_KINDS && a->max_hp == a->hp &&
                   a->hp == G_KIND[a->kind].hp * (i < G_KINDS ? 2 : 3) / 2);
            kinds |= 1u << a->kind;
            found++;
            a->used = false;
        }
        assert(found == 1);
    }
    assert(kinds == (1u << G_KINDS) - 1);

    /* the saw only cuts what is close */
    one(&g, 720, 540, 200);
    g.weapon = 8;
    g.a[0].hp = g.a[0].max_hp = 50;
    for (now = 1000000; now < 1400000; now += STEP) game_step(&g, now, W, H);
    assert(g.shots == 0 && g.a[0].size > 200); /* it comes closer meanwhile */
    g.a[0].size = 300;
    for (; now < 2400000; now += STEP) game_step(&g, now, W, H);
    assert(g.shots >= 5 && g.a[0].hp == 50 - (int)g.shots);
}

static void run_for(game *g, uint64_t *now, uint64_t us) {
    for (const uint64_t end = *now + us; *now < end;) {
        *now += STEP;
        game_step(g, *now, W, H);
    }
}

static void test_attacks(void) {
    game g;
    uint64_t now = 1000000;
    /* a zombie's bullet hits if you stay where you are */
    one(&g, 100, 100, 150);
    attacks(&g, now);
    game_step(&g, now, W, H);
    run_for(&g, &now, G_ATTACK_US);
    assert(g.health == G_HEALTH - 8 && g.hurt_at && g.a[0].next_attack > now);
    /* a bullet misses if the picture moved on far enough while the gun was raised */
    for (int level = 0; level < G_LEVELS; level++)
        for (int far = 0; far < 2; far++) {
            one(&g, 700, 100, 150);
            g.level = level;
            attacks(&g, now);
            game_step(&g, now, W, H);
            const float px = (G_LEVEL[level].dodge + (far ? .01f : -.01f)) * H;
            game_move(&g, (motion){ 1, 0, px / 4, 0 }, 4, W, H);
            run_for(&g, &now, G_ATTACK_US);
            assert(g.dodged == (unsigned)far && !g.dodged_at == !far);
            assert(g.health == G_HEALTH - (far ? 0 : 8 * G_LEVEL[level].damage / 100));
        }
    assert(G_LEVEL[G_NORMAL].damage == 100 && G_LEVEL[G_NORMAL].pause == 1);
    /* a biter only bites when it is close, and comes closer by itself */
    one(&g, 100, 100, 150);
    g.a[0].kind = 6;
    g.a[0].next_attack = 0;
    game_step(&g, now, W, H);
    run_for(&g, &now, G_ATTACK_US + G_LEVEL[G_NORMAL].warn);
    assert(g.health == G_HEALTH && g.a[0].size > 150 && !g.a[0].aims_at);
    g.a[0].size = 400;
    run_for(&g, &now, G_ATTACK_US + G_LEVEL[G_NORMAL].warn);
    assert(g.health == G_HEALTH - 15);
    /* what has come closer stays close when an earlier view is recognised */
    one(&g, 100, 100, 150);
    g.a[0].kind = 6;
    game_place(&g, 1, 5, motion_still(), false, 4, W, H);
    game_step(&g, now += STEP, W, H);
    run_for(&g, &now, 3000000u);
    const float close = g.a[0].size;
    assert(close > 170);
    game_place(&g, 1, 5, motion_still(), true, 4, W, H);
    assert(fabsf(g.a[0].size - close) < .1f);
    /* a fireball flies to where you looked; stay and it hits, turn away and it misses */
    for (int away = 0; away < 2; away++) {
        one(&g, 100, 100, 150);
        g.a[0].kind = 4;
        attacks(&g, now);
        game_step(&g, now, W, H);
        run_for(&g, &now, G_ATTACK_US);
        assert(g.ball[0].used && g.health == G_HEALTH);
        float x, y, s;
        assert(game_ball(&g, &g.ball[0], now, W, H, &x, &y, &s) && s > 0 && x < W / 2);
        g.a[0].next_attack = G_NEVER;
        if (away) game_move(&g, (motion){ 1, 0, 100, 0 }, 4, W, H);
        run_for(&g, &now, G_BALL_US);
        assert(!g.ball[0].used && g.health == (away ? G_HEALTH : G_HEALTH - 20));
    }
    /* a fireball under the crosshair is shot down */
    one(&g, 100, 100, 150);
    g.ball[0] = (g_ball){ W / 2, H / 2, W / 2, H / 2, now - G_BALL_US / 2, true, false, PK_S_FIREBALL_HIT };
    game_step(&g, now += STEP, W, H);
    assert(!g.ball[0].used && g.shots == 1 && g.health == G_HEALTH);

    /* no health left: game over, nothing happens, then everything starts again */
    one(&g, 720, 540, 200);
    g.health = 5;
    g.score = 900;
    g.kills = 9;
    g.by_hand = true; /* and does not shoot: a hit could put it off */
    attacks(&g, now);
    g.a[0].hp = g.a[0].max_hp = 1000;
    game_step(&g, now += STEP, W, H);
    run_for(&g, &now, G_ATTACK_US);
    assert(g.over_at && g.health == 0 && g.score == 900);
    g.by_hand = false;
    const unsigned shots = g.shots;
    run_for(&g, &now, G_OVER_US / 2);
    assert(g.shots == shots && g.over_at);
    run_for(&g, &now, G_OVER_US);
    assert(!g.over_at && g.health == G_HEALTH && g.score == 0 && g.kills == 0 && g.weapon == 0);
}

static void test_pickups(void) {
    game g;
    uint64_t now = 1000000;
    /* a kill leaves ammunition for the next weapon */
    one(&g, 720, 540, 200);
    game_step(&g, now, W, H);
    run_for(&g, &now, G_AIM_US + STEP);
    assert(g.kills == 1 && g.drop[0].used && !g.drop[0].health && g.drop[0].pool == G_ARMS[1].pool);
    /* aiming at it takes it */
    const int before = g.pool[G_SHELLS];
    g.pool[G_SHELLS] = 0;
    run_for(&g, &now, 500000u + G_COLLECT_US + 3 * STEP);
    assert(!g.drop[0].used && g.pool[G_SHELLS] == G_POOL_FULL[G_SHELLS] / 4 && g.took_at && before >= 0);
    /* with look-ahead, things are aimed at where they are shown, like the monsters */
    one(&g, 100, 100, 100);
    g.led = true;
    g.lead = (motion){ 1, 0, 100, 0 };
    g.drop[0] = (g_drop){
        .x = 620, .y = 540, .size = 100, .first = 100, .born = now, .used = true, .pool = G_SHELLS
    };
    run_for(&g, &now, 500000u + G_COLLECT_US + 3 * STEP);
    assert(!g.drop[0].used && g.took_at);
    g.ball[0] = (g_ball){ 620, 540, 620, 540, now, true, false, PK_S_FIREBALL_HIT };
    float bx, by, bs;
    assert(game_ball(&g, &g.ball[0], now, W, H, &bx, &by, &bs) && fabsf(bx - 720) < .01f && by == 540);
    /* health is taken by flying up to it */
    one(&g, 100, 100, 100);
    g.health = 40;
    g.drop[0] =
        (g_drop){ .x = 720, .y = 540, .size = 110, .first = 100, .born = now, .used = true, .health = true };
    game_step(&g, now += STEP, W, H);
    assert(g.drop[0].used);
    game_move(&g, (motion){ 1.7f, 0, 0, 0 }, 4, W, H);
    game_step(&g, now += STEP, W, H);
    assert(!g.drop[0].used && g.health == 65 && g.took_health);
    /* left alone it goes */
    g.drop[0] = (g_drop){ .x = 100, .y = 900, .size = 100, .first = 100, .born = now, .used = true };
    run_for(&g, &now, G_DROP_US);
    assert(!g.drop[0].used);
}

/* Each round of all the kinds is harder than the one before, up to a point, and brings more. */
static void test_rounds(void) {
    game g;
    game_init(&g, 3);
    assert(game_round(&g) == 0 && !g.round_at);
    uint64_t now = 1000000;
    int before = 0;
    for (int round = 0; round < G_ROUNDS + 2; round++) {
        g.a[0].used = false;
        g.spawned = (unsigned)(round * G_KINDS);
        g.next_spawn = 1;
        g.occupied = false;
        game_step(&g, now += STEP, W, H);
        assert(g.spawned == (unsigned)(round * G_KINDS + 1) && game_round(&g) == round);
        g_monster *a = &g.a[0];
        assert(a->used && a->kind == 0 && a->hp == a->max_hp);
        assert(round < G_ROUNDS ? a->hp > before : a->hp == before);
        before = a->hp;
        assert(round ? g.round_at == now : !g.round_at); /* the first one is not announced */
        /* the points go with the hit points */
        a->x = W / 2, a->y = H / 2, a->size = 300, a->hp = 1, a->next_attack = G_NEVER;
        const unsigned score = g.score;
        g.row = 0;
        for (int i = 0; i < 100 && !a->died; i++) game_step(&g, now += STEP, W, H);
        assert(a->died && g.score - score == (unsigned)(G_POINTS * before / 3));
        now += G_DEATH_US;
        game_step(&g, now, W, H);
    }
    /* attacks come sooner */
    uint64_t pause[2];
    for (int late = 0; late < 2; late++) {
        one(&g, 100, 100, 150);
        g.spawned = late ? 4 * G_KINDS + 1 : 1;
        g.health = G_HEALTH;
        now = 1000000;
        attacks(&g, now);
        game_step(&g, now, W, H);
        assert(g.a[0].attack_at);
        while (g.a[0].attack_at) game_step(&g, now += STEP, W, H);
        pause[late] = g.a[0].next_attack - now + G_LEVEL[g.level].warn;
    }
    assert(pause[1] < pause[0] && pause[1] > pause[0] / 2);
}

/* ---- aiming by turning only ------------------------------------------------------------------- */

static void test_turn_only(void) {
    game g;
    uint64_t now = 1000000;
    for (int only = 0; only < 2; only++) { /* below the crosshair, as what stands on the ground is */
        one(&g, 740, 800, 200);
        g.turn_only = only;
        g.a[0].hp = 1000;
        run_for(&g, &now, G_AIM_US + 2 * STEP);
        assert(g.target == (only ? 0 : -1) && g.shots == (unsigned)only);
    }
    /* the sight goes to its height, stays there as it moves, and comes back */
    one(&g, 740, 800, 200);
    g.turn_only = true;
    g.a[0].hp = 1000;
    float x, y, last = H / 2;
    game_sight(&g, W, H, &x, &y);
    assert(x == W / 2 && y == H / 2);
    for (int i = 0; i < 5; i++) {
        game_step(&g, now += STEP, W, H);
        game_sight(&g, W, H, &x, &y);
        assert(x == W / 2 && y >= last && y <= 800);
        last = y;
    }
    assert(y == 800);
    game_move(&g, (motion){ 1, 0, 0, 10 }, 4, W, H);
    game_step(&g, now += STEP, W, H);
    game_sight(&g, W, H, &x, &y);
    assert(y == 840);
    g.a[0].x = 1100;
    for (int i = 0; i < 5; i++) game_step(&g, now += STEP, W, H);
    game_sight(&g, W, H, &x, &y);
    assert(g.target == -1 && y == H / 2);
    /* left and right count, and it has to be in the picture */
    assert(game_aimed(&g, 720 + 99, 100, 200, W, H) && !game_aimed(&g, 720 + 101, 540, 200, W, H));
    assert(game_aimed(&g, 720, 1079, 200, W, H) && !game_aimed(&g, 720, 1081, 200, W, H));
    /* "straight down" leans with the horizon */
    g.skyline = (horizon){ 50, .3f };
    assert(game_aimed(&g, 720 + 300 * sinf(.3f), 540 + 300 * cosf(.3f), 60, W, H));
    assert(!game_aimed(&g, 720, 840, 60, W, H));
    one(&g, 720 + 300 * sinf(.3f), 540 + 300 * cosf(.3f), 60);
    g.turn_only = true;
    g.skyline = (horizon){ 50, .3f };
    g.a[0].hp = 1000;
    run_for(&g, &now, G_AIM_US);
    game_sight(&g, W, H, &x, &y);
    assert(g.target == 0 && fabsf(x - g.a[0].x) < .1f && fabsf(y - g.a[0].y) < .1f);
    /* a pick-up is taken the same way, a fireball has to be met */
    one(&g, 100, 100, 100);
    g.turn_only = true;
    g.drop[0] = (g_drop){
        .x = 730, .y = 900, .size = 100, .first = 100, .born = now, .used = true, .pool = G_SHELLS
    };
    run_for(&g, &now, 500000u + G_COLLECT_US + 3 * STEP);
    assert(!g.drop[0].used && g.took_at);
    g.ball[0] = (g_ball){ 720, 900, 720, 900, now - G_BALL_US / 2, true, false, PK_S_FIREBALL_HIT };
    game_step(&g, now += STEP, W, H);
    assert(g.ball[0].used && !g.shots);
    /* a new monster does not appear in the line of fire; the end of a game takes the sight back */
    for (uint32_t seed = 1; seed < 200; seed++) {
        game_init(&g, seed);
        g.turn_only = true;
        game_step(&g, 1, W, H);
        game_step(&g, G_SPAWN_US, W, H);
        assert(g.a[0].used && fabsf(g.a[0].x - W / 2) >= g.a[0].size);
    }
    one(&g, 720, 800, 400);
    g.turn_only = true;
    g.by_hand = true;
    g.a[0].hp = 1000;
    g.health = 1;
    attacks(&g, now);
    run_for(&g, &now, G_ATTACK_US);
    game_sight(&g, W, H, &x, &y);
    assert(g.over_at && y == H / 2);
    g.a[0].aims_at = now; /* and nothing threatens any more */
    g.a[0].struck = false;
    assert(game_threat(&g, &g.a[0], now + 1000) < 0);
}

/* The reason for it: a drone that hovers with its camera pointing up 15 degrees has nearly everything that
 * stands on the ground below its crosshair, however it turns. */
static void test_hovering(void) {
    const float focal = HORIZON_FOCAL * W;
    const horizon level = horizon_of(0, 0, .2617994f, focal);
    int walkers = 0, reached[2] = { 0, 0 };
    for (uint32_t seed = 1; seed <= 2000; seed++) {
        game g;
        game_init(&g, seed);
        g.spawned = seed % G_KINDS;
        game_horizon(&g, level, true, W, H);
        game_step(&g, 1, W, H);
        game_step(&g, G_SPAWN_US, W, H);
        const g_monster *a = &g.a[0];
        assert(a->used);
        if (G_KIND[a->kind].flies) continue;
        walkers++;
        /* turned towards it: in the middle, as far below the horizon as its distance asks for */
        float x = 0, y = 0;
        horizon_put(level, focal, horizon_slope(level, focal, a->x - W / 2, a->y - H / 2), &x, &y);
        for (int only = 0; only < 2; only++) {
            g.turn_only = only;
            reached[only] += game_aimed(&g, W / 2 + x, H / 2 + y, a->size, W, H);
        }
    }
    assert(walkers > 1500 && reached[0] < walkers / 10 && reached[1] == walkers);
}

/* ---- attacks that can be seen coming ----------------------------------------------------------- */

static void test_threat(void) {
    game g;
    for (int level = 0; level < G_LEVELS; level++)
        for (int kind = 0; kind < 7; kind += 2) { /* a gun, a fireball, a bite */
            uint64_t now = 5000000;
            one(&g, 1000, 300, 400);
            g.level = level;
            g.a[0].kind = kind;
            g.a[0].next_attack = 0;
            game_step(&g, now, W, H);
            const uint64_t began = now;
            assert(g.a[0].aims_at == now && game_threat(&g, &g.a[0], now) == 0);
            float last = -1;
            while (!g.a[0].struck) { /* the ring closes steadily and is closed when it happens */
                const float t = game_threat(&g, &g.a[0], now);
                assert(t > last && t <= 1 && !g.hurt_at && !g.ball[0].used);
                last = t;
                assert(!g.a[0].attack_at == (now - began < G_LEVEL[level].warn));
                game_step(&g, now += STEP, W, H);
            }
            assert(last > .9f && (g.hurt_at || g.ball[0].used) && game_threat(&g, &g.a[0], now) < 0);
            assert(now - began >= G_LEVEL[level].warn + 300000u);
            /* the time it takes to aim is not added to the pause */
            while (g.a[0].attack_at) game_step(&g, now += STEP, W, H);
            const float pause = (float)(g.a[0].next_attack - now + G_LEVEL[level].warn) / 1e6f;
            assert(pause >= 3 * G_LEVEL[level].pause - .01f && pause <= 5 * G_LEVEL[level].pause + .01f);
        }
    assert(G_LEVEL[G_EASY].warn > G_LEVEL[G_NORMAL].warn && G_LEVEL[G_NORMAL].warn > G_LEVEL[G_HARD].warn);
    /* turned away from while it aims: it gives up, for a moment */
    uint64_t now = 5000000;
    one(&g, 1000, 300, 200);
    g.a[0].next_attack = 0;
    game_step(&g, now, W, H);
    game_move(&g, (motion){ 1, 0, 300, 0 }, 4, W, H);
    run_for(&g, &now, 2 * STEP);
    assert(!g.a[0].aims_at && !g.a[0].attack_at && g.a[0].next_attack > now);
    /* so it does when the picture is lost; and it stands still while it aims */
    one(&g, 1000, 300, 200);
    g.walking = true;
    g.a[0].next_attack = 0;
    g.a[0].stride = .5f;
    game_step(&g, now += STEP, W, H);
    game_step(&g, now += STEP, W, H);
    assert(g.a[0].aims_at && g.a[0].stride == 0);
    g.tracking = false;
    game_step(&g, now += STEP, W, H);
    assert(!g.a[0].aims_at);

    /* the ring: amber and wide at first, red and close at the end */
    static uint32_t px[W * H];
    int from[2] = { W, W };
    for (int late = 0; late < 2; late++) {
        one(&g, 720, 540, 200);
        g.a[0].aims_at = 4000000;
        g.a[0].attack_at = late ? 5000000 : 0;
        game_canvas_reset();
        game_draw(&g, late ? 5400000 : 4050000, px, W, H);
        const uint32_t colour = late ? COL_RED : COL_AMBER;
        for (int y = 400; y < 480; y++)
            for (int x = 0; x < 620; x++)
                if (px[y * W + x] == colour && x < from[late]) from[late] = x;
    }
    assert(from[0] < from[1] && from[1] < 620);
}

/* A hit puts a monster off its attack, more or less often; not one that is not about to attack. */
static void test_flinch(void) {
    static const struct {
        int kind, weapon;
    } CASE[] = { { 5, 0 }, { 0, 0 }, { 0, 2 }, { 13, 0 }, { 15, 6 } };
    for (size_t c = 0; c < sizeof CASE / sizeof *CASE; c++) {
        const g_weapon *arm = &G_ARMS[CASE[c].weapon];
        int off = 0;
        enum { TRIES = 3000 };
        for (uint32_t seed = 1; seed <= TRIES; seed++) {
            game g;
            one(&g, 720, 540, 200);
            g.rng = seed * 2654435761u;
            g.a[0].kind = CASE[c].kind;
            g.a[0].hp = 1000;
            g.a[0].aims_at = 5000000;
            g.weapon = CASE[c].weapon;
            g.ammo = 1;
            g.target = 0;
            g.aim_since = 1;
            game_step(&g, 5100000, W, H);
            assert(g.hits == 1);
            off += !g.a[0].aims_at;
            if (!g.a[0].aims_at) assert(g.a[0].next_attack > 5100000 + 1000000);
        }
        const float want = (float)G_KIND[CASE[c].kind].flinch / 256 *
                           (arm->shot_us < 900000 ? (float)arm->shot_us / 900000 : 1);
        assert(fabsf((float)off / TRIES - want) < .03f);
    }
    /* nothing to put off: before, and once it has done its work */
    for (int done = 0; done < 2; done++) {
        game g;
        one(&g, 720, 540, 200);
        g.a[0].kind = 5;
        g.a[0].hp = 1000;
        g.a[0].struck = done;
        g.a[0].attack_at = done ? 5000000 : 0;
        g.target = 0;
        g.aim_since = 1;
        game_step(&g, 5100000, W, H);
        assert(g.hits == 1 && g.a[0].next_attack == G_NEVER && !g.a[0].attack_at == !done);
    }
}

/* Kills in a row without being hit count more and more; a hit taken ends that. */
static void test_row(void) {
    game g;
    uint64_t now = 1000000;
    game_init(&g, 1);
    g.next_spawn = G_NEVER;
    unsigned score = 0;
    for (unsigned n = 1; n <= 16; n++) {
        g.a[0] = peaceful(720, 540, 300, 1);
        g.a[0].max_hp = 3;
        g.a[0].born = 0;
        memset(g.drop, 0, sizeof g.drop);
        while (!g.a[0].died) game_step(&g, now += STEP, W, H);
        const unsigned times = n < 12 ? 1 + n / 3 : 5;
        assert(g.row == n && game_times(&g) == (int)times && g.score - score == G_POINTS * times);
        assert((g.rose_at == now) == (n % 3 == 0 && n <= 12));
        score = g.score;
    }
    g.a[0] = peaceful(100, 100, 150, 3);
    attacks(&g, now);
    run_for(&g, &now, G_ATTACK_US);
    assert(g.hurt_at && g.row == 0 && game_times(&g) == 1 && g.score == score);
    g.row = 7;
    g.health = 1;
    attacks(&g, now);
    run_for(&g, &now, G_ATTACK_US);
    run_for(&g, &now, G_OVER_US + STEP);
    assert(!g.over_at && g.row == 0 && !g.rose_at);
}

/* While the picture is not being followed nobody can dodge: no attack goes on, fireballs hang in the
 * air, and afterwards there is time to find one's way. */
static void test_lost(void) {
    game g;
    uint64_t now = 1000000;
    for (int kind = 0; kind < G_KINDS; kind++) {
        one(&g, 100, 100, 400);
        g.a[0].kind = kind;
        attacks(&g, now);
        game_step(&g, now += STEP, W, H);
        assert(g.a[0].attack_at == now);
        g.tracking = false;
        run_for(&g, &now, 20000000u);
        assert(g.health == G_HEALTH && !g.a[0].attack_at && !g.ball[0].used && !g.dodged);
        g.tracking = true;
        run_for(&g, &now, G_FIND_US - 2 * STEP);
        assert(!g.a[0].attack_at && !g.a[0].aims_at);
        run_for(&g, &now, 3 * STEP);
        assert(g.a[0].aims_at && !g.a[0].attack_at);
    }
    /* the same after a gap in the video, although the picture is followed */
    one(&g, 100, 100, 400);
    attacks(&g, now);
    game_step(&g, now += STEP, W, H);
    assert(g.a[0].attack_at == now);
    game_step(&g, now += 5000000, W, H);
    assert(!g.a[0].attack_at && g.health == G_HEALTH && !g.dodged);
    one(&g, 100, 100, 150);
    /* to a little beside the crosshair, as they fly: the gun would shoot it down otherwise */
    g.ball[0] = (g_ball){ 1200, 300, 720 + .14f * H, 540, now, true, false, PK_S_FIREBALL_HIT };
    run_for(&g, &now, G_BALL_US / 4);
    float x[2], y[2], size[2];
    assert(game_ball(&g, &g.ball[0], now, W, H, &x[0], &y[0], &size[0]));
    g.tracking = false;
    run_for(&g, &now, 3 * G_BALL_US);
    assert(game_ball(&g, &g.ball[0], now, W, H, &x[1], &y[1], &size[1]));
    assert(fabsf(x[0] - x[1]) < .01f && fabsf(y[0] - y[1]) < .01f && g.health == G_HEALTH);
    g.tracking = true;
    run_for(&g, &now, G_BALL_US);
    assert(!g.ball[0].used && g.health == G_HEALTH - 20);
}

/* A hit monster stands still for a moment, longer after a strong shot, and bursts only then. */
static void test_hit_stop(void) {
    game g;
    uint64_t stop[2];
    for (int strong = 0; strong < 2; strong++) {
        one(&g, 720, 540, 300);
        g.weapon = strong ? 6 : 2; /* the railgun, the chaingun */
        g.ammo = 3;
        g.a[0].hp = g.a[0].max_hp = 1000;
        uint64_t now = 1000000;
        while (!g.hits) game_step(&g, now += STEP, W, H);
        const g_monster *a = &g.a[0];
        stop[strong] = a->stop_us;
        assert(a->hit_at == now && game_still(a, now) == now);
        assert(game_still(a, now + a->stop_us - 1) == now &&
               game_still(a, now + a->stop_us) == now + a->stop_us);
        assert(draw_bob(a, 0, now) == 0 && draw_bob(a, 0, now + 700000) == 0); /* it stands on the ground */
        g_monster soul = *a; /* what flies goes up and down, but not while it stands still */
        soul.kind = 5;
        const float bob = draw_bob(&soul, 0, now);
        assert(draw_bob(&soul, 0, now + a->stop_us - 1) == bob &&
               draw_bob(&soul, 0, now + a->stop_us + 90000) != bob);
        assert(draw_frame(a, 0, now) == draw_frame(a, 0, now + a->stop_us - 1));
    }
    assert(stop[0] >= 30000 && stop[0] < stop[1] && stop[1] <= 120000);
    /* killed: the whole monster first, then what becomes of it; gone when the slot is given up */
    g_monster dead = peaceful(720, 540, 300, 0);
    dead.hit_at = dead.shown_hit = dead.died = 5000000;
    dead.stop_us = stop[1];
    uint32_t *px = calloc(W * H, 4), *later = calloc(W * H, 4);
    draw_monster((surface){ px, W, H, NULL }, &dead, 0, dead.died + stop[1] - 1, ART_FRONT, false);
    g_monster alive = dead;
    alive.died = 0;
    draw_monster((surface){ later, W, H, NULL }, &alive, 0, dead.died + stop[1] - 1, ART_FRONT, false);
    assert(!memcmp(px, later, (size_t)W * H * 4));
    memset(px, 0, (size_t)W * H * 4);
    draw_monster((surface){ px, W, H, NULL }, &dead, 0, dead.died + stop[1], ART_FRONT, false);
    assert(memcmp(px, later, (size_t)W * H * 4) != 0);
    memset(px, 0, (size_t)W * H * 4);
    draw_monster((surface){ px, W, H, NULL }, &dead, 0, dead.died + G_DEATH_US, ART_FRONT, false);
    for (int i = 0; i < W * H; i++) assert(!px[i]);
    free(px);
    free(later);
}

/* the time played, without the times in which there was no video */
static void test_played(void) {
    game g;
    uint64_t now = 1000000;
    one(&g, 100, 100, 150);
    game_step(&g, now, W, H);
    run_for(&g, &now, 5000000u);
    const uint64_t before = g.played;
    assert(before > 4900000u && before < 5100000u);
    game_step(&g, now += 60000000u, W, H);
    assert(g.played == before);
    g.over_at = now;
    run_for(&g, &now, G_OVER_US / 2);
    assert(g.played == before && g.over_at); /* stands still while it is shown */
    run_for(&g, &now, G_OVER_US);
    assert(!g.over_at && g.played < G_OVER_US);
}

/* the highest score is kept for the easiest level a round was played at */
static void test_best(void) {
    game g;
    uint64_t now = 1000000;
    one(&g, 720, 540, 200);
    g.level = G_HARD;
    g.best[G_NORMAL] = 500, g.best[G_HARD] = 800;
    game_step(&g, now += STEP, W, H);
    assert(g.easiest == G_HARD); /* nothing scored yet: the level may still go up */
    g.score = 600;
    assert(!game_note_best(&g) && g.best[G_HARD] == 800);
    g.level = G_NORMAL;
    game_step(&g, now += STEP, W, H);
    g.level = G_HARD;
    game_step(&g, now += STEP, W, H);
    assert(g.easiest == G_NORMAL);
    attacks(&g, now), g.by_hand = true, g.health = 1, g.a[0].hp = g.a[0].max_hp = 1000;
    game_step(&g, now += STEP, W, H);
    run_for(&g, &now, G_ATTACK_US);
    assert(g.over_at && g.beaten && g.best[G_NORMAL] == 600 && g.best[G_HARD] == 800);
    run_for(&g, &now, G_OVER_US + STEP);
    assert(!g.over_at && !g.beaten && g.easiest == G_HARD && g.best[G_NORMAL] == 600);
}

/* every weapon with its shot, reload and banner, every monster living, attacking and dying, stays
 * inside the card; the weapons look different */
static void test_pictures(void) {
    game g;
    uint32_t *a = malloc((size_t)W * H * 4), *b = malloc((size_t)W * H * 4);
    for (int weapon = 0; weapon < G_WEAPONS; weapon++) {
        one(&g, 720, 540, 300);
        g.a[0].kind = weapon;
        g.a[0].hit_at = 2990000;
        g.weapon = weapon;
        g.ammo = G_ARMS[weapon].mag;
        g.shots = 1;
        g.shot_at = 3000000;
        g.unlocked_at = 2000000;
        game_canvas_reset();
        game_draw(&g, 3020000, a, W, H);
        assert(!weapon || memcmp(a, b, (size_t)W * H * 4));
        memcpy(b, a, (size_t)W * H * 4);
        for (uint64_t t = 3000000; t <= 4600000; t += 100000) game_draw(&g, t, a, W, H); /* pump, saw idle */
        g.reload_at = 5000000;
        for (uint64_t t = 5000000; t <= 7500000; t += 250000) game_draw(&g, t, a, W, H);
        g.reload_at = 0;
        g.unlocked_at = 8000000;
        g.shot_at = 8000000;
        for (uint64_t t = 8000000; t <= 8500000; t += 50000)
            game_draw(&g, t, a, W, H); /* the next one rises */
    }
    for (int kind = 0; kind < G_KINDS; kind++) {
        one(&g, 40, 1060, 700);
        g.a[0].kind = kind;
        g.a[0].born = 1000000;
        g.a[0].attack_at = 1500000;
        for (uint64_t t = 1000000; t <= 2200000; t += 150000) game_draw(&g, t, a, W, H); /* fog, attack */
        g.a[0].x = 720;
        g.a[0].y = 540;
        g.a[0].attack_at = 0;
        for (int blown = 0; blown < 2; blown++) {
            g.a[0].died = 3000000;
            g.a[0].blown = blown;
            for (uint64_t t = 3000000; t <= 4000000; t += 100000) game_draw(&g, t, a, W, H);
        }
    }
    /* things, the red edge and the end */
    one(&g, 720, 540, 200);
    g.ball[0] = (g_ball){ 100, 100, 720, 540, 1000000, true, false, PK_S_FIREBALL_HIT };
    g.ball[1] = (g_ball){ 1430, 10, 720, 540, 1000000, true, true, PK_S_FIREBALL_HIT };
    for (int i = 0; i < G_DROPS; i++)
        g.drop[i] = (g_drop){ .x = 1400 - i * 700,
                              .y = 1070,
                              .size = 150,
                              .born = 1000000,
                              .aimed = 1100000,
                              .used = true,
                              .health = i == 0,
                              .pool = i };
    g.hurt_at = 2000000;
    game_canvas_reset();
    game_draw(&g, 2000000, a, W, H);
    assert(a[10 * W + 700] >> 24 && a[(H / 2) * W + 10] >> 24); /* red at the edges */
    memcpy(b, a, (size_t)W * H * 4);
    g.over_at = 2000000;
    g.health = 0;
    game_draw(&g, 2500000, a, W, H);
    assert(memcmp(a, b, (size_t)W * H * 4));
    uint64_t us[3];
    game_draw_times(us);
    assert(us[0] > 0 && us[2] > 0);
    free(a);
    free(b);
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
    const size_t bar = (size_t)(H - 72) * W, ammo = W - 396 + 24;
    game g;
    one(&g, 400, 400, 200);
    g.tracking = true;
    g.score = 1200;
    g.ammo = 5;
    g.shots = 1;
    g.shot_at = 2000000;
    g.health = 60;
    g.a[1] = peaceful(1000, 450, 150, 3);
    g.a[2] = peaceful(-200, 600, 150, 3);
    game_canvas_reset();
    game_draw(&g, 2000000, px, W, H);
    save(px);
    assert(px[58 * W + 60] == 0xFF3DFFA2u);                              /* tracking light */
    assert(px[600 * W + 14] == 0xFFFF3B5Cu);                             /* arrow to the monster outside */
    assert(px[bar + 70] == 0xFF3DFFA2u && px[bar + 360] == 0xFF2A3440u); /* health, 60 of 100 */
    assert(px[bar + ammo + 10] == G_ARMS[0].colour && px[bar + ammo + 300] == 0xFF2A3440u); /* 5 of 8 */
    g.tracking = false;
    g.reload_at = 2000000;
    g.ammo = 0;
    g.health = 20;
    game_draw(&g, 2000000 + G_ARMS[0].reload_us / 2, px, W, H);
    assert(px[58 * W + 60] == 0xFFFF3B5Cu && px[bar + 70] == 0xFFFF3B5Cu); /* lost, and nearly dead */
    assert(px[bar + ammo + 6] == 0xFFFFC043u);                             /* reload bar, half full */
    assert(px[bar + ammo + 290] == 0xFF2A3440u);
    game_draw(&g, 2000000 + 9 * G_ARMS[0].reload_us, px, W, H); /* late: bar stays inside */
    /* growing, dying, partly or wholly outside: nothing is written beyond the card */
    g.a[0] = peaceful(-50, 1100, 900, 3);
    g.a[1] = peaceful(1460, -20, 900, 3);
    g.a[1].died = 2000000;
    g.a[1].blown = true;
    g.a[2] = peaceful(700, 5000, 10, 3);
    g.a[2].born = 2000000;
    g.score = 4294967295u;
    game_draw(&g, 2000000 + 100000, px, W, H);
    free(px);
}

/* however many digits the score has, they stay clear of the word before them */
static void test_long_score(void) {
    uint32_t *px = malloc((size_t)W * H * 4);
    game g;
    one(&g, 200, 700, 100);
    for (int digits = 0; digits < 2; digits++) {
        g.score = digits ? 4294967295u : 12345;
        game_canvas_reset();
        game_draw(&g, 1000000, px, W, H);
        /* the word ends 21 px left of the middle, the number begins 15 px left of it */
        for (int y = 44; y < 86; y++)
            for (int x = W / 2 - 20; x < W / 2 - 16; x++) assert(px[y * W + x] == px[84 * W + W / 2 - 20]);
    }
    free(px);
}

/* drawing only what changed gives the same picture, on the canvas and on the card, as drawing all */
static void test_partial(void) {
    uint32_t *a = malloc((size_t)W * H * 4), *b = malloc((size_t)W * H * 4);
    const size_t len = sizeof(tg_popup_hdr) + (size_t)W * H * 4;
    tg_popup_hdr *part = calloc(1, len), *full = calloc(1, len);
    part->w = full->w = W;
    part->h = full->h = H;
    game g;
    game_init(&g, 9);
    g.tracking = true;
    uint64_t now = 1000000;
    game_canvas_reset();
    for (int i = 0; i < 120; i++, now += 90000u) {
        game_move(&g, (motion){ 1, 0, i % 40 < 20 ? 9.0f : -9.0f, 1 }, 2, W, H);
        game_step(&g, now, W, H);
        if (i == 30) g.a[0] = peaceful(720, 540, 220, HP);
        game_draw(&g, now, a, W, H);
        card_write_tiles(part, a, game_changed());
        if (i % 7) continue;
        tg_popup_write_card(full, a, W, 0);
        assert(!memcmp(tg_popup_pixels(part), tg_popup_pixels(full), (size_t)W * H * 4));
        memcpy(b, a, (size_t)W * H * 4);
        game_canvas_reset();
        game_draw(&g, now, a, W, H);
        assert(!memcmp(a, b, (size_t)W * H * 4)); /* no leftovers of earlier pictures */
    }
    assert(g.shots > 0);
    const uint32_t seq = part->seq;
    static uint8_t none[GFX_TILES];
    card_write_tiles(part, a, none);
    assert(part->seq == seq);
    free(a);
    free(b);
    free(part);
    free(full);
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
    assert(!game_changed()[(H - 40) / GFX_TILE * cols + W / 2 / GFX_TILE]); /* the resting gun */
    assert(tiles > 0 && tiles < cols * ((H + GFX_TILE - 1) / GFX_TILE) / 2);
    g.score = 700; /* the score, and nothing else */
    game_draw(&g, 1000000, a, W, H);
    assert(game_changed()[60 / GFX_TILE * cols + W / 2 / GFX_TILE]);
    assert(!game_changed()[(H - 100) / GFX_TILE * cols + 60 / GFX_TILE]); /* health */
    uint32_t *b = malloc((size_t)W * H * 4);
    memcpy(b, a, (size_t)W * H * 4);
    game_canvas_reset();
    game_draw(&g, 1000000, a, W, H);
    assert(!memcmp(a, b, (size_t)W * H * 4));
    /* the small gun covers less */
    g.small_gun = true;
    game_draw(&g, 1000000, b, W, H);
    long big = 0, small = 0;
    for (size_t y = H - 400; y < H - 210; y++)
        for (size_t x = 420; x < 1020; x++) {
            big += a[y * W + x] >> 24 != 0;
            small += b[y * W + x] >> 24 != 0;
        }
    assert(big > small);
    free(a);
    free(b);
}

/* each readout is drawn again on its own, and the picture stays that of drawing everything */
/* the name of every weapon stays in its field */
static void test_names(void) {
    uint32_t *px = malloc((size_t)W * H * 4);
    game g;
    game_init(&g, 1);
    for (g.weapon = 0; g.weapon < G_WEAPONS; g.weapon++) {
        game_canvas_reset();
        game_draw(&g, 5000000, px, W, H);
        int written = 0;
        for (int y = H - 200; y < H - 150; y++) {
            for (int x = W - 396; x < W - 36; x++) written += px[y * W + x] == G_ARMS[g.weapon].colour;
            for (int x = W - 34; x < W; x++) assert(!(px[y * W + x] >> 24));
        }
        assert(written > 100);
    }
    free(px);
}

static void test_hud_fields(void) {
    enum { CROSS = 2 }; /* game_redrawn: 1 is the gun */
#define FIELD(f) (1u << (2 + (f)))
    enum { STEPS = 32 };
    uint32_t *a = malloc((size_t)W * H * 4), *seen[STEPS], *b = malloc((size_t)W * H * 4);
    game g, at[STEPS];
    unsigned redone[STEPS];
    one(&g, 400, 400, 200);
    g.tracking = true;
    g.health = 80;
    g.ammo = 8;
    const uint64_t now = 5000000;
    game_canvas_reset();
    game_draw(&g, now, a, W, H);
    for (int i = 0; i < STEPS; i++) {
        switch (i) {
        case 0: break; /* nothing changes */
        case 1: g.tracking = false; break;
        case 2: g.score = 1234; break;
        case 3: g.health = 7; break;
        case 4: g.ammo = 1; break;
        case 5:
            g.target = 0;
            g.aim_since = now;
            break;
        case 6: g.unlocked_at = now - 500000; break; /* banner: NEW WEAPON */
        case 7:
            g.took_at = now - 1000;
            g.took_health = true;
            break;
        case 8: g.unlocked_at = 0; break;
        case 9:
            g.took_at = 0;
            g.target = -1;
            break;
        case 10: g.over_at = now; break; /* game over: no gun */
        case 11: g.over_at = 0; break;
        case 12: g.small_gun = true; break;
        case 14: g.dodged_at = now - 1000; break; /* DODGED */
        case 15: g.over_at = now; break;
        case 16: g.beaten = true; break; /* NEW BEST */
        case 17:                         /* a sound recording begins: the white square and SOUND REC */
            g.over_at = 0;
            g.unlocked_at = now; /* with the banner up too */
            g.marked_at = now;
            break;
        case 18: g.marked_at = now - G_MARK_US; break; /* the square is gone, the word is not */
        case 19: g.marked_at = now - G_NOTE_US; break;
        case 20: /* the second round begins: ROUND 2 */
            g.unlocked_at = 0;
            g.spawned = G_KINDS + 1;
            g.round_at = now - 1000;
            break;
        case 21: g.round_at = now - G_ROUND_US; break;
        case 22: /* game over with results: 3:07 */
            g.over_at = now;
            g.kills = 18;
            g.played = 187000000u;
            break;
        case 23: g.over_at = 0; break;
        case 24: /* kills count twice now */
            g.row = 3;
            g.rose_at = now - 1000;
            break;
        case 25: g.rose_at = now - G_NOTE_US; break;
        case 26: g.row = 0; break;
        case 27: /* the list of flight data */
            g.check = CHECK_SHOWN | CHECK_ASK_TILT | CHECK_OSD | CHECK_TILT | CHECK_HEADING;
            break;
        case 28: g.check = CHECK_SHOWN | CHECK_ASK_TILT; break;
        case 29: g.check = CHECK_SHOWN | CHECK_ASK_TILT | CHECK_ASK_SWITCHES | CHECK_OSD | CHECK_TILT; break;
        case 30: /* the sight has gone down to a monster, the gun with it */
            g.check = 0;
            g.weapon = 0;
            g.ammo = 8;
            g.a[0].x = 720, g.a[0].y = 740;
            g.turn_only = true;
            g.target = 0;
            g.slid = 1, g.sight = 200;
            break;
        case 31: g.slid = 0; break;
        case 13:
            g.weapon = 12;
            g.ammo = 0;
            break; /* the big saw: no ammunition */
        }
        static uint32_t before[1440 * 1080];
        memcpy(before, a, sizeof before);
        game_draw(&g, now, a, W, H);
        redone[i] = game_redrawn();
        const int cols = (W + GFX_TILE - 1) / GFX_TILE;
        for (int y = 0; y < H; y++) /* every pixel that differs is reported */
            for (int x = 0; x < W; x++)
                if (before[y * W + x] != a[y * W + x])
                    assert(game_changed()[y / GFX_TILE * cols + x / GFX_TILE]);
        at[i] = g;
        seen[i] = malloc((size_t)W * H * 4);
        memcpy(seen[i], a, (size_t)W * H * 4);
    }
    assert(redone[0] == 0);
    assert(redone[1] == FIELD(HUD_TRACK));
    assert(redone[2] == FIELD(HUD_SCORE));
    assert(redone[3] == FIELD(HUD_HEALTH));
    assert(redone[4] == FIELD(HUD_WEAPON));
    assert(redone[5] == CROSS);
    assert(redone[14] == FIELD(HUD_CENTRE));
    for (int y = 36; y < 176; y++) /* nothing covers the square */
        for (int x = W - 176; x < W - 36; x++) {
            const size_t p = (size_t)y * W + (size_t)x;
            assert(seen[17][p] == 0xFFFFFFFFu && seen[18][p] == seen[16][p]);
        }
    assert(redone[18] == 0 && (redone[17] & FIELD(HUD_CENTRE)) && (redone[19] & FIELD(HUD_CENTRE)));
    assert(redone[20] == FIELD(HUD_CENTRE) && redone[21] == FIELD(HUD_CENTRE) &&
           memcmp(seen[20], seen[21], (size_t)W * H * 4) != 0);
    /* the results are above the crosshair and do not touch it */
    int written = 0;
    for (int y = 354; y < 450; y++)
        for (int x = W / 2 - 200; x < W / 2 + 200; x++) written += seen[22][y * W + x] == COL_AMBER;
    assert(written > 100);
    for (int y = 480; y < 600; y++)
        for (int x = W / 2 - 60; x < W / 2 + 60; x++) assert(seen[22][y * W + x] == seen[23][y * W + x]);
    assert(redone[24] == (FIELD(HUD_SCORE) | FIELD(HUD_CENTRE)) && redone[25] == FIELD(HUD_CENTRE) &&
           redone[26] == FIELD(HUD_SCORE));
    for (int i = 27; i < 30; i++)
        assert((redone[i] & FIELD(HUD_CENTRE)) && memcmp(seen[i], seen[i - 1], (size_t)W * H * 4) != 0);
    /* the crosshair is where the sight is, and nowhere else; the gun does not cover it */
    assert((redone[30] & CROSS) && (redone[31] & CROSS));
    assert(seen[30][740 * W + 720] == COL_RED && !(seen[30][540 * W + 720] >> 24));
    assert(seen[31][540 * W + 720] == COL_RED && seen[31][740 * W + 720] != COL_RED);
    assert((redone[16] & FIELD(HUD_CENTRE)) && memcmp(seen[15], seen[16], (size_t)W * H * 4));
    for (int i = 0; i < STEPS; i++) {
        game_canvas_reset();
        game_draw(&at[i], now, b, W, H);
        assert(!memcmp(seen[i], b, (size_t)W * H * 4)); /* the same as drawing everything */
        free(seen[i]);
    }
    free(a);
    free(b);
#undef FIELD
}

static void test_testcard(void) {
    static uint32_t px[640 * 360];
    game_draw_testcard(px, 640, 360);
    assert(px[0] == 0xFFC2255Cu && px[640 * 360 - 1] == 0xFFC2255Cu);
    assert(px[30 * 640 + 30] == 0xFF101418u && px[180 * 640 + 320] == 0xFFFFD43Bu);
    game_draw_waiting(px, 640, 360); /* three lines of writing, with space around them */
    int written = 0;
    for (int y = 0; y < 360; y++)
        for (int x = 0; x < 640; x++) {
            const bool ground = px[y * 640 + x] == 0xD8101418u;
            written += !ground;
            assert(ground || (x > 40 && x < 600 && y > 40 && y < 320));
        }
    assert(written > 3000);
}

/* sideways movement for `n` pictures of `us`, `px` card px each */
static void fly(game *g, uint64_t *now, float px, int n, uint64_t us) {
    for (int i = 0; i < n; i++) {
        game_move(g, (motion){ 1, 0, px / 4, 0 }, 4, W, H);
        *now += us;
        game_step(g, *now, W, H);
    }
}

static void test_turn(void) {
    static const uint64_t RATE[] = { 33000, 130000 }; /* fast and slow picture rates */
    for (int r = 0; r < 2; r++) {
        const uint64_t us = RATE[r];
        const float per = (float)us / 1e6f * W; /* px per picture at 1 width/s */
        const int sec = (int)(1000000 / us) + 1;
        game g;
        game_init(&g, 1);
        g.next_spawn = G_NEVER;
        uint64_t now = 1000000;
        game_step(&g, now, W, H);
        fly(&g, &now, 0, sec, us);
        assert(g.view == ART_FRONT);
        fly(&g, &now, .3f * per, sec, us); /* scene goes right: the drone flies left */
        assert(g.view == ART_LEFT);
        fly(&g, &now, .5f * per, sec, us); /* faster: from the side */
        assert(g.view == ART_LEFT_SIDE);
        fly(&g, &now, .33f * per, sec, us); /* a little slower: still */
        assert(g.view == ART_LEFT_SIDE);
        fly(&g, &now, .2f * per, sec, us);
        assert(g.view == ART_LEFT);
        fly(&g, &now, 0, 2 * sec, us);
        assert(g.view == ART_FRONT);
        fly(&g, &now, -.3f * per, sec, us);
        assert(g.view == ART_RIGHT);
        fly(&g, &now, -.6f * per, sec, us);
        assert(g.view == ART_RIGHT_SIDE);
        int before = 4,
            seen = 0; /* over to the other side: every view in between is seen, one after the other */
        static const int PLACE[] = {
            [ART_LEFT_SIDE] = 0, [ART_LEFT] = 1, [ART_FRONT] = 2, [ART_RIGHT] = 3, [ART_RIGHT_SIDE] = 4
        };
        for (int i = 0; i < 2 * sec; i++) {
            fly(&g, &now, .6f * per, 1, us);
            assert(PLACE[g.view] == before || PLACE[g.view] == before - 1);
            seen += PLACE[g.view] != before;
            before = PLACE[g.view];
        }
        assert(g.view == ART_LEFT_SIDE && seen == 4);
        fly(&g, &now, 0, 2 * sec, us);
        for (int i = 0; i < 4 * sec; i++) { /* jitter and slow drift do not turn them */
            fly(&g, &now, (i & 1 ? .3f : -.3f) * per, 1, us);
            assert(us > 50000 || g.view == ART_FRONT);
        }
        fly(&g, &now, 0, 2 * sec, us);
        fly(&g, &now, .03f * per, 2 * sec, us);
        assert(g.view == ART_FRONT);
        g.turning = -1;
        fly(&g, &now, .3f * per, sec, us);
        assert(g.view == ART_RIGHT);
        g.turning = 0;
        fly(&g, &now, .4f * per, sec, us);
        assert(g.view == ART_FRONT);
    }
}

/* The walk: a few steps, a rest, never far, from the side while it goes; not while it attacks or is hit. */
static void test_walk(void) {
    for (int kind = 0; kind < 9; kind += 8) { /* a zombie, and one that flies */
        game g;
        one(&g, 500, 700, 200);
        g.a[0].kind = kind;
        g.walking = g.tracking = true;
        game_horizon(&g, (horizon){ 100, .2f }, false, W, H);
        g.a[0].slope = 0;
        game_place(&g, 3, 9, motion_still(), false, 4, W, H);
        uint64_t now = 1000000;
        int walked = 0, stood = 0, sides = 0;
        const float below = horizon_below(g.skyline, g.a[0].x - W / 2, g.a[0].y - H / 2);
        float went = 0, last = 0;
        for (int i = 0; i < 3000; i++) {
            const g_monster was = g.a[0];
            game_step(&g, now += STEP, W, H);
            const g_monster *a = &g.a[0];
            went += game_went(&g.a[0]);
            assert(hypotf(a->x - was.x, a->y - was.y) < 6 && fabsf(a->strayed) < 1.7f);
            assert((a->stride != 0) == (a->x != was.x));
            /* over the ground: as far below the horizon as before, and the remembered view goes along */
            assert(fabsf(horizon_below(g.skyline, a->x - W / 2, a->y - H / 2) - below) < 1);
            assert(fabsf(a->x - a->home[3].x) < .1f && fabsf(a->y - a->home[3].y) < .1f);
            const g_monster shown = game_seen(&g, a, W, H);
            assert(shown.standing == (a->stride == 0 && !kind));
            walked += a->stride != 0;
            stood += a->stride == 0;
            sides += a->stride * last < 0;
            if (a->stride != 0) last = a->stride;
            if (a->stride != 0 && now > a->walk_until - 200000)
                assert(g.view == (a->stride > 0 ? ART_RIGHT_SIDE : ART_LEFT_SIDE));
        }
        assert(walked > 500 && stood > 1000 && sides > 5 && fabsf(went - g.a[0].strayed) < .01f &&
               !game_went(&g.a[0]));
        /* an attack stops it, and so does a hit or a lost picture */
        while (g.a[0].stride == 0) game_step(&g, now += STEP, W, H);
        g.a[0].hit_at = now;
        game_step(&g, now += STEP, W, H);
        assert(g.a[0].stride == 0);
        while (g.a[0].stride == 0) game_step(&g, now += STEP, W, H);
        g.tracking = false;
        game_step(&g, now += STEP, W, H);
        assert(g.a[0].stride == 0);
        g.walking = false;
        g.tracking = true;
        const float x = g.a[0].x;
        for (int i = 0; i < 200; i++) game_step(&g, now += STEP, W, H);
        assert(g.a[0].x == x && !game_seen(&g, &g.a[0], W, H).standing);
    }
    /* standing it shifts from one leg to the other, walking it takes four different steps */
    g_monster a = peaceful(500, 500, 200, 3);
    unsigned steps = 0, rest = 0;
    for (uint64_t t = 5000000; t < 9000000; t += 20000) {
        a.standing = false;
        steps |= 1u << draw_frame(&a, 0, t);
        a.standing = true;
        rest |= 1u << draw_frame(&a, 0, t);
    }
    assert(steps == 15 && rest == 3);
}

/* What flies has its shadow on the ground below it: where a walker of its size would stand, however high it is,
 * and it does not go up and down with it. */
static void test_flyer(void) {
    for (int n = 5; n < 18; n += n == 5 ? 3 : n == 8 ? 2 : 8) {
        game g;
        game_init(&g, 11);
        g.spawned = (unsigned)n;
        game_horizon(&g, (horizon){ 100, 0 }, true, W, H);
        game_step(&g, 1, W, H);
        game_step(&g, G_SPAWN_US, W, H);
        g_monster *a = &g.a[0];
        assert(G_KIND[a->kind].flies);
        const float plain = a->size / G_KIND[a->kind].scale;
        float x, y, rx, ry;
        assert(game_shadow(&g, a, W, H, &x, &y, &rx, &ry));
        assert(fabsf(x - a->x) < .1f && fabsf(y - (H / 2 + 100 + G_EYE * plain)) < .5f && rx > ry && ry > 3);
        /* the look-ahead takes it along */
        g.led = true;
        g.lead = (motion){ 1, 0, 40, -10 };
        float x2, y2;
        game_shadow(&g, a, W, H, &x2, &y2, &rx, &ry);
        assert(fabsf(x2 - x - 40) < .1f && fabsf(y2 - y + 10) < .1f);
        g.led = false;
        /* drawn below the horizon, also when the monster itself is on the plane, and gone with it */
        static uint32_t card[W * H];
        g.on_plane = true;
        const uint64_t now = G_SPAWN_US + 1000000;
        game_canvas_reset();
        game_draw(&g, now, card, W, H);
        const uint32_t dark = card[(int)y * W + (int)x];
        assert(dark >> 24 > 60 && dark >> 24 < 130 && !(dark & 0xFFFFFF));
        g.on_plane = false;
        game_draw(&g, now, card, W, H);
        assert(card[(int)y * W + (int)x] == dark);
        a->died = a->hit_at = now;
        game_draw(&g, now + G_DEATH_US - 1000, card, W, H);
        assert(card[(int)y * W + (int)x] >> 24 < 5);
        /* one that walks has its own */
        a->kind = 0;
        assert(!game_shadow(&g, a, W, H, &x, &y, &rx, &ry));
    }
}

/* The monster is moved to where the ground is seen. */
static void test_stand(void) {
    game g;
    one(&g, 700, 700, 200);
    game_horizon(&g, (horizon){ 100, 0 }, true, W, H);
    game_place(&g, 1, 4, motion_still(), false, 4, W, H);
    float x, y, x2, y2;
    game_ground(&g, &g.a[0], &x, &y);
    assert(x == 700 && fabsf(y - (700 + G_KIND[0].feet * 200)) < .01f);
    game_stand(&g, &g.a[0], 30, -8, 1.1f, false, 1, W, H);
    game_ground(&g, &g.a[0], &x2, &y2);
    assert(fabsf(x2 - x - 30) < .01f && fabsf(y2 - y + 8) < .01f && fabsf(g.a[0].size - 220) < .01f);
    assert(!g.a[0].home[1].serial && g.a[0].ox == 0); /* noted anew the next time */
    /* and it stays there against the horizon */
    const float at = g.a[0].y;
    game_horizon(&g, g.skyline, true, W, H);
    assert(fabsf(g.a[0].y - at) < .1f);
    /* softly after a gap: first shown where it was */
    game_shown(&g, &g.a[0], W, H, &x, &y);
    game_stand(&g, &g.a[0], 50, 20, 1, true, -1, W, H);
    game_shown(&g, &g.a[0], W, H, &x2, &y2);
    assert(fabsf(x2 - x) < .01f && fabsf(y2 - y) < .01f && fabsf(g.a[0].ox + 50) < .01f);
}

/* The size limit: what is shown and aimed at is limited, the world keeps the true size. */
static void test_size_limit(void) {
    game g;
    game_init(&g, 7);
    g.a[0] =
        (g_monster){ .x = W / 2, .y = H / 2, .size = 400, .born = 1, .hp = 3, .max_hp = 3, .used = true };
    assert(game_seen(&g, &g.a[0], W, H).size == 400); /* 0: no limit */
    g.max_share = 0.5f;
    assert(game_seen(&g, &g.a[0], W, H).size == 400);
    for (int i = 0; i < 20; i++) game_move(&g, (motion){ 1.1f, 0, 0, 0 }, 1, W, H); /* fly towards it */
    assert(g.a[0].size == H && game_seen(&g, &g.a[0], W, H).size == H / 2);
    g.led = true;
    g.lead = (motion){ 1.2f, 0, 0, 0 };
    assert(game_seen(&g, &g.a[0], W, H).size == H / 2);
    g.led = false;
    for (int i = 0; i < 6; i++) game_move(&g, (motion){ 1 / 1.1f, 0, 0, 0 }, 1, W, H); /* and back */
    assert(g.a[0].size > H / 2 && game_seen(&g, &g.a[0], W, H).size == H / 2);
}

/* Soft correction: a recognised monster glides to its noted place; aim and picture go together. */
static void test_soft(void) {
    const motion still = motion_still();
    for (int soft = 0; soft < 2; soft++) {
        game g;
        game_init(&g, 7);
        g.soft = soft;
        g.next_spawn = G_NEVER;
        g.a[0] =
            (g_monster){ .x = 700, .y = 500, .size = 200, .born = 1, .hp = 99, .max_hp = 99, .used = true };
        game_place(&g, 0, 5, still, false, 1, W, H); /* noted */
        uint64_t now = 1000000;
        game_step(&g, now, W, H);
        g.a[0].x = 800;
        g.a[0].size = 240;                             /* drifted */
        game_place(&g, 0, 5, still, true, 1, W, H);    /* recognised */
        assert(g.a[0].x == 700 && g.a[0].size == 200); /* the world is right at once */
        if (!soft) {
            assert(g.a[0].ox == 0 && game_seen(&g, &g.a[0], W, H).x == 700);
            continue;
        }
        g_monster s = game_seen(&g, &g.a[0], W, H);
        assert(s.x == 800 && s.size == 240 && s.ox == 0); /* but shown where it was */
        game_step(&g, now += 80000, W, H);                /* half of it after 80 ms */
        s = game_seen(&g, &g.a[0], W, H);
        assert(fabsf(s.x - 750) < .1f && fabsf(s.size - 220) < .1f);
        for (int i = 0; i < 20; i++) game_step(&g, now += 33000, W, H);
        assert(g.a[0].ox == 0 && g.a[0].os == 0 && game_seen(&g, &g.a[0], W, H).x == 700);
        g.a[0].x = 1200; /* too far to glide */
        game_place(&g, 0, 5, still, true, 1, W, H);
        assert(g.a[0].ox == 0 && game_seen(&g, &g.a[0], W, H).x == 700);
        g.a[0].x = 800; /* switched off on the way */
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
    g.a[0] = (g_monster){ .x = 700, .y = 500, .size = 200, .used = true };
    float dx, dy;
    const motion right = { 1, 0, 30, 0 };
    game_late(&g, &g.a[0], right, 1, W, H, &dx, &dy); /* no look-ahead: just the movement */
    assert(dx == 30 && dy == 0);
    g.led = true;
    g.lead = (motion){ 1, 0, 40, 0 };
    game_late(&g, &g.a[0], right, .25f, W, H, &dx, &dy); /* 30 known now instead of 30 of the 40 guessed */
    assert(fabsf(dx - 0) < 1e-3f);
    game_late(&g, &g.a[0], (motion){ 1, 0, 900, -900 }, 0, W, H, &dx, &dy);
    assert(dx == W / 10 && dy == -W / 10);
}

/* the feet are where the table of the kinds says: the lowest cubes of the walking pictures */
static void test_feet(void) {
    static uint32_t cell[PK_GRID * PK_GRID];
    int flying = 0;
    for (int kind = 0; kind < G_KINDS; kind++) {
        int low = 0;
        for (int view = ART_FRONT; view <= ART_RIGHT_SIDE; view++)
            for (int frame = 0; frame < 4; frame++) {
                art_cells(kind, view, frame, cell);
                for (int i = 0; i < PK_GRID * PK_GRID; i++)
                    if (cell[i] >> 24 && i / PK_GRID + 1 > low) low = i / PK_GRID + 1;
            }
        const float feet =
            ((float)low - PK_GRID / 2.0f) * ART_CUBE / ART_SIDE * 1.1f; /* drawn a tenth larger */
        if (fabsf(feet - G_KIND[kind].feet) > .035f)
            printf("%s: feet %.2f, table %.2f\n", G_KIND[kind].name, (double)feet, (double)G_KIND[kind].feet);
        assert(fabsf(feet - G_KIND[kind].feet) <= .035f);
        flying += G_KIND[kind].flies;
    }
    assert(flying == 3);
}

/* how far the feet are below the horizon, px */
static float feet_below(const game *g, const g_monster *a) {
    return horizon_below(g->skyline, a->x - W / 2, a->y - H / 2) + G_KIND[a->kind].feet * a->size;
}

/* new monsters: what walks stands below the horizon, the nearer the lower, what flies is above it; all in
 * the picture and none under the crosshair, wherever the horizon is */
static void test_ground(void) {
    static const float DROP[] = { -900, -300, 0, 80, 134, 250, 500, 1200 }, LEAN[] = { 0, .3f, -.8f };
    for (size_t d = 0; d < sizeof DROP / sizeof *DROP; d++)
        for (int l = 0; l < 3; l++)
            for (int n = 0; n < 3 * G_KINDS; n++) {
                game g;
                game_init(&g, (uint32_t)n + 1);
                g.spawned = (unsigned)n;
                game_horizon(&g, (horizon){ DROP[d], LEAN[l] }, true, W, H);
                game_step(&g, 1, W, H);
                game_step(&g, G_SPAWN_US, W, H);
                const g_monster *a = &g.a[0];
                const g_kind *k = &G_KIND[a->kind];
                assert(a->used && a->kind == n % G_KINDS);
                assert(a->x > 0 && a->x < W && a->y >= a->size / 2 && a->y <= H - a->size / 2);
                if (l || DROP[d] < -100 || DROP[d] > 260) continue; /* no room for all of them there */
                const float below = feet_below(&g, a), plain = a->size / k->scale;
                if (k->flies)
                    assert(horizon_below(g.skyline, a->x - W / 2, a->y - H / 2) + a->size / 2 <= 0 ||
                           a->y <= .56f * a->size); /* or at the upper edge */
                else
                    assert(fabsf(below - G_EYE * plain) < 1 || a->y >= H - .56f * a->size);
                assert(fabsf(a->x - W / 2) >= plain || fabsf(a->y - H / 2) >= plain);
            }
}

/* the drone tilts and rolls: what is on the ground stays there although the tracker has seen nothing */
static void test_tilted(void) {
    game g;
    one(&g, 900, 700, 200);
    const horizon level = { 120, 0 };
    game_horizon(&g, level, false, W, H); /* an assumption: it does not move anything */
    assert(!g.tilted && g.a[0].y == 700);
    game_horizon(&g, (horizon){ 200, 0 }, false, W, H);
    assert(g.a[0].y == 700);
    game_horizon(&g, level, true, W, H); /* the first reading neither */
    assert(g.tilted && g.a[0].y == 700 && g.a[0].x == 900);
    const float below = feet_below(&g, &g.a[0]);
    /* nose up: the ground goes down in the picture. Seen by the tracker too, or by the readings alone: then
     * most of it counts */
    game_move(&g, (motion){ 1, 0, 0, 20 }, 4, W, H);
    game_horizon(&g, (horizon){ 200, 0 }, true, W, H);
    assert(g.a[0].x == 900 && fabsf(g.a[0].y - 780) < 5);
    game_move(&g, (motion){ 1, 0, 0, -20 }, 4, W, H);
    game_horizon(&g, level, true, W, H);
    assert(fabsf(g.a[0].y - 700) < 2);
    g_monster was = g.a[0];
    game_horizon(&g, (horizon){ 200, 0 }, true, W, H);
    assert(g.a[0].y > 735 && g.a[0].y < 765);
    g.a[0] = was;
    game_horizon(&g, level, true, W, H);
    /* a roll seen by both: the same place on the ground, and it leans with the picture */
    const float angle = .35f;
    game_move(&g, (motion){ cosf(angle), sinf(angle), 0, 0 }, 4, W, H);
    const horizon rolled = { 120,
                             -angle }; /* the picture turns to the right: the drone's left side is down */
    game_horizon(&g, rolled, true, W, H);
    assert(fabsf(feet_below(&g, &g.a[0]) - below) < 4);
    g_monster a = game_seen(&g, &g.a[0], W, H);
    assert(a.lean == -angle && a.ground > .1f && a.ground < .45f);
    /* the look-ahead turns the picture too */
    g.led = true;
    g.lead = (motion){ cosf(.1f), sinf(.1f), 0, 0 };
    assert(fabsf(game_seen(&g, &g.a[0], W, H).lean + angle + .1f) < 1e-4f);
    g.led = false;
    g.a[0].kind = 5;
    assert(game_seen(&g, &g.a[0], W, H).ground == 0); /* no shadow in the air */
    g.a[0].kind = 0;
    /* no readings any more: it stands upright in the picture as before, and nothing jumps */
    const float y = g.a[0].y;
    game_horizon(&g, level, false, W, H);
    a = game_seen(&g, &g.a[0], W, H);
    assert(a.lean == 0 && g.a[0].y == y && !g.tilted);
}

/* nearer: larger, and farther down on the ground; what flies grows where it is */
static void test_nearer(void) {
    for (int flies = 0; flies < 2; flies++) {
        game g;
        one(&g, 720, flies ? 400 : 700, 200);
        g.a[0].kind = flies ? 5 : 6;
        game_horizon(&g, (horizon){ 134, 0 }, true, W, H);
        game_place(&g, 1, 5, motion_still(), false, 4, W, H);
        g.tracking = true;
        g.weapon = 12;
        const float was_y = g.a[0].y, was = g.a[0].size, below = feet_below(&g, &g.a[0]);
        uint64_t now = 1000000;
        for (int i = 0; i < 60; i++) game_step(&g, now += STEP, W, H);
        const float grown = g.a[0].size / was;
        assert(grown > 1.1f && grown < 1.5f);
        if (flies)
            assert(g.a[0].y == was_y);
        else /* its feet as much farther below the horizon as it has grown */
            assert(fabsf(feet_below(&g, &g.a[0]) / below - grown) < .02f);
        /* a remembered view knows of it */
        const g_monster at = g.a[0];
        game_place(&g, 1, 5, motion_still(), true, 4, W, H);
        assert(fabsf(g.a[0].y - at.y) < .1f && fabsf(g.a[0].size - at.size) < .1f &&
               fabsf(g.a[0].slope - at.slope) < 1e-4f);
        game_horizon(&g, g.skyline, true, W, H);
        assert(fabsf(g.a[0].y - at.y) < .5f);
    }
}

/* what the tracker has missed: everything goes with it, and the view it was seen in is noted anew */
static void test_carry(void) {
    game g;
    one(&g, 820, 540, 120);
    g.ball[0] = (g_ball){ .x0 = 100, .y0 = 200, .x1 = 300, .y1 = 400, .used = true };
    g.drop[0] = (g_drop){ .x = 500, .y = 600, .size = 90, .first = 90, .used = true };
    game_place(&g, 2, 7, motion_still(), false, 4, W, H);
    game_place(&g, 3, 8, motion_still(), false, 4, W, H);
    game_carry(&g, motion_still(), 2, W, H);
    assert(g.a[0].x == 820 && g.a[0].home[2].serial == 7);
    game_carry(&g, (motion){ 1, 0, 50, -20 }, 2, W, H);
    assert(g.a[0].x == 870 && g.a[0].y == 520 && !g.a[0].home[2].serial && g.a[0].home[3].serial == 8);
    assert(g.ball[0].x0 == 150 && g.ball[0].y1 == 380 && g.drop[0].x == 550 && g.drop[0].y == 580);
    game_carry(&g, (motion){ 1, 0, 1, 0 }, -1, W, H);
    game_carry(&g, (motion){ 1, 0, 1, 0 }, T_PLACES, W, H);
    assert(g.a[0].x == 872 && g.a[0].home[3].serial == 8);
}

/* the readings come or go: heights noted in remembered views against the other horizon do not count */
static void test_other_horizon(void) {
    game g;
    one(&g, 820, 640, 200);
    game_horizon(&g, (horizon){ 134, 0 }, false, W, H);
    game_place(&g, 1, 5, motion_still(), false, 4, W, H);
    game_horizon(&g, (horizon){ -60, 0 }, true, W, H);
    game_place(&g, 1, 5, motion_still(), true, 4, W, H); /* back in that view */
    game_horizon(&g, (horizon){ -60, 0 }, true, W, H);
    assert(fabsf(g.a[0].y - 640) < .1f);
    game_horizon(&g, (horizon){ -20, 0 }, true, W, H); /* and from now on it is held */
    assert(g.a[0].y > 655 && g.a[0].y < 675);
}

/* whatever has added up, walkers come back below the horizon and flyers above it, without a jump */
static void test_sides(void) {
    for (int flies = 0; flies < 2; flies++) {
        game g;
        one(&g, 500, flies ? 900 : 200, 160);
        g.a[0].kind = flies ? 8 : 0;
        game_horizon(&g, (horizon){ 0, 0 }, true, W, H);
        for (int i = 0; i < 150; i++) {
            const float was = g.a[0].y;
            game_horizon(&g, (horizon){ 0, 0 }, true, W, H);
            assert(fabsf(g.a[0].y - was) < 60);
        }
        const float below = flies ? horizon_below(g.skyline, 0, g.a[0].y - H / 2) : feet_below(&g, &g.a[0]);
        assert(flies ? fabsf(below + 80) < 12 : fabsf(below - 24) < 12);
        /* one that is on its side is left alone */
        one(&g, 500, flies ? 200 : 900, 160);
        g.a[0].kind = flies ? 8 : 0;
        for (int i = 0; i < 50; i++) game_horizon(&g, (horizon){ 0, 0 }, true, W, H);
        assert(fabsf(g.a[0].y - (flies ? 200 : 900)) < .5f);
    }
}

/* a pick-up lies where the feet were */
static void test_dropped(void) {
    game g;
    one(&g, 720, 540, 300);
    game_horizon(&g, (horizon){ 60, 0 }, true, W, H);
    g.a[0].hp = 1;
    g.a[0].kind = 1;
    uint64_t now = 1000000;
    while (!g.kills) game_step(&g, now += STEP, W, H);
    assert(g.drop[0].used && g.drop[0].x == 720);
    assert(fabsf(g.drop[0].y + .4f * g.drop[0].size - (540 + G_KIND[1].feet * 300)) < 1);
    const float y = g.drop[0].y;
    game_horizon(&g, (horizon){ 100, 0 }, true, W, H);
    assert(g.drop[0].y > y + 15 && g.drop[0].y < y + 35);
}

/* the drawing: a shadow under the feet, a leaning monster, and the line of the horizon */
static void test_draw_ground(void) {
    uint32_t *px = calloc(W * H, 4), *other = calloc(W * H, 4);
    const surface s = { px, W, H, NULL }, o = { other, W, H, NULL };
    g_monster a = peaceful(720, 540, 300, 3);
    a.max_hp = 3, a.kind = 6;
    draw_monster(o, &a, 0, 5000000, ART_FRONT, false);
    a.ground = .3f;
    draw_monster(s, &a, 0, 5000000, ART_FRONT, false);
    int dark = 0, above = 0;
    for (int i = 0; i < W * H; i++)
        if (px[i] != other[i]) {
            dark++;
            above += i / W < 540 + (int)(.3f * 300);
        }
    assert(dark > 2000 && !above);
    /* leaning by a quarter turn: the shadow is beside it, where its feet are */
    memset(px, 0, (size_t)W * H * 4);
    a.lean = 1.5708f;
    draw_monster(s, &a, 0, 5000000, ART_FRONT, false);
    const int feet = (int)(G_KIND[6].feet * 300);
    assert(px[540 * W + 720 + feet] >> 24 && !(px[(540 + feet + 20) * W + 720] >> 24));
    assert(px[540 * W + 720 - (int)(.64f * 300)] >> 24); /* the bar of its hit points on the other side */
    /* the line of the horizon, in both colours, only when it is asked for */
    game g;
    game_init(&g, 1);
    game_horizon(&g, (horizon){ 100, .1f }, true, W, H);
    memset(px, 0, (size_t)W * H * 4);
    draw_level(s, &g);
    const int right = (int)(640 - 300 * tanf(.1f) + .5f);
    int hit = 0, wrong = 0;
    for (int y = 0; y < H; y++)
        if (px[y * W + 720 + 300] >> 24) y >= right - 4 && y <= right + 4 ? hit++ : wrong++;
    assert(hit && !wrong && !(px[640 * W + 730] >> 24)); /* open in the middle */
    const uint32_t blue = px[right * W + 1020];
    game_horizon(&g, (horizon){ 100, .1f }, false, W, H);
    memset(px, 0, (size_t)W * H * 4);
    draw_level(s, &g);
    assert(px[right * W + 1020] != blue);
    free(px);
    free(other);
}

int main(void) {
    test_feet();
    test_ground();
    test_walk();
    test_flyer();
    test_stand();
    test_tilted();
    test_nearer();
    test_carry();
    test_other_horizon();
    test_sides();
    test_dropped();
    test_draw_ground();
    test_late();
    test_soft();
    test_turn();
    test_testcard();
    test_long_score();
    test_partial();
    test_layers();
    test_names();
    test_hud_fields();
    test_size_limit();
    test_spawn();
    test_move();
    test_away();
    test_pause();
    test_places();
    test_lead();
    test_shoot();
    test_by_hand();
    test_never_empty();
    test_never_stuck();
    test_weapons();
    test_draw();
    test_attacks();
    test_pickups();
    test_best();
    test_rounds();
    test_lost();
    test_turn_only();
    test_hovering();
    test_threat();
    test_flinch();
    test_row();
    test_hit_stop();
    test_played();
    test_pictures();
    puts("game: spawn, the ground, camera motion, aim, aiming by turning, attacks seen coming, shot, reload, "
         "weapons, monsters, attacks, pick-ups, "
         "HUD and "
         "clipping ok");
    return 0;
}
