// SPDX-License-Identifier: AGPL-3.0-or-later
/* Draws four moments of the game with the game's own renderer, for make_pictures.py.
 * pictures DIRECTORY: writes 1.raw .. 4.raw, 1440x1080 pixels, straight-alpha BGRA, and says for each
 * where the horizon is: px below the middle, lean in rad (horizon.h). */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "render.h"

#define W   1440
#define H   1080
#define NOW 100000000u

static g_monster monster(int kind, float x, float y, float size) {
    return (g_monster){ .x = x,
                        .y = y,
                        .size = size,
                        .born = 1000000,
                        .hp = 9,
                        .max_hp = 9,
                        .kind = kind,
                        .next_attack = (uint64_t)-1,
                        .used = true };
}

/* on the ground as far below the horizon as the game puts one of this size */
static g_monster standing(const game *g, int kind, float along, float size) {
    const g_kind *k = &G_KIND[kind];
    const float down = g->skyline.drop + G_EYE * size / k->scale - k->feet * size;
    const float s = sinf(g->skyline.lean), c = cosf(g->skyline.lean);
    return monster(kind, W / 2 + along * c + down * s, H / 2 + down * c - along * s, size);
}

static game scene(int which) {
    game g;
    game_init(&g, 1);
    g.tracking = true;
    g.next_spawn = (uint64_t)-1;
    g.small_gun = true;
    static const horizon LEVEL[] = { { 134, 0 }, { 20, .14f }, { 238, 0 }, { -65, -.05f } };
    g.skyline = LEVEL[which];
    g.tilted = true;
    /* the light of the landscape in make_pictures.py: a green meadow */
    static const uint8_t LIGHT[3] = { 13, 15, 14 };
    memcpy(g.shade, LIGHT, sizeof LIGHT);
    switch (which) {
    case 0: /* a drone that hovers, a serpentipede in the sights */
        g.a[0] = standing(&g, 4, -10, 330);
        g.turn_only = true;
        g.slid = 1;
        g.sight = g.a[0].y - H / 2;
        g.a[0].aims_at = NOW - 250000; /* it is about to attack */
        g.row = 4;
        g.target = 0;
        g.aim_since = NOW - 200000;
        g.score = 1700, g.kills = 4;
        g.weapon = 4, g.ammo = 31; /* the polaric weapon */
        break;
    case 1: /* its fireball is on the way; the drone rolls */
        g.a[0] = standing(&g, 12, -300, 400);
        g.a[0].attack_at = NOW - 350000;
        g.a[0].struck = true;
        g.row = 7;
        g.ball[0] = (g_ball){ g.a[0].x, g.a[0].y, 860, 560, NOW - 1450000, true, false, 0 };
        g.score = 4300, g.kills = 11, g.health = 63;
        g.weapon = 6, g.ammo = 2; /* the railgun */
        break;
    case 2: /* hit in the air: it bursts, a pick-up is waiting */
        g.a[0] = monster(8, 735, 500, 380);
        g.a[0].hit_at = g.a[0].shown_hit = g.a[0].died = NOW - 330000;
        g.a[0].blown = true;
        g.shot_at = NOW - 330000;
        g.drop[0] = (g_drop){ .x = 950,
                              .y = 880,
                              .size = 90,
                              .first = 90,
                              .born = NOW - 3000000,
                              .used = true,
                              .pool = G_MISSILES };
        g.score = 2900, g.kills = 8, g.health = 81;
        g.weapon = 3, g.ammo = 3; /* the missile launcher */
        break;
    default: /* game over */
        g.a[0] = standing(&g, 13, 300, 420);
        g.score = 7250, g.kills = 21, g.spawned = 22, g.dodged = 9, g.health = 0;
        g.played = 324000000u;
        g.over_at = NOW - 1500000;
        g.best[G_NORMAL] = 7250, g.beaten = true;
    }
    return g;
}

int main(int argc, char **argv) {
    static uint32_t px[W * H];
    if (argc != 2) return 2;
    for (int i = 0; i < 4; i++) {
        const game g = scene(i);
        char path[400];
        snprintf(path, sizeof path, "%s/%d.raw", argv[1], i + 1);
        game_canvas_reset();
        game_draw(&g, NOW, px, W, H);
        FILE *f = fopen(path, "wb");
        if (!f || fwrite(px, sizeof px, 1, f) != 1 || fclose(f) != 0) return 1;
        printf("%.1f %.4f\n", (double)g.skyline.drop, (double)g.skyline.lean);
    }
    return 0;
}
