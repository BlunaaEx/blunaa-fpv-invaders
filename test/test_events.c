// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: which sounds the game asks for, and when (game.events). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

#define W    1440
#define H    1080
#define STEP 33000u

/* what was asked for since heard_clear, and the most of one step */
static int heard[PK_SOUNDS], order[4096], n, most;
static void heard_clear(void) {
    memset(heard, 0, sizeof heard);
    n = 0;
}

static void step(game *g, uint64_t *now) {
    game_step(g, *now += STEP, W, H);
    for (int i = 0; i < g->nevents; i++) {
        assert(g->events[i] < PK_SOUNDS && n < 4096);
        heard[g->events[i]]++;
        order[n++] = g->events[i];
    }
    if (g->nevents > most) most = g->nevents;
}
static void run_for(game *g, uint64_t *now, uint64_t us) {
    for (const uint64_t end = *now + us; *now < end;) step(g, now);
}

/* a monster of this kind under the crosshair or beside it, that never attacks by itself */
static void one(game *g, int kind, int hp, bool aimed) {
    game_init(g, 1);
    g->next_spawn = G_NEVER;
    g->spawned = 1;
    g->a[0] = (g_monster){ .x = aimed ? W / 2 : 150,
                           .y = aimed ? H / 2 : 150,
                           .size = 400,
                           .hp = hp,
                           .max_hp = hp,
                           .kind = kind,
                           .used = true,
                           .next_attack = G_NEVER };
    heard_clear();
}

/* The first monster begins its attack with the next step, at `now` or later: it has taken aim already. */
static void attacks(game *g, uint64_t now) {
    g->a[0].next_attack = 0;
    g->a[0].struck = false;
    g->a[0].aims_at = now - G_LEVEL[g->level].warn - 1;
}

/* Every kind has its voices; soldiers and imps change theirs from round to round. */
static void test_voices(void) {
    static int see[3][G_KINDS], die[3][G_KINDS];
    game g;
    game_init(&g, 9);
    uint64_t now = 1000000;
    for (int round = 0; round < 3; round++)
        for (int kind = 0; kind < G_KINDS; kind++) {
            heard_clear();
            while (g.spawned != (unsigned)(round * G_KINDS + kind + 1)) step(&g, &now);
            assert(n >= 2 && order[n - 2] == PK_S_TELEPORT);
            see[round][kind] = order[n - 1];
            g_monster *a = NULL;
            for (int i = 0; i < G_MONSTERS; i++)
                if (g.a[i].used && !g.a[i].died) a = &g.a[i];
            assert(a && a->kind == kind);
            const g_kind *k = &G_KIND[kind];
            assert(see[round][kind] >= k->see && see[round][kind] < k->see + k->voices);
            a->next_attack = G_NEVER;
            a->hp = 1;
            heard_clear();
            while (!a->died) {
                a->x = W / 2, a->y = H / 2, a->size = 400;
                g.drop[0].used = g.drop[1].used = g.drop[2].used = false;
                step(&g, &now);
            }
            for (int i = k->die; i < k->die + k->voices; i++)
                if (heard[i]) die[round][kind] = i;
            /* the one that was seen is the one that dies */
            assert(die[round][kind] - k->die == see[round][kind] - k->see);
        }
    for (int round = 0; round < 3; round++) {
        assert(see[round][0] != see[round][1] && see[round][1] != see[round][2]);
        assert(see[round][0] != see[(round + 1) % 3][0]);
    }
    assert(see[0][4] != see[1][4] && see[0][4] == see[2][4]); /* the imp has two */
    /* different kinds are told apart by ear: only soldiers share voices, and the two pinkies */
    for (int a = 4; a < G_KINDS; a++)
        for (int b = a + 1; b < G_KINDS; b++)
            assert((G_KIND[a].see == G_KIND[b].see) == (a == 6 && b == 7) &&
                   (G_KIND[a].die == G_KIND[b].die) == (a == 6 && b == 7));
}

/* A monster that is hit cries out, but not with every shot of a fast gun. */
static void test_pain(void) {
    game g;
    uint64_t now = 1000000;
    one(&g, 14, 1000, true);
    g.weapon = 5; /* the lightning gun: a shot every 90 ms */
    g.ammo = 50;
    run_for(&g, &now, 3 * G_PAIN_US);
    assert(g.shots > 20 && heard[PK_S_LIGHTNING] == (int)g.shots);
    assert(heard[PK_S_PAIN_SLUG] == 3);
    /* the shot that kills brings the death cry instead */
    one(&g, 14, 1, true);
    run_for(&g, &now, G_AIM_US + 2 * STEP);
    assert(g.kills == 1 && !heard[PK_S_PAIN_SLUG] && heard[PK_S_DIE_SLUG] == 1);
    /* pieces only where the picture shows them: by a strong weapon, or every second kill */
    assert(!g.a[0].blown && !heard[PK_S_GIBS]);
    one(&g, 14, 1, true);
    g.weapon = 3; /* the rocket launcher */
    g.ammo = 1;
    run_for(&g, &now, G_AIM_US + 2 * STEP);
    assert(g.a[0].blown && heard[PK_S_GIBS] == 1 && heard[PK_S_BOOM] == 1 && heard[PK_S_MISSILE] == 1);
}

/* Each attack: its cry at the beginning, its shot in the middle, what reaches you. */
static void test_attacks(void) {
    for (int kind = 0; kind < G_KINDS; kind++) {
        const g_kind *k = &G_KIND[kind];
        game g;
        uint64_t now = 1000000;
        one(&g, kind, 1000, false);
        g.a[0].next_attack = 0;
        step(&g, &now);
        assert(g.a[0].aims_at == now && !g.a[0].attack_at && n == 0); /* it takes aim without a sound */
        while (!g.a[0].attack_at) step(&g, &now);
        assert(g.a[0].attack_at == now);
        assert(n == (k->act != G_QUIET) && (!n || order[0] == k->act));
        heard_clear();
        run_for(&g, &now, G_ATTACK_US - 2 * STEP);
        if (k->attack == G_BITE)
            assert(n == 2 && order[0] == k->hit && order[1] == PK_S_HURT);
        else if (k->attack == G_BULLET_SHOT)
            assert(n == 2 && order[0] == k->shot && order[1] == PK_S_HURT);
        else {
            assert(n == 1 && order[0] == k->shot && g.ball[0].used && g.ball[0].hit == k->hit);
            /* it arrives */
            game hit = g;
            uint64_t then = now;
            hit.a[0].next_attack = G_NEVER;
            heard_clear();
            run_for(&hit, &then, G_BALL_US);
            assert(n == 2 && order[0] == k->hit && order[1] == PK_S_HURT);
            /* or it is shot down */
            g.a[0].next_attack = G_NEVER;
            g.ball[0].x0 = g.ball[0].x1 = W / 2;
            g.ball[0].y0 = g.ball[0].y1 = H / 2;
            heard_clear();
            run_for(&g, &now, G_BALL_US - 5 * STEP);
            assert(!g.ball[0].used && n == 2 && order[0] == PK_S_SHOTGUN && order[1] == k->hit);
        }
    }
}

/* The super shotgun is broken open, loaded and shut; others are pumped. */
static void test_reload(void) {
    game g;
    uint64_t now = 1000000;
    for (int weapon = 0; weapon < 2; weapon++) {
        one(&g, 0, 3, false);
        g.weapon = weapon;
        g.ammo = 0;
        run_for(&g, &now, G_ARMS[weapon].reload_us + 2 * STEP);
        assert(g.ammo == G_ARMS[weapon].mag);
        if (weapon == G_BREAKS)
            assert(n == 3 && order[0] == PK_S_BREAK_OPEN && order[1] == PK_S_BREAK_LOAD &&
                   order[2] == PK_S_BREAK_SHUT);
        else
            assert(n == 2 && order[0] == PK_S_PUMP && order[1] == PK_S_BREAK_SHUT);
    }
    assert(!strcmp(G_ARMS[G_BREAKS].name, "DOUBLE SHOTGUN"));
    /* nothing left to load: a click, then the next weapon; a saw starts up instead */
    for (int weapon = 6; weapon < 8; weapon++) {
        one(&g, 0, 3, false);
        g.weapon = weapon;
        g.ammo = g.pool[G_CELLS] = 0;
        step(&g, &now);
        assert(n == 2 && order[0] == PK_S_EMPTY && g.weapon == weapon + 1);
        assert(order[1] == (G_ARMS[weapon + 1].melee ? PK_S_SAW_UP : PK_S_WEAPON_UP));
    }
}

/* The monster is heard from where it is, everything of your own in the middle. */
static void test_sides(void) {
    game g;
    game_init(&g, 4);
    uint64_t now = 1000000;
    int left = 0, right = 0;
    for (int i = 0; i < 40; i++) {
        g.a[0].used = false;
        g.next_spawn = 1;
        g.occupied = false;
        game_step(&g, now += STEP, W, H);
        const g_monster *a = &g.a[0];
        assert(a->used && g.nevents == 2 && g.sides[0] == g.sides[1]);
        const float side = (a->x - W / 2.0f) / (W / 2.0f) * 100;
        assert(side - (float)g.sides[0] < 1 && (float)g.sides[0] - side < 1);
        left += g.sides[0] < -30;
        right += g.sides[0] > 30;
    }
    assert(left > 3 && right > 3);
    /* it attacks from the left edge and beyond: never further than all the way to the left */
    for (int out = 0; out < 2; out++) {
        one(&g, 6, 1000, false);
        g.a[0].x = out ? -300 : 0;
        attacks(&g, now);
        int heard_left = 0;
        for (int i = 0; i < 20; i++) {
            game_step(&g, now += STEP, W, H);
            for (int k = 0; k < g.nevents; k++) {
                assert(g.sides[k] == (g.events[k] == PK_S_ACT_WORM ? -100 : 0));
                heard_left += g.sides[k] == -100;
            }
        }
        assert(heard_left == !out); /* out of the picture it does not attack */
    }
}

/* Dying: louder when the last hit was far more than needed; a new best score is heard. */
static void test_death(void) {
    for (int strong = 0; strong < 2; strong++)
        for (int best = 0; best < 2; best++) {
            game g;
            uint64_t now = 1000000;
            one(&g, 6, 1000, false); /* bites for 15 */
            attacks(&g, now);
            g.health = strong ? 5 : 14;
            g.score = 500;
            g.best[g.level] = best ? 100 : 900;
            run_for(&g, &now, G_ATTACK_US);
            assert(g.over_at && g.health == 0 && !heard[PK_S_HURT]);
            assert(heard[PK_S_DEAD_LOUD] == strong && heard[PK_S_DEAD] == !strong &&
                   heard[PK_S_BEST] == best);
        }
}

/* Long games in which everything happens: every sound is used by something, and no step has more of
 * them than there is room for. */
static void test_all(void) {
    static bool ever[PK_SOUNDS];
    ever[PK_S_SAW_IDLE] = true; /* asked for by frame.c */
    for (uint32_t seed = 1; seed <= 12; seed++) {
        game g;
        game_init(&g, seed);
        g.level = (int)(seed % G_LEVELS);
        uint64_t now = 1000000;
        heard_clear();
        for (int i = 0; i < 40000; i++) {
            /* the camera follows the monster most of the time; health runs out now and then */
            for (int k = 0; k < G_MONSTERS; k++)
                if (g.a[k].used && !g.a[k].died && i % 400 < 330) {
                    g.a[k].x = W / 2;
                    g.a[k].y = H / 2;
                    if (g.a[k].size < 330) g.a[k].size = 330;
                }
            if (i % 10000 < 8000 && !g.over_at && g.health < 40) g.health = 40;
            if (seed == 3 && i % 5000 == 0) g.pool[G_CELLS] = g.ammo = 0;
            step(&g, &now);
            if (n > 4000) {
                for (int k = 0; k < PK_SOUNDS; k++) ever[k] |= heard[k] > 0;
                heard_clear();
            }
        }
        for (int k = 0; k < PK_SOUNDS; k++) ever[k] |= heard[k] > 0;
    }
    int silent = 0;
    for (int k = 0; k < PK_SOUNDS; k++)
        if (!ever[k]) {
            printf("sound %d is never heard\n", k);
            silent++;
        }
    assert(!silent && most < G_EVENTS);
}

int main(void) {
    test_voices();
    test_pain();
    test_attacks();
    test_reload();
    test_sides();
    test_death();
    test_all();
    printf("events: voices, pain, attacks, reload, death; all %d sounds used, at most %d of %d in a step\n",
           PK_SOUNDS, most, G_EVENTS);
    return 0;
}
