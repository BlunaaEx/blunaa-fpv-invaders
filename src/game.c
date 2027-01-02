// SPDX-License-Identifier: AGPL-3.0-or-later
/* The rules of the game (see game.h). */
#include "game.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// clang-format off
/*    name              dmg mag pool     cost shot_us  reload_us colour       sound        melee */
const g_weapon G_ARMS[G_WEAPONS] = {           /* the order of GUNS in tools/pack_assets.py */
    { "SHOTGUN",          3,  8, G_SHELLS,  1,  900000u, 1500000u, 0xFFFFC043u, PK_S_SHOTGUN, false },
    { "DOUBLE SHOTGUN",    7,  2, G_SHELLS,  2, 1400000u, 1500000u, 0xFFFFC043u, PK_S_DOUBLE, false },
    { "MINIGUN",         1, 40, G_BULLETS, 1,  110000u, 1500000u, 0xFFFFE066u, PK_S_GUN, false },
    { "MISSILE LAUNCHER",  8,  4, G_MISSILES, 1,  900000u, 1800000u, 0xFFFF7B3Du, PK_S_MISSILE, false },
    { "POLARIC WEAPON",     1, 40, G_CELLS,   1,  100000u, 1500000u, 0xFF4DA3FFu, PK_S_POLARIC, false },
    { "LIGHTNING GUN",    1, 50, G_CELLS,   1,   90000u, 1500000u, 0xFF78D7FFu, PK_S_LIGHTNING, false },
    { "RAILGUN",         10,  3, G_CELLS,   5, 1500000u, 1800000u, 0xFF3DFFA2u, PK_S_RAIL, false },
    { "SKAG 1337",        30,  1, G_CELLS,  40, 2000000u, 2000000u, 0xFF6CFF4Au, PK_S_SKAG, false },
    { "CHAINSAW",         1,  0, G_SHELLS,  0,  150000u,       0u, 0xFFFF7B3Du, PK_S_SAW_CUT, true },
    { "FD SHOTGUN",       3,  8, G_SHELLS,  1,  900000u, 1500000u, 0xFFFFC043u, PK_S_SHOTGUN, false },
    { "FD MINIGUN",      1, 40, G_BULLETS, 1,  110000u, 1500000u, 0xFFFFE066u, PK_S_GUN, false },
    { "FD MISSILE",        8,  4, G_MISSILES, 1,  900000u, 1800000u, 0xFFFF7B3Du, PK_S_MISSILE, false },
    { "FD RIPSAW",      1,  0, G_SHELLS,  0,  150000u,       0u, 0xFFFF7B3Du, PK_S_SAW_CUT, true },
};
const int G_POOL_FULL[G_POOLS] = { 32, 200, 20, 200 };

const g_kind G_KIND[G_KINDS] = {               /* the order of MONSTERS in tools/pack_assets.py */
    /* name, hit points, attack, size, feet, flies, voices: see, die,
     *     pain, act, shot, hit, flinch: Doom's pain chance */
    { "ZOMBIE",          3, G_BULLET_SHOT, 1.00f, 0.34f, false, 3, PK_S_SEE_HUMAN_1, PK_S_DIE_HUMAN_1,
      PK_S_PAIN_HUMAN, G_QUIET, PK_S_GUN, G_QUIET, 200 },
    { "SHOTGUN ZOMBIE",        3, G_BULLET_SHOT, 1.00f, 0.52f, false, 3, PK_S_SEE_HUMAN_1, PK_S_DIE_HUMAN_1,
      PK_S_PAIN_HUMAN, G_QUIET, PK_S_SHOTGUN, G_QUIET, 170 },
    { "SAILOR",         4, G_BULLET_SHOT, 1.00f, 0.50f, false, 3, PK_S_SEE_HUMAN_1, PK_S_DIE_HUMAN_1,
      PK_S_PAIN_HUMAN, G_QUIET, PK_S_GUN, G_QUIET, 170 },
    { "MINIGUN ZOMBIE",          4, G_BULLET_SHOT, 1.05f, 0.43f, false, 3, PK_S_SEE_HUMAN_1, PK_S_DIE_HUMAN_1,
      PK_S_PAIN_HUMAN, G_QUIET, PK_S_SHOTGUN, G_QUIET, 170 },
    { "SERPENTIPEDE",             5, G_BALL,        1.05f, 0.43f, false, 2, PK_S_SEE_SERPENTIPEDE_1, PK_S_DIE_SERPENTIPEDE_1,
      PK_S_PAIN_HUMAN, G_QUIET, PK_S_FIREBALL, PK_S_FIREBALL_HIT, 200 },
    { "HATCHLING",       4, G_BITE,        0.80f, 0.39f, true,  1, PK_S_ACT_HATCHLING, PK_S_DIE_HATCHLING,
      PK_S_PAIN_BEAST, PK_S_ACT_HATCHLING, G_QUIET, PK_S_BITE, 256 },
    { "FLESH WORM",           8, G_BITE,        1.10f, 0.47f, false, 1, PK_S_SEE_WORM, PK_S_DIE_WORM,
      PK_S_PAIN_BEAST, PK_S_ACT_WORM, G_QUIET, PK_S_BITE, 180 },
    { "STEALTH WORM",         8, G_BITE,        1.10f, 0.47f, false, 1, PK_S_SEE_WORM, PK_S_DIE_WORM,
      PK_S_PAIN_BEAST, PK_S_ACT_WORM, G_QUIET, PK_S_BITE, 180 },
    { "TRILOBITE",      10, G_BALL,        1.20f, 0.52f, true,  1, PK_S_SEE_TRILOBITE, PK_S_DIE_TRILOBITE,
      PK_S_PAIN_BEAST, G_QUIET, PK_S_FIREBALL, PK_S_FIREBALL_HIT, 128 },
    { "PAIN BRINGER",         12, G_BALL,        1.20f, 0.52f, false, 1, PK_S_SEE_BRINGER, PK_S_DIE_BRINGER,
      PK_S_PAIN_BEAST, G_QUIET, PK_S_FIREBALL, PK_S_FIREBALL_HIT, 50 },
    { "MATRIBITE", 10, G_BALL,        1.20f, 0.37f, true,  1, PK_S_SEE_MATRIBITE, PK_S_DIE_MATRIBITE,
      PK_S_PAIN_MATRIBITE, G_QUIET, PK_S_FIREBALL, PK_S_FIREBALL_HIT, 128 },
    { "OCTAMINATOR",       10, G_BALL,        1.25f, 0.52f, false, 1, PK_S_SEE_OCTAMINATOR, PK_S_DIE_OCTAMINATOR,
      PK_S_PAIN_HUMAN, G_QUIET, PK_S_ACT_OCTAMINATOR, PK_S_BLAST, 100 },
    { "TECHNOSPIDER",    14, G_BALL,        1.50f, 0.24f, false, 1, PK_S_SEE_TECHNOSPIDER, PK_S_DIE_TECHNOSPIDER,
      PK_S_PAIN_BEAST, G_QUIET, PK_S_POLARIC, PK_S_FIREBALL_HIT, 128 },
    { "PAIN LORD",          18, G_BALL,        1.35f, 0.52f, false, 1, PK_S_SEE_LORD, PK_S_DIE_LORD,
      PK_S_PAIN_BEAST, G_QUIET, PK_S_FIREBALL, PK_S_FIREBALL_HIT, 50 },
    { "COMBAT SLUG",       16, G_BALL,        1.45f, 0.30f, false, 1, PK_S_SEE_SLUG, PK_S_DIE_SLUG,
      PK_S_PAIN_SLUG, PK_S_ACT_SLUG, PK_S_FIREBALL, PK_S_FIREBALL_HIT, 80 },
    { "NECROMANCER",       16, G_BALL,        1.30f, 0.52f, false, 1, PK_S_SEE_NECROMANCER, PK_S_DIE_NECROMANCER,
      PK_S_PAIN_NECROMANCER, PK_S_ACT_NECROMANCER, PK_S_FLAME, PK_S_FLAME_HIT, 10 },
    { "ASSAULT TRIPOD",     30, G_BALL,        1.60f, 0.49f, false, 1, PK_S_SEE_TRIPOD, PK_S_DIE_TRIPOD,
      PK_S_PAIN_BEAST, G_QUIET, PK_S_MISSILE, PK_S_BLAST, 20 },
    { "DREADNOUGHT",         30, G_BULLET_SHOT, 1.70f, 0.32f, false, 1, PK_S_SEE_DREADNOUGHT, PK_S_DIE_DREADNOUGHT,
      PK_S_PAIN_BEAST, G_QUIET, PK_S_SHOTGUN, G_QUIET, 40 },
};
// clang-format on

const g_level G_LEVEL[G_LEVELS] = {
    [G_EASY] = { .damage = 50, .pause = 1.5f, .heal = 15, .dodge = .07f, .warn = 1500000u },
    [G_NORMAL] = { .damage = 100, .pause = 1, .heal = 10, .dodge = .12f, .warn = 1000000u },
    [G_HARD] = { .damage = 150, .pause = .7f, .heal = 5, .dodge = .2f, .warn = 600000u },
};

int game_times(const game *g) {
    const unsigned times = 1 + g->row / G_ROW;
    return times < G_ROW_MOST ? (int)times : G_ROW_MOST;
}

int game_round(const game *g) { return g->spawned ? (int)((g->spawned - 1) / G_KINDS) : 0; }

uint64_t game_still(const g_monster *a, uint64_t now) {
    return a->hit_at && now >= a->hit_at && now - a->hit_at < a->stop_us ? a->hit_at : now;
}

/* a sound from x on the card */
static void event_at(game *g, int sound, float x, int card_w) {
    if (sound == G_QUIET || g->nevents >= G_EVENTS) return;
    const float half = (float)card_w / 2, side = (x - half) / half;
    g->sides[g->nevents] = (int8_t)(100 * (side < -1 ? -1 : side > 1 ? 1 : side));
    g->events[g->nevents++] = (uint8_t)sound;
}

/* a sound of your own */
static void event(game *g, int sound) { event_at(g, sound, 1, 2); }

/* `first` or a later one of the voices of its kind: soldiers next to each other sound different, and
 * the same soldier does so in the next round. Not by chance(), whose calls are part of the rules. */
static int voice(const game *g, const g_monster *a, int first) {
    return first + (a->kind + game_round(g)) % G_KIND[a->kind].voices;
}

/* A weapon is in your hands: its magazine is filled, and the pool holds at least that much, so that
 * every weapon of the round can be tried. */
static void take_weapon(game *g, int which) {
    const g_weapon *arm = &G_ARMS[which];
    g->weapon = which;
    g->reload_at = 0;
    g->ammo = arm->mag;
    if (arm->mag) {
        const int need = arm->mag * arm->cost;
        if (g->pool[arm->pool] < need) g->pool[arm->pool] = need;
        g->pool[arm->pool] -= need;
    }
}

/* the next weapon of the round comes up; aiming starts afresh */
static void next_weapon(game *g, uint64_t now) {
    take_weapon(g, (g->weapon + 1) % G_WEAPONS);
    g->unlocked_at = now;
    g->target = -1;
    event(g, G_ARMS[g->weapon].melee ? PK_S_SAW_UP : PK_S_WEAPON_UP);
}

/* The player takes the next weapon himself: what is in the magazine goes back, and the new one's is
 * filled only as far as there is ammunition. With none at all reload() goes on to the one after it. */
static void swap_weapon(game *g, uint64_t now) {
    const g_weapon *old = &G_ARMS[g->weapon];
    if (old->mag) g->pool[old->pool] += g->ammo * old->cost;
    g->weapon = (g->weapon + 1) % G_WEAPONS;
    const g_weapon *arm = &G_ARMS[g->weapon];
    g->reload_at = 0;
    g->ammo = 0;
    if (arm->mag) {
        const int there = g->pool[arm->pool] / arm->cost;
        g->ammo = there < arm->mag ? there : arm->mag;
        g->pool[arm->pool] -= g->ammo * arm->cost;
    }
    g->unlocked_at = now;
    g->target = -1;
    event(g, arm->melee ? PK_S_SAW_UP : PK_S_WEAPON_UP);
}

/* a new game: full health and ammunition, the first weapon, the first monster */
static void new_round(game *g) {
    for (int i = 0; i < G_MONSTERS; i++) g->a[i].used = false;
    memset(g->ball, 0, sizeof g->ball);
    memset(g->drop, 0, sizeof g->drop);
    g->health = G_HEALTH;
    g->kills = g->score = g->shots = g->hits = g->spawned = 0;
    g->hurt_at = g->over_at = g->took_at = g->shot_at = g->unlocked_at = g->next_spawn = g->dodged_at = 0;
    g->round_at = g->played = 0;
    g->dodged = g->row = 0;
    g->rose_at = 0;
    g->easiest = g->level;
    g->beaten = false;
    g->occupied = false;
    g->target = -1;
    for (int i = 0; i < G_POOLS; i++) g->pool[i] = G_POOL_FULL[i];
    take_weapon(g, 0);
}

void game_init(game *g, uint32_t seed) {
    memset(g, 0, sizeof *g);
    g->rng = seed ? seed : 1; /* the generator would stay at 0 */
    g->turning = 1;
    g->level = G_NORMAL;
    g->tracking = true; /* until the tracker says otherwise */
    new_round(g);
}

bool game_note_best(game *g) {
    if (g->score <= g->best[g->easiest]) return false;
    g->best[g->easiest] = g->score;
    return true;
}

/* xorshift: 0 <= result < 1 */
static float chance(game *g) {
    g->rng ^= g->rng << 13;
    g->rng ^= g->rng >> 17;
    g->rng ^= g->rng << 5;
    return (float)(g->rng >> 8) / 16777216.0f;
}

#define NO_SLOPE 1e6f /* to be worked out from where it is */

/* ---- following the camera -------------------------------------------------------------------- */

/* a motion in tracker px as one in card px: only the shift has a unit */
static motion scaled(motion m, float k) { return (motion){ m.a, m.b, m.tx * k, m.ty * k }; }

/* where the card point x, y is after the motion m (which turns and zooms about the card's centre) */
static void move_point(float k1, motion m, int w, int h, float *x, float *y) {
    const float cx = (float)w / 2, cy = (float)h / 2;
    float u = *x - cx, v = *y - cy;
    motion_point(m, k1, hypotf(cx, cy), &u, &v);
    *x = cx + u;
    *y = cy + v;
}

/* monsters stay visible (at least 36 px) and never grow beyond the card's height */
static float fit_size(float size, int card_h) {
    return size > (float)card_h ? (float)card_h : size < 36 ? 36 : size;
}

void game_move(game *g, motion m, float k, int card_w, int card_h) {
    const motion c = scaled(m, k);
    const float zoom = hypotf(m.a, m.b);
    g->shifted += c.tx; /* for the turned views, see turn_step */
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g->a[i];
        if (!a->used) continue;
        move_point(g->k1, c, card_w, card_h, &a->x, &a->y);
        a->size = fit_size(a->size * zoom, card_h);
        a->slope *= zoom; /* nearer: farther from the horizon too */
    }
    for (int i = 0; i < G_BALLS; i++) {
        g_ball *b = &g->ball[i];
        if (!b->used) continue;
        move_point(g->k1, c, card_w, card_h, &b->x0, &b->y0);
        move_point(g->k1, c, card_w, card_h, &b->x1, &b->y1);
    }
    for (int i = 0; i < G_DROPS; i++) {
        g_drop *d = &g->drop[i];
        if (!d->used) continue;
        move_point(g->k1, c, card_w, card_h, &d->x, &d->y);
        d->size = fit_size(d->size * zoom, card_h);
        d->slope *= zoom;
    }
}

void game_carry(game *g, motion m, int place, int card_w, int card_h) {
    if (m.a == 1 && m.b == 0 && m.tx == 0 && m.ty == 0) return;
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g->a[i];
        if (!a->used) continue;
        move_point(0, m, card_w, card_h, &a->x, &a->y);
        if (place >= 0 && place < T_PLACES) a->home[place].serial = 0;
    }
    for (int i = 0; i < G_BALLS; i++) {
        g_ball *b = &g->ball[i];
        if (!b->used) continue;
        move_point(0, m, card_w, card_h, &b->x0, &b->y0);
        move_point(0, m, card_w, card_h, &b->x1, &b->y1);
    }
    for (int i = 0; i < G_DROPS; i++)
        if (g->drop[i].used) move_point(0, m, card_w, card_h, &g->drop[i].x, &g->drop[i].y);
}

/* ---- the ground ------------------------------------------------------------------------------ */

static float slope_of(const game *g, float x, float y, int card_w, int card_h) {
    return horizon_slope(g->skyline, HORIZON_FOCAL * (float)card_w, x - (float)card_w / 2,
                         y - (float)card_h / 2);
}

/* moves a card point up or down to where it has this slope */
static void put_at(const game *g, float slope, float *x, float *y, int card_w, int card_h) {
    float u = *x - (float)card_w / 2, v = *y - (float)card_h / 2;
    horizon_put(g->skyline, HORIZON_FOCAL * (float)card_w, slope, &u, &v);
    *x = (float)card_w / 2 + u;
    *y = (float)card_h / 2 + v;
}

/* The readings know nothing of climbing and sinking, and the tracker takes part of a tilt for it. So part of
 * what the tracker sees counts for good. The share is a compromise found with test_flight.c. */
#define SEEN_SHARE .4f

static void hold(const game *g, float *slope, float *x, float *y, int card_w, int card_h) {
    *slope += SEEN_SHARE * (slope_of(g, *x, *y, card_w, card_h) - *slope);
    put_at(g, *slope, x, y, card_w, card_h);
}

/* Whatever has added up: what walks has its feet below the horizon and what flies is above it. It gets there
 * within some pictures, not in one jump. */
static float kept_side(const g_monster *a, int card_w) {
    const g_kind *k = &G_KIND[a->kind];
    const float size = a->size / (HORIZON_FOCAL * (float)card_w);
    const float limit = k->flies ? -.5f * size : (.15f - k->feet) * size;
    return (k->flies ? a->slope > limit : a->slope < limit) ? a->slope + .15f * (limit - a->slope) : a->slope;
}

void game_horizon(game *g, horizon z, bool real, int card_w, int card_h) {
    const bool holds = real && g->tilted, changed = real != g->tilted;
    g->skyline = z;
    g->tilted = real;
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g->a[i];
        if (!a->used) continue;
        if (holds && a->slope < NO_SLOPE) {
            a->slope = kept_side(a, card_w);
            hold(g, &a->slope, &a->x, &a->y, card_w, card_h);
        } else
            a->slope = slope_of(g, a->x, a->y, card_w, card_h);
        if (changed) /* the slopes noted there were against another horizon */
            for (int k = 0; k < T_PLACES; k++) a->home[k].slope = NO_SLOPE;
    }
    for (int i = 0; i < G_DROPS; i++) {
        g_drop *d = &g->drop[i];
        if (!d->used) continue;
        if (holds)
            hold(g, &d->slope, &d->x, &d->y, card_w, card_h);
        else
            d->slope = slope_of(g, d->x, d->y, card_w, card_h);
    }
}

void game_ground(const game *g, const g_monster *a, float *x, float *y) {
    const float down = game_hover(a) * a->size;
    *x = a->x + down * sinf(g->skyline.lean);
    *y = a->y + down * cosf(g->skyline.lean);
}

void game_stand(game *g, g_monster *a, float dx, float dy, float larger, bool glide, int place, int card_w,
                int card_h) {
    const float was_x = a->x + a->ox, was_y = a->y + a->oy;
    const float grown = fit_size(a->size * larger, card_h), up = game_hover(a) * (grown - a->size);
    a->size = grown; /* and its middle so much higher above the ground */
    a->x += dx - up * sinf(g->skyline.lean);
    a->y += dy - up * cosf(g->skyline.lean);
    a->slope = slope_of(g, a->x, a->y, card_w, card_h);
    if (place >= 0 && place < T_PLACES) a->home[place].serial = 0;
    if (glide && hypotf(was_x - a->x, was_y - a->y) < .25f * (float)card_w) {
        a->ox = was_x - a->x;
        a->oy = was_y - a->y;
    }
}

/* a biter, or anything while you hold a saw: until it is near enough */
static bool comes_closer(const game *g, const g_monster *a, int card_h) {
    return (G_KIND[a->kind].attack == G_BITE || G_ARMS[g->weapon].melee) && a->size < .4f * (float)card_h;
}

/* Where the middle of a new monster is: its feet on the ground as far below the horizon as fits its
 * size, or flying above it. side, height: 0..1, where it may be. Always inside the picture, also
 * where there is no ground or no sky in it. size: of the monster; plain: that of a zombie there. */
static void place_new(const game *g, const g_kind *k, float size, float plain, float side, float height,
                      int card_w, int card_h, float *x, float *y) {
    const float w = (float)card_w, h = (float)card_h, sinus = sinf(g->skyline.lean),
                cosine = cosf(g->skyline.lean);
    const float below = k->flies ? -size * (.6f + .9f * height) : G_EYE * plain - k->feet * size;
    const float along = w * .76f * (side - .5f), down = g->skyline.drop + below;
    const float u = along * cosine + down * sinus, v = down * cosine - along * sinus;
    const float room = h / 2 - .55f * size;
    *x = w / 2 + fmaxf(-.42f * w, fminf(.42f * w, u));
    *y = h / 2 + fmaxf(-room, fminf(room, v));
}

void game_place(game *g, int place, unsigned serial, motion from, bool returned, float k, int card_w,
                int card_h) {
    if (place < 0 || place >= T_PLACES || !serial) return;
    const motion to = scaled(from, k), back = motion_inverse(to);
    const float zoom = hypotf(from.a, from.b);
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g->a[i];
        if (!a->used) continue;
        if (a->home[place].serial != serial) { /* first time in this view: note it in the view's own frame */
            float x = a->x, y = a->y;
            move_point(g->k1, back, card_w, card_h, &x, &y);
            a->home[place].serial = serial;
            a->home[place].x = x;
            a->home[place].y = y;
            a->home[place].size = a->size / zoom;
            a->home[place].slope = a->slope / zoom;
        } else if (returned) { /* seen here before: back to the noted place */
            const float was_x = a->x + a->ox, was_y = a->y + a->oy, was_size = a->size + a->os;
            a->x = a->home[place].x;
            a->y = a->home[place].y;
            move_point(g->k1, to, card_w, card_h, &a->x, &a->y);
            a->size = fit_size(a->home[place].size * zoom, card_h);
            a->slope = a->home[place].slope < NO_SLOPE ? a->home[place].slope * zoom : NO_SLOPE;
            /* soft: shown where it was, game_step closes the gap. A gap of more than a quarter
             * of the card is jumped: gliding that far would look like flying. */
            a->ox = was_x - a->x;
            a->oy = was_y - a->y;
            a->os = was_size - a->size;
            if (!g->soft || fabsf(a->ox) > (float)card_w / 4 || fabsf(a->oy) > (float)card_w / 4)
                a->ox = a->oy = a->os = 0;
        }
    }
}

void game_ahead(const game *g, int card_w, int card_h, float *x, float *y) {
    if (g->led) move_point(g->k1, g->lead, card_w, card_h, x, y);
}

void game_shown(const game *g, const g_monster *a, int card_w, int card_h, float *x, float *y) {
    *x = a->x + a->ox;
    *y = a->y + a->oy;
    game_ahead(g, card_w, card_h, x, y);
}

g_monster game_seen(const game *g, const g_monster *a, int card_w, int card_h) {
    g_monster s = *a;
    game_shown(g, a, card_w, card_h, &s.x, &s.y);
    if (g->led || a->os != 0)
        s.size = fit_size((a->size + a->os) * (g->led ? hypotf(g->lead.a, g->lead.b) : 1), card_h);
    s.ox = s.oy = s.os = 0; /* already in the copy */
    /* only the copy is limited: the world keeps the true size, so flying back shrinks it as before */
    if (g->max_share > 0 && s.size > g->max_share * (float)card_h) s.size = g->max_share * (float)card_h;
    s.calm = g->calm;
    memcpy(s.shade, g->shade, sizeof s.shade);
    s.standing = g->walking && a->stride == 0 && !G_KIND[a->kind].flies && !comes_closer(g, a, card_h);
    if (g->tilted) s.lean = g->skyline.lean - (g->led ? atan2f(g->lead.b, g->lead.a) : 0);
    const float feet = game_hover(a) * s.size;
    /* the ground is seen the flatter the nearer its horizon is */
    const float under = horizon_below(g->skyline, s.x - (float)card_w / 2, s.y - (float)card_h / 2) + feet;
    if (feet > 0) s.ground = fmaxf(.1f, fminf(.45f, under / (HORIZON_FOCAL * (float)card_w)));
    return s;
}

bool game_shadow(const game *g, const g_monster *a, int card_w, int card_h, float *x, float *y, float *rx,
                 float *ry) {
    if (!a->used || !G_KIND[a->kind].flies || game_hover(a) <= 0) return false;
    float shown_x, shown_y;
    game_shown(g, a, card_w, card_h, &shown_x, &shown_y);
    game_ground(g, a, x, y);
    *x += shown_x - a->x;
    *y += shown_y - a->y;
    *rx = a->size * .34f; /* smaller than the monster: it is high up, and light comes from all sides */
    *ry = *rx * game_seen(g, a, card_w, card_h).ground;
    return true;
}

void game_late(const game *g, const g_monster *a, motion newer, float remain, int card_w, int card_h,
               float *dx, float *dy) {
    float px, py;
    game_shown(g, a, card_w, card_h, &px, &py);
    const float wx = a->x + a->ox, wy = a->y + a->oy;
    float nx = wx, ny = wy;
    move_point(g->k1, newer, card_w, card_h, &nx, &ny);
    const float max = (float)card_w / 10;
    *dx = fmaxf(-max, fminf(max, nx + (px - wx) * remain - px));
    *dy = fmaxf(-max, fminf(max, ny + (py - wy) * remain - py));
}

/* ---- appearing and disappearing -------------------------------------------------------------- */

static bool alive(const g_monster *a) { return a->used && !a->died; }

bool game_present(const g_monster *a, uint64_t now) {
    return a->used && !(a->away && now - a->away >= G_AWAY_US);
}

/* Hit points in a round: half as many again in each. */
static int toughened(int hp, int round) {
    const int r = round < G_ROUNDS - 1 ? round : G_ROUNDS - 1;
    return hp * (2 + r) / 2;
}

/* A new monster at a random place of the card. */
static void spawn(game *g, uint64_t now, int w, int h) {
    for (int i = 0; i < G_MONSTERS; i++) /* one at a time: one left far behind makes way */
        if (g->a[i].used && !g->a[i].died) g->a[i].used = false;
    int slot = -1;
    for (int i = 0; i < G_MONSTERS && slot < 0; i++)
        if (!g->a[i].used) slot = i;
    if (slot >= 0) {
        g_monster *a = &g->a[slot];
        const int kind = (int)(g->spawned % G_KINDS); /* easy to hard, then again */
        const g_kind *k = &G_KIND[kind];
        /* the order of the calls of chance() is part of the behaviour: size, then the place */
        const float size = (float)h * (0.14f + 0.10f * chance(g));
        float x, y;
        int tries = 0;
        do { /* never right under the crosshair */
            const float side = chance(g), height = chance(g);
            place_new(g, k, size * k->scale, size, side, height, w, h, &x, &y);
        } while (fabsf(x - (float)w / 2) < size && (g->turn_only || fabsf(y - (float)h / 2) < size) &&
                 ++tries < 20);
        const int hp = toughened(k->hp, (int)(g->spawned / G_KINDS));
        *a = (g_monster){ .x = x,
                          .y = y,
                          .size = size * k->scale,
                          .hover =
                              (G_EYE * size - horizon_below(g->skyline, x - (float)w / 2, y - (float)h / 2)) /
                              (size * k->scale),
                          .slope = slope_of(g, x, y, w, h),
                          .born = now,
                          .hp = hp,
                          .max_hp = hp,
                          .kind = kind,
                          .used = true,
                          .next_attack = now + 2500000u };
        if (g->spawned && !kind) g->round_at = now;
        g->spawned++;
        event_at(g, PK_S_TELEPORT, x, w);
        event_at(g, voice(g, a, k->see), x, w);
    }
}

/* Drops bursts that have ended and monsters that were left behind. Returns how many monsters still
 * count as present: the living ones that are on the card or left it only a short while ago. */
static int retire(game *g, uint64_t now, int card_w, int card_h) {
    const float w = (float)card_w, h = (float)card_h;
    int live = 0;
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g->a[i];
        if (!a->used) continue;
        if (a->died) {
            if (now - a->died >= G_DEATH_US) a->used = false;
            continue;
        }
        const g_monster seen = game_seen(g, a, card_w, card_h);
        if (seen.x >= 0 && seen.x < w && seen.y >= 0 && seen.y < h)
            a->away = 0;
        else if (!a->away)
            a->away = now;
        /* forgotten after a while out of sight, or at once when more than four card widths off */
        if ((a->away && now - a->away >= G_FORGET_US) || fabsf(a->x - w / 2) > 4 * w ||
            fabsf(a->y - h / 2) > 4 * w) {
            a->used = false;
            continue;
        }
        if (game_present(a, now)) live++;
    }
    return live;
}

/* Lets the next monster appear, a few seconds after the last one has gone. */
static void schedule_spawn(game *g, uint64_t now, int live, int card_w, int card_h) {
    if (!g->next_spawn) g->next_spawn = now + G_SPAWN_US / 2;
    if (live >= G_LIVE)
        g->occupied = true;
    else if (g->next_spawn != G_NEVER) {
        if (g->occupied) { /* it just went: a few seconds of peace */
            g->occupied = false;
            g->next_spawn =
                now + G_PAUSE_MIN_US + (uint64_t)(chance(g) * (float)(G_PAUSE_MAX_US - G_PAUSE_MIN_US));
        }
        if (now >= g->next_spawn) {
            spawn(g, now, card_w, card_h);
            g->occupied = true;
        }
    }
}

/* ---- soft correction ------------------------------------------------------------------------- */

/* Makes up part of what is left of a correction, by the time since the last step. */
static void settle(game *g, uint64_t now) {
    const float keep =
        !g->stepped || now <= g->stepped ? 1 : powf(.5f, (float)(now - g->stepped) / G_SETTLE_HALF_US);
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g->a[i];
        a->ox *= keep;
        a->oy *= keep;
        a->os *= keep;
        if (!g->soft || (fabsf(a->ox) < .5f && fabsf(a->oy) < .5f && fabsf(a->os) < .5f))
            a->ox = a->oy = a->os = 0;
    }
}

/* ---- turned views ---------------------------------------------------------------------------- */

/* The drone flying left moves the picture to the right. Turning on the spot does the same: the
 * picture alone cannot tell the two apart. The averaged sideways speed picks the view; the two
 * thresholds of each keep it from flickering. A monster that walks shows its side when the flight asks for
 * nothing. The view changes step by step, so that the monster is seen turning. */
static void turn_step(game *g, uint64_t now, float width) {
    if (g->stepped && now > g->stepped) {
        const float us = (float)(now - g->stepped), share = us / (us + G_TURN_SMOOTH_US);
        g->speed += share * (g->shifted / width / (us / 1e6f) - g->speed);
        g->shifted = 0;
    } else if (!g->stepped)
        g->shifted = 0;
    g->stepped = now;
    const float v = g->speed * (float)g->turning; /* > 0: face left */
    const float fast = fabsf(v);
    const int side = v > 0 ? -1 : 1,
              was = g->want * side > 0 ? abs(g->want) : 0; /* 0: it was the other side */
    if (fast > G_SIDE_ON || (was == 2 && fast > G_SIDE_OFF))
        g->want = 2 * side;
    else if (fast > G_TURN_ON || (was && fast > G_TURN_OFF))
        g->want = side;
    else
        g->want = 0;
    int want = g->want;
    for (int i = 0; i < G_MONSTERS && !want; i++)
        if (alive(&g->a[i]) && g->a[i].stride != 0) want = g->a[i].stride > 0 ? 2 : -2;
    static const int VIEW[] = { ART_LEFT_SIDE, ART_LEFT, ART_FRONT, ART_RIGHT, ART_RIGHT_SIDE };
    int at = 0;
    while (VIEW[at] != g->view) at++;
    if (at - 2 == want || now - g->viewed < G_TURN_US) return;
    g->view = VIEW[at + (want > at - 2 ? 1 : -1)];
    g->viewed = now;
}

/* ---- walking --------------------------------------------------------------------------------- */

/* A few steps to one side, a rest, a few steps back: over the ground, along the horizon. */
static void walk(game *g, g_monster *a, uint64_t now, float passed, int card_w, int card_h) {
    const bool flies = G_KIND[a->kind].flies;
    if (!g->walking || !g->tracking || a->aims_at || a->attack_at || a->away ||
        now - a->born < 2 * G_GROW_US || (a->hit_at && now - a->hit_at < 400000u)) {
        if (a->stride != 0) a->walk_until = now + 600000u;
        a->stride = 0;
        return;
    }
    if (!a->walk_until) a->walk_until = now + 1000000u + (uint64_t)(chance(g) * 1000000.0f);
    if (now >= a->walk_until) {
        if (a->stride != 0) {
            a->stride = 0;
            a->walk_until = now + 1200000u + (uint64_t)(chance(g) * 2200000.0f);
        } else { /* back where it came from, or into the picture, or as chance has it */
            const float aside = (a->x - (float)card_w / 2) / (float)card_w, luck = chance(g);
            const bool right = fabsf(a->strayed) > .7f ? a->strayed < 0
                               : fabsf(aside) > .28f   ? aside < 0
                                                       : luck < .5f;
            a->stride = (flies ? .35f : .5f) * (right ? 1.0f : -1.0f);
            a->walk_until = now + 700000u + (uint64_t)(chance(g) * 1000000.0f);
        }
    }
    if (a->stride == 0) return;
    const float steps = a->stride * passed, was_x = a->x, was_y = a->y;
    a->strayed += steps;
    a->went += steps;
    a->x += steps * a->size * cosf(g->skyline.lean);
    a->y -= steps * a->size * sinf(g->skyline.lean);
    a->slope = slope_of(g, a->x, a->y, card_w, card_h);
    for (int i = 0; i < T_PLACES; i++) { /* in every remembered view too */
        a->home[i].x += a->x - was_x;
        a->home[i].y += a->y - was_y;
    }
}

/* ---- fireballs, attacks, pick-ups ------------------------------------------------------------ */

bool game_ball(const game *g, const g_ball *b, uint64_t now, int card_w, int card_h, float *x, float *y,
               float *size) {
    if (!b->used || now < b->born) return false;
    float t = (float)(now - b->born) / (float)G_BALL_US;
    if (t > 1) t = 1;
    *x = b->x0 + (b->x1 - b->x0) * t;
    *y = b->y0 + (b->y1 - b->y0) * t;
    game_ahead(g, card_w, card_h, x, y);
    *size = (float)card_h * (.03f + .17f * t * t);
    return true;
}

/* damage: at normal difficulty */
static void hurt(game *g, uint64_t now, int damage) {
    g->row = 0;
    g->health -= damage * G_LEVEL[g->level].damage / 100;
    g->hurt_at = now;
    if (g->health > 0) {
        event(g, PK_S_HURT);
        return;
    }
    event(g, g->health <= G_OVERKILL ? PK_S_DEAD_LOUD : PK_S_DEAD);
    g->health = 0;
    g->over_at = now;
    g->target = -1;
    g->beaten = game_note_best(g);
    if (g->beaten) event(g, PK_S_BEST);
}

/* The monster comes closer: larger, and its feet farther down on the ground. The same in every
 * remembered view: put back into one, it must not be as far away again as when that was first seen. */
static void approach(const game *g, g_monster *a, float factor, int card_w, int card_h) {
    const float was_x = a->x, was_y = a->y, on = G_KIND[a->kind].flies ? 1 : factor;
    a->size *= factor;
    a->slope *= on;
    if (!G_KIND[a->kind].flies) put_at(g, a->slope, &a->x, &a->y, card_w, card_h);
    for (int i = 0; i < T_PLACES; i++) {
        a->home[i].size *= factor;
        if (a->home[i].slope < NO_SLOPE) a->home[i].slope *= on;
        a->home[i].x += a->x - was_x;
        a->home[i].y += a->y - was_y;
    }
}

/* A bullet flies to where you were when the gun was raised: it misses if the picture has moved on far
 * enough since, by flying or turning. */
static void shoot_at_you(game *g, uint64_t now, const g_monster *a, int card_w, int card_h) {
    event_at(g, G_KIND[a->kind].shot, a->x, card_w);
    if (hypotf(a->x - a->aim_x, a->y - a->aim_y) <= G_LEVEL[g->level].dodge * (float)card_h) {
        hurt(g, now, 8);
        return;
    }
    g->dodged++;
    g->dodged_at = now;
}

/* A fireball flies to a little beside the crosshair, or the gun would always shoot it down by itself. */
static void throw_ball(game *g, uint64_t now, const g_monster *a, int card_w, int card_h) {
    for (int i = 0; i < G_BALLS; i++) {
        if (g->ball[i].used) continue;
        const g_monster s = game_seen(g, a, card_w, card_h);
        const float h = (float)card_h, side = chance(g) < .5f ? -.14f : .14f;
        g->ball[i] = (g_ball){ .x0 = s.x,
                               .y0 = s.y,
                               .x1 = (float)card_w / 2 + side * h,
                               .y1 = h / 2,
                               .born = now,
                               .used = true,
                               .blue = G_KIND[a->kind].scale >= 1.2f,
                               .hit = G_KIND[a->kind].hit };
        event_at(g, G_KIND[a->kind].shot, a->x, card_w);
        return;
    }
}

/* from one attack to the next, shorter from round to round */
static uint64_t rest(game *g) {
    const int round = game_round(g) < G_ROUNDS - 1 ? game_round(g) : G_ROUNDS - 1;
    return (uint64_t)((3000000.0f + chance(g) * 2000000.0f) * G_LEVEL[g->level].pause *
                      (1 - .1f * (float)round));
}

/* from the beginning of an attack until it does its work */
static uint64_t until_struck(const g_monster *a) {
    return G_KIND[a->kind].attack == G_BULLET_SHOT ? G_BULLET_US : G_ATTACK_US / 2;
}

float game_threat(const game *g, const g_monster *a, uint64_t now) {
    if (!a->aims_at || a->struck || a->died || g->over_at || now < a->aims_at) return -1;
    return fminf((float)(now - a->aims_at) / (float)(G_LEVEL[g->level].warn + until_struck(a)), 1);
}

/* It gives up what it was about to do, and tries again after `later`. */
static void put_off(g_monster *a, uint64_t now, uint64_t later) {
    a->aims_at = a->attack_at = 0;
    a->next_attack = now + later;
}

/* A living monster: comes closer if it bites or you hold the saw, and attacks in its own time. It takes aim
 * first, so that there is time to see it and to do something about it. */
static void act(game *g, uint64_t now, g_monster *a, float passed, int card_w, int card_h) {
    const g_kind *k = &G_KIND[a->kind];
    const float h = (float)card_h;
    if (now - a->born < G_GROW_US) return;
    float grow = k->attack == G_BITE ? .06f : 0;
    if (G_ARMS[g->weapon].melee) grow += .08f;
    if (grow > 0 && a->size < .4f * h) approach(g, a, 1 + grow * passed, card_w, card_h);
    if (!a->aims_at && !a->attack_at) {
        if (now < a->next_attack || a->away) return;
        if (k->attack == G_BITE && a->size < .3f * h) return; /* not close enough yet */
        a->aims_at = now;
        a->struck = false;
        return;
    }
    if (!a->attack_at) {
        if (a->away) { /* nobody would see what is coming */
            put_off(a, now, G_FIND_US);
            return;
        }
        if (now - a->aims_at < G_LEVEL[g->level].warn) return;
        a->attack_at = now;
        a->aim_x = a->x;
        a->aim_y = a->y;
        event_at(g, k->act, a->x, card_w);
        return;
    }
    if (!a->struck && now - a->attack_at >= until_struck(a)) {
        a->struck = true;
        a->aims_at = 0;
        if (k->attack == G_BITE) {
            event(g, k->hit);
            hurt(g, now, 15);
        } else if (k->attack == G_BULLET_SHOT)
            shoot_at_you(g, now, a, card_w, card_h);
        else
            throw_ball(g, now, a, card_w, card_h);
    }
    if (now - a->attack_at >= G_ATTACK_US) {
        /* the time it takes to aim is part of the pause */
        const uint64_t pause = rest(g), warn = G_LEVEL[g->level].warn;
        put_off(a, now, pause > warn ? pause - warn : 0);
    }
}

/* The picture is not being followed, or there was none: attacks are broken off and fireballs hang in the air, because
 * getting out of their way would not be noticed. */
static void hold_fire(game *g, uint64_t now, uint64_t since) {
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g->a[i];
        if (!alive(a)) continue;
        if (!a->struck) a->aims_at = a->attack_at = 0;
        if (a->next_attack < now + G_FIND_US) a->next_attack = now + G_FIND_US;
    }
    for (int i = 0; i < G_BALLS; i++)
        if (g->ball[i].used) g->ball[i].born += since;
}

/* Fireballs that have arrived hit you unless you have turned or flown out of their way. */
static void balls_step(game *g, uint64_t now, int card_w, int card_h) {
    for (int i = 0; i < G_BALLS; i++) {
        g_ball *b = &g->ball[i];
        if (!b->used || now - b->born < G_BALL_US) continue;
        float x, y, size;
        const bool shown = game_ball(g, b, now, card_w, card_h, &x, &y, &size);
        b->used = false;
        if (shown && hypotf(x - (float)card_w / 2, y - (float)card_h / 2) < .15f * (float)card_h) {
            event(g, b->hit);
            hurt(g, now, 20);
        }
    }
}

/* What a killed monster leaves: health if you are hurt (every second time), otherwise ammunition
 * for the weapon that comes next, or for the one in his hands if he chooses it himself. */
static void leave_drop(game *g, uint64_t now, const g_monster *a, int card_w, int card_h) {
    int slot = 0;
    for (int i = 0; i < G_DROPS; i++) {
        if (!g->drop[i].used) {
            slot = i;
            break;
        }
        if (g->drop[i].born < g->drop[slot].born) slot = i; /* the oldest makes way */
    }
    const float size = .1f * (float)card_h;
    const bool stays = g->own_weapon && G_ARMS[g->weapon].mag;
    const g_weapon *next = &G_ARMS[(g->weapon + !stays) % G_WEAPONS];
    /* on the ground, where the monster stood */
    const float down = G_KIND[a->kind].flies ? 0 : fmaxf(0, G_KIND[a->kind].feet * a->size - size * .4f);
    const float x = a->x + down * sinf(g->skyline.lean), y = a->y + down * cosf(g->skyline.lean);
    g->drop[slot] = (g_drop){ .x = x,
                              .y = y,
                              .slope = slope_of(g, x, y, card_w, card_h),
                              .size = size,
                              .first = size,
                              .born = now,
                              .used = true,
                              .health = g->health < G_HEALTH && (g->kills & 1),
                              .pool = next->pool };
}

static void collect(game *g, uint64_t now, g_drop *d) {
    d->used = false;
    g->took_at = now;
    g->took_health = d->health;
    event(g, PK_S_ITEM);
    if (d->health) {
        g->health = g->health + 25 > G_HEALTH ? G_HEALTH : g->health + 25;
        return;
    }
    g->pool[d->pool] += G_POOL_FULL[d->pool] / 4;
    if (g->pool[d->pool] > G_POOL_FULL[d->pool]) g->pool[d->pool] = G_POOL_FULL[d->pool];
}

/* Pick-ups: taken by holding the crosshair on one, or by flying up to it (it has grown to nearly
 * twice its size near the middle of the picture). */
static void drops_step(game *g, uint64_t now, bool aiming_free, int card_w, int card_h) {
    for (int i = 0; i < G_DROPS; i++) {
        g_drop *d = &g->drop[i];
        if (!d->used) continue;
        if (now - d->born >= G_DROP_US) {
            d->used = false;
            continue;
        }
        float x = d->x, y = d->y;
        game_ahead(g, card_w, card_h, &x, &y);
        const float dx = fabsf(x - (float)card_w / 2), dy = fabsf(y - (float)card_h / 2);
        if (d->size >= 1.8f * d->first && dx < .2f * (float)card_h && dy < .25f * (float)card_h) {
            collect(g, now, d);
            continue;
        }
        if (!aiming_free || !game_aimed(g, x, y, d->size, card_w, card_h) || now - d->born < 500000u) {
            d->aimed = 0;
            continue;
        }
        if (!d->aimed)
            d->aimed = now;
        else if (now - d->aimed >= G_COLLECT_US)
            collect(g, now, d);
    }
}

/* ---- shooting -------------------------------------------------------------------------------- */

/* A point on the card seen from the crosshair: how far along the horizon and how far down from it. */
static void from_crosshair(const game *g, float x, float y, int card_w, int card_h, float *along,
                           float *down) {
    const float dx = x - (float)card_w / 2, dy = y - (float)card_h / 2;
    const float sinus = sinf(g->skyline.lean), cosine = cosf(g->skyline.lean);
    *along = dx * cosine - dy * sinus;
    *down = dx * sinus + dy * cosine;
}

/* With turn_only: all that lies in the direction the nose points to is on the line through the crosshair straight
 * down and up, across the horizon. It has to be in the picture, though. */
bool game_aimed(const game *g, float x, float y, float size, int card_w, int card_h) {
    const float w = (float)card_w, h = (float)card_h;
    if (!g->turn_only) return fabsf(x - w / 2) <= size / 2 && fabsf(y - h / 2) <= size / 2;
    float along, down;
    from_crosshair(g, x, y, card_w, card_h, &along, &down);
    return fabsf(along) <= size / 2 && x >= 0 && x < w && y >= 0 && y < h;
}

void game_sight(const game *g, int card_w, int card_h, float *x, float *y) {
    const float down = g->slid * g->sight;
    *x = (float)card_w / 2 + down * sinf(g->skyline.lean);
    *y = (float)card_h / 2 + down * cosf(g->skyline.lean);
}

/* Takes the sight to the height of the monster that is aimed at, or back to the crosshair. */
static void slide(game *g, float passed, int card_w, int card_h) {
    const bool on = g->turn_only && g->target >= 0;
    if (on) {
        const g_monster a = game_seen(g, &g->a[g->target], card_w, card_h);
        float along;
        from_crosshair(g, a.x, a.y, card_w, card_h, &along, &g->sight);
    }
    const float by = passed * 1e6f / G_SLIDE_US;
    g->slid = on ? fminf(g->slid + by, 1) : fmaxf(g->slid - by, 0);
}

/* The monster under the crosshair (the nearest, that is largest, of several), -1 none. */
static int under_crosshair(const game *g, uint64_t now, int card_w, int card_h) {
    int under = -1;
    for (int i = 0; i < G_MONSTERS; i++) {
        if (!alive(&g->a[i]) || now - g->a[i].born < G_GROW_US) continue;
        const g_monster a = game_seen(g, &g->a[i], card_w, card_h);
        if (!game_aimed(g, a.x, a.y, a.size, card_w, card_h)) continue;
        if (under < 0 || g->a[i].size > g->a[under].size) under = i;
    }
    return under;
}

/* a fireball under the crosshair, -1 none; only in the second half of its flight, so that it does
 * not take the shots meant for the monster that throws it */
static int ball_under(const game *g, uint64_t now, int card_w, int card_h) {
    for (int i = 0; i < G_BALLS; i++) {
        float x, y, s;
        if (g->ball[i].used && now - g->ball[i].born >= G_BALL_US / 2 &&
            game_ball(g, &g->ball[i], now, card_w, card_h, &x, &y, &s) &&
            hypotf(x - (float)card_w / 2, y - (float)card_h / 2) < s / 2 + 20)
            return i;
    }
    return -1;
}

static bool ready(const game *g, uint64_t now) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    return (!arm->mag || g->ammo > 0) && (!g->shots || now - g->shot_at >= arm->shot_us);
}

/* one round leaves the gun */
static void fire(game *g, uint64_t now) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    g->shots++;
    g->shot_at = now;
    event(g, arm->sound);
    if (arm->mag) g->ammo--;
}

/* One shot at the monster in slot `at`: damage, kill, score, the next weapon. */
static void shoot(game *g, uint64_t now, int at, int card_w, int card_h) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    g_monster *a = &g->a[at];
    fire(g, now);
    g->hits++;
    a->hit_at = now;
    a->stop_us = 30000u + 10000u * (uint64_t)(arm->damage < 8 ? arm->damage : 8);
    if (!g->calm || !a->shown_hit || now - a->shown_hit >= G_CALM_US) a->shown_hit = now;
    a->hp -= arm->damage;
    if (a->hp > 0) {
        /* A hit may put it off. What a fast gun does in the time of one shot of the shotgun counts as much as
         * that, or nothing would ever shoot back at it. */
        const float share = fminf((float)arm->shot_us / 900000.0f, 1);
        if (a->aims_at && chance(g) * 256 < (float)G_KIND[a->kind].flinch * share)
            put_off(a, now, rest(g) / 2);
        if (!a->cried_at || now - a->cried_at >= G_PAIN_US) {
            a->cried_at = now;
            event_at(g, G_KIND[a->kind].pain, a->x, card_w);
        }
        return;
    }
    a->hp = 0;
    a->died = now;
    a->aims_at = a->attack_at = 0;
    a->blown = arm->damage >= 8 || (g->kills & 1);
    g->kills++;
    const int counted = game_times(g);
    g->row++;
    if (game_times(g) > counted) g->rose_at = now;
    g->score += (unsigned)(G_POINTS * a->max_hp / 3 * game_times(g));
    const int healed = g->health + G_LEVEL[g->level].heal;
    g->health = healed > G_HEALTH ? G_HEALTH : healed;
    event_at(g, voice(g, a, G_KIND[a->kind].die), a->x, card_w);
    if (a->blown) event_at(g, PK_S_GIBS, a->x, card_w);
    if (arm->sound == PK_S_MISSILE || arm->sound == PK_S_SKAG) event_at(g, PK_S_BOOM, a->x, card_w);
    leave_drop(g, now, a, card_w, card_h);
    if (!g->own_weapon) next_weapon(g, now);
}

/* An empty magazine is filled from the pool by itself. With nothing left there either, the next
 * weapon comes up: without this a game could never go on (no ammunition, so no kill, so no pick-up). */
static void reload(game *g, uint64_t now) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    if (!arm->mag) return;
    const bool breaks = g->weapon == G_BREAKS; /* open, two shells in, shut */
    if (g->reload_at) {
        if (breaks && !g->loaded && now - g->reload_at >= arm->reload_us / 2) {
            g->loaded = true;
            event(g, PK_S_BREAK_LOAD);
        }
        if (now - g->reload_at < arm->reload_us) return;
        const int n = g->pool[arm->pool] / arm->cost < arm->mag ? g->pool[arm->pool] / arm->cost : arm->mag;
        g->ammo = n;
        g->pool[arm->pool] -= n * arm->cost;
        g->reload_at = 0;
        event(g, PK_S_BREAK_SHUT);
    } else if (!g->ammo && g->pool[arm->pool] >= arm->cost) {
        g->reload_at = now;
        g->loaded = false;
        event(g, breaks ? PK_S_BREAK_OPEN : PK_S_PUMP);
    } else if (!g->ammo) {
        event(g, PK_S_EMPTY);
        next_weapon(g, now);
    }
}

/* ---- one step -------------------------------------------------------------------------------- */

void game_step(game *g, uint64_t now, int card_w, int card_h) {
    g->nevents = 0;
    const float passed = !g->stepped || now <= g->stepped ? 0 : fminf((float)(now - g->stepped) / 1e6f, .2f);
    const uint64_t since = !g->stepped || now <= g->stepped ? 0 : now - g->stepped;
    if (!g->score || g->level < g->easiest) g->easiest = g->level;
    settle(g, now); /* before turn_step, which moves g->stepped on */
    turn_step(g, now, (float)card_w);
    const bool swap = g->swap;
    g->swap = false;
    if (g->over_at) {
        g->slid = 0;
        if (now - g->over_at >= G_OVER_US) new_round(g);
        return;
    }
    g->played += since > G_GAP_US ? 0 : since; /* not while there was no video */
    schedule_spawn(g, now, retire(g, now, card_w, card_h), card_w, card_h);
    if (!g->tracking || since > G_GAP_US) hold_fire(g, now, since);
    for (int i = 0; i < G_MONSTERS && !g->over_at; i++)
        if (alive(&g->a[i])) {
            act(g, now, &g->a[i], passed, card_w, card_h);
            walk(g, &g->a[i], now, passed, card_w, card_h);
        }
    if (!g->over_at) balls_step(g, now, card_w, card_h);
    if (g->over_at) { /* everything stops */
        memset(g->ball, 0, sizeof g->ball);
        memset(g->drop, 0, sizeof g->drop);
        return;
    }
    if (swap) swap_weapon(g, now);
    reload(g, now);

    /* shooting is automatic, unless the player does it: keep the crosshair on a fireball or a monster */
    const bool close_only = G_ARMS[g->weapon].melee;
    const int ball = ball_under(g, now, card_w, card_h);
    const int under = under_crosshair(g, now, card_w, card_h);
    drops_step(g, now, under < 0 && ball < 0, card_w, card_h);
    if (under != g->target) {
        g->target = under;
        g->aim_since = now;
    }
    slide(g, passed, card_w, card_h);
    if (g->by_hand && !g->pulled) return;
    if (ball >= 0 && !close_only) {
        if (ready(g, now)) {
            fire(g, now);
            g->ball[ball].used = false;
            event(g, g->ball[ball].hit);
        }
        return;
    }
    if (!ready(g, now)) return;
    const bool in_reach = under >= 0 && (!close_only || game_seen(g, &g->a[under], card_w, card_h).size >=
                                                            .22f * (float)card_h);
    if (in_reach && (g->by_hand || now - g->aim_since >= G_AIM_US))
        shoot(g, now, under, card_w, card_h);
    else if (g->by_hand)
        fire(g, now); /* a miss */
}
