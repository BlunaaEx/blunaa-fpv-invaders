// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: a sighting applied to the world (frame.c): motion, places, look-ahead and sounds. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "frame.h"
#include "record.h"
#include "sound.h"

#define W 1440
#define H 1080

static int played[32], sides[32], plays;
void sound_play(int which, int side) {
    assert(plays < 32);
    sides[plays] = side;
    played[plays++] = which;
}
/* the recording gets the same sounds, with the time of the picture they belong to */
static uint64_t recorded_at;
static int recorded;
void record_play(int which, int side, uint64_t now) {
    assert(plays && played[plays - 1] == which && sides[plays - 1] == side);
    recorded_at = now;
    recorded++;
}

static sighting still(void) {
    return (
        sighting){ .kind = 1, .step = motion_still(), .from = motion_still(), .known = true, .serial = 1 };
}

static void one(game *g, float x, float y) {
    game_init(g, 1);
    g->next_spawn = G_NEVER;
    g->a[0] = (g_monster){
        .x = x, .y = y, .size = 150, .hp = 99, .max_hp = 99, .used = true, .next_attack = G_NEVER
    };
}

static void test_motion_and_places(void) {
    game g;
    one(&g, 300, 300);
    follower f = { 0 };
    sighting v = still();
    v.step.tx = 5;
    v.step.ty = -2;
    frame_update(&g, &f, &v, 1000000, 0, 0, 6, W, H, NULL, NULL);
    assert(g.tracking && g.a[0].x == 330 && g.a[0].y == 288);
    assert(g.a[0].home[0].serial == 1 && f.last_serial == 1);
    /* lost: the monster stays put and the HUD is told; no new place is noted for the same view */
    v = still();
    v.known = false;
    g.a[0].home[0].x = 111;
    frame_update(&g, &f, &v, 1033000, 33000, 0, 6, W, H, NULL, NULL);
    assert(g.tracking && g.a[0].x == 330 && g.a[0].home[0].x == 111);
    /* LOST is shown only after half a second without tracking */
    frame_update(&g, &f, &v, 1532999, 33000, 0, 6, W, H, NULL, NULL);
    assert(g.tracking);
    frame_update(&g, &f, &v, 1533000, 33000, 0, 6, W, H, NULL, NULL);
    assert(!g.tracking);
    /* one tracked picture shows TRACK again, and the half second starts anew */
    sighting back = still();
    frame_update(&g, &f, &back, 1566000, 33000, 0, 6, W, H, NULL, NULL);
    assert(g.tracking);
    frame_update(&g, &f, &v, 1600000, 33000, 0, 6, W, H, NULL, NULL);
    frame_update(&g, &f, &v, 2099999, 33000, 0, 6, W, H, NULL, NULL);
    assert(g.tracking);
}

static void test_lead(void) {
    game g;
    one(&g, 300, 300);
    g.led = true;
    follower f = { 0 };
    sighting v = still();
    v.step.tx = 2;
    for (int i = 0; i < 3; i++)
        frame_update(&g, &f, &v, 1000000 + 33000u * i, 33000, 66000, 6, W, H, NULL, NULL);
    assert(g.lead.tx > 0 && fabsf(g.lead.ty) < .001f); /* it will have moved on */
}

/* A longer delay looks further ahead; soft correction steadies the look-ahead. */
static void test_delay_and_steady(void) {
    float ahead[3];
    for (int n = 0; n < 3; n++) {
        game g;
        one(&g, 300, 300);
        g.led = true;
        g.soft = n == 2;
        follower f = { 0 };
        sighting v = still();
        for (int i = 0; i < 4; i++) {
            v.step.tx = i == 3 ? 3 : 2; /* a small twitch in the last picture */
            frame_update(&g, &f, &v, 1000000 + 33000u * i, 33000, n ? 76000 : 66000, 6, W, H, NULL, NULL);
        }
        ahead[n] = g.lead.tx;
        assert(f.pre.steady == (n == 2));
    }
    assert(ahead[1] > ahead[0] && ahead[0] > 0 && ahead[2] > 0);
}

static void test_sounds(void) {
    game g;
    one(&g, W / 2.0f, H / 2.0f);
    follower f = { 0 };
    sighting v = still();
    uint64_t now = 1000000;
    int shots = 0, pump = 0, shut = 0, cries = 0;
    for (int i = 0; i < 400; i++, now += 33000) {
        frame_update(&g, &f, &v, now, 33000, 0, 6, W, H, NULL, NULL);
        for (int k = 0; k < plays; k++)
            if (played[k] == PK_S_PUMP)
                pump++;
            else if (played[k] == PK_S_BREAK_SHUT)
                shut++;
            else if (played[k] == PK_S_PAIN_HUMAN)
                cries++;
            else {
                assert(played[k] == PK_S_SHOTGUN);
                shots++;
            }
        plays = 0;
    }
    assert((unsigned)shots == g.shots && shots > G_ARMS[0].mag && pump >= 1 && shut >= 1 && cries > 1);

    /* the saw idles while it has nothing to cut */
    one(&g, 100, 100);
    g.weapon = 8;
    f = (follower){ 0 };
    int idle = 0;
    for (int i = 0; i < 61; i++, now += 33000) {
        frame_update(&g, &f, &v, now, 33000, 0, 6, W, H, NULL, NULL);
        assert(!plays || recorded_at == now);
        for (int k = 0; k < plays; k++) idle += played[k] == PK_S_SAW_IDLE;
        plays = 0;
    }
    assert(idle >= 4 && idle <= 6 && recorded > idle);
}

/* The light of the video reaches the monster, unless it is switched off or the picture is gone. */
static void test_light(void) {
    static picture pic;
    game g;
    follower f = { 0 };
    game_init(&g, 1);
    g.next_spawn = UINT64_MAX;
    g.a[0] = (g_monster){ .x = W / 2,
                          .y = 700,
                          .size = 200,
                          .born = 1,
                          .hp = 3,
                          .max_hp = 3,
                          .used = true,
                          .next_attack = UINT64_MAX };
    pic.w = 240, pic.h = 180;
    memset(&pic.light, 128, sizeof pic.light);
    memset(pic.light.y, 40, sizeof pic.light.y);
    const sighting v = {
        .kind = 1, .known = true, .step = motion_still(), .from = motion_still(), .serial = 1
    };
    frame_update(&g, &f, &v, 1000000, 33000, 0, 6, W, H, NULL, &pic);
    assert(g.shade[0] == 10 && g.shade[1] == 10 && g.shade[2] == 10 &&
           game_seen(&g, &g.a[0], W, H).shade[1] == 10);
    frame_update(&g, &f, &v, 1033000, 33000, 0, 6, W, H, NULL, NULL);
    assert(!g.shade[0]);
    f.no_light = true;
    frame_update(&g, &f, &v, 1066000, 33000, 0, 6, W, H, NULL, &pic);
    assert(!g.shade[0]);
}

int main(void) {
    test_light();
    test_motion_and_places();
    test_lead();
    test_delay_and_steady();
    test_sounds();
    puts("frame: motion, places, look-ahead and sounds ok");
    return 0;
}
