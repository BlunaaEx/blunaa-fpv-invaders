// SPDX-License-Identifier: AGPL-3.0-or-later
/* The rules of the game (see game.h). */
#include "game.h"
#include <math.h>
#include <string.h>

/*                            name   damage  mag  from  shot_us  reload_us    colour */
const g_weapon G_ARMS[G_WEAPONS] = {
    { "PULSE", 1, G_MAG, 0, G_SHOT_US, G_RELOAD_US, 0xFF38E1FFu },
    { "TWIN", 1, 16, 5, 170000u, G_RELOAD_US, 0xFF3DFFA2u },
    { "NOVA", 3, 6, 12, 420000u, 1800000u, 0xFFFF7BE5u },
};

void game_init(game *g, uint32_t seed) {
    memset(g, 0, sizeof *g);
    g->target = -1;
    g->ammo = G_MAG;
    g->rng = seed ? seed : 1;            /* the generator would stay at 0 */
    g->turning = 1;
}

/* xorshift: 0 <= result < 1 */
static float chance(game *g) {
    g->rng ^= g->rng << 13, g->rng ^= g->rng >> 17, g->rng ^= g->rng << 5;
    return (float)(g->rng >> 8) / 16777216.0f;
}

/* ---- following the camera -------------------------------------------------------------------- */

/* a motion in tracker px as one in card px: only the shift has a unit */
static motion scaled(motion m, float k) { return (motion){ m.a, m.b, m.tx * k, m.ty * k }; }

/* where the card point x, y is after the motion m (which turns and zooms about the card's centre) */
static void move_point(float k1, motion m, int w, int h, float *x, float *y) {
    const float cx = (float)w / 2, cy = (float)h / 2;
    float u = *x - cx, v = *y - cy;
    motion_point(m, k1, hypotf(cx, cy), &u, &v);
    *x = cx + u, *y = cy + v;
}

/* monsters stay visible (at least 36 px) and never grow beyond the card's height */
static float fit_size(float size, int card_h) {
    return size > (float)card_h ? (float)card_h : size < 36 ? 36 : size;
}

void game_move(game *g, motion m, float k, int card_w, int card_h) {
    const motion c = scaled(m, k);
    const float zoom = hypotf(m.a, m.b);
    g->shifted += c.tx;                  /* for the turned views, see turn_step */
    for (int i = 0; i < G_ALIENS; i++) {
        g_alien *a = &g->a[i];
        if (!a->used) continue;
        move_point(g->k1, c, card_w, card_h, &a->x, &a->y);
        a->size = fit_size(a->size * zoom, card_h);
    }
}

void game_place(game *g, int place, unsigned serial, motion from, bool returned, float k, int card_w, int card_h) {
    if (place < 0 || place >= T_PLACES || !serial) return;
    const motion to = scaled(from, k), back = motion_inverse(to);
    const float zoom = hypotf(from.a, from.b);
    for (int i = 0; i < G_ALIENS; i++) {
        g_alien *a = &g->a[i];
        if (!a->used) continue;
        if (a->home[place].serial != serial) {   /* first time in this view: note it in the view's own frame */
            float x = a->x, y = a->y;
            move_point(g->k1, back, card_w, card_h, &x, &y);
            a->home[place].serial = serial, a->home[place].x = x, a->home[place].y = y;
            a->home[place].size = a->size / zoom;
        } else if (returned) {                   /* seen here before: back to the noted place */
            const float was_x = a->x + a->ox, was_y = a->y + a->oy, was_size = a->size + a->os;
            a->x = a->home[place].x, a->y = a->home[place].y;
            move_point(g->k1, to, card_w, card_h, &a->x, &a->y);
            a->size = fit_size(a->home[place].size * zoom, card_h);
            /* soft: shown where it was, game_step closes the gap. A gap of more than a quarter
             * of the card is jumped: gliding that far would look like flying. */
            a->ox = was_x - a->x, a->oy = was_y - a->y, a->os = was_size - a->size;
            if (!g->soft || fabsf(a->ox) > (float)card_w / 4 || fabsf(a->oy) > (float)card_w / 4)
                a->ox = a->oy = a->os = 0;
        }
    }
}

void game_shown(const game *g, const g_alien *a, int card_w, int card_h, float *x, float *y) {
    *x = a->x + a->ox, *y = a->y + a->oy;
    if (g->led) move_point(g->k1, g->lead, card_w, card_h, x, y);
}

g_alien game_seen(const game *g, const g_alien *a, int card_w, int card_h) {
    g_alien s = *a;
    game_shown(g, a, card_w, card_h, &s.x, &s.y);
    if (g->led || a->os != 0) s.size = fit_size((a->size + a->os) * (g->led ? hypotf(g->lead.a, g->lead.b) : 1), card_h);
    s.ox = s.oy = s.os = 0;              /* already in the copy */
    /* only the copy is limited: the world keeps the true size, so flying back shrinks it as before */
    if (g->max_share > 0 && s.size > g->max_share * (float)card_h) s.size = g->max_share * (float)card_h;
    return s;
}

void game_late(const game *g, const g_alien *a, motion newer, float remain, int card_w, int card_h,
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

static bool alive(const g_alien *a) { return a->used && !a->died; }

/* A new monster at a random place of the card. */
static void spawn(game *g, uint64_t now, int w, int h) {
    for (int i = 0; i < G_ALIENS; i++)          /* one at a time: one left far behind makes way */
        if (g->a[i].used && !g->a[i].died) g->a[i].used = false;
    int slot = -1;
    for (int i = 0; i < G_ALIENS && slot < 0; i++)
        if (!g->a[i].used) slot = i;
    if (slot >= 0) {
        g_alien *a = &g->a[slot];
        /* the order of the calls of chance() is part of the behaviour: size, then x and y */
        const float size = (float)h * (0.14f + 0.10f * chance(g));
        float x, y;
        int tries = 0;
        do {                                       /* never right under the crosshair */
            x = (float)w * (0.12f + 0.76f * chance(g));
            y = (float)h * (0.18f + 0.50f * chance(g));
        } while (fabsf(x - (float)w / 2) < size && fabsf(y - (float)h / 2) < size && ++tries < 20);
        /* with better weapons heavier ones join: every 4th a brute, every 5th an overlord */
        const unsigned n = g->spawned;
        const int kind = g->weapon >= 2 && n % 5 == 4 ? 4 : g->weapon >= 1 && n % 4 == 3 ? 3 : (int)(n % 3);
        const int hp = kind == 4 ? G_LORD_HP : kind == 3 ? G_BRUTE_HP : G_HP;
        const float grown = size * (kind == 4 ? 1.7f : kind == 3 ? 1.35f : 1.0f);
        *a = (g_alien){ .x = x, .y = y, .size = grown, .born = now, .hp = hp, .max_hp = hp, .kind = kind, .used = true };
        g->spawned++;
    }
}

/* Drops bursts that have ended and monsters that were left behind. Returns how many monsters still
 * count as present: the living ones that are on the card or left it only a short while ago. */
static int retire(game *g, uint64_t now, int card_w, int card_h) {
    const float w = (float)card_w, h = (float)card_h;
    int live = 0;
    for (int i = 0; i < G_ALIENS; i++) {
        g_alien *a = &g->a[i];
        if (!a->used) continue;
        if (a->died) {
            if (now - a->died >= G_BURST_US) a->used = false;
            continue;
        }
        const g_alien seen = game_seen(g, a, card_w, card_h);
        if (seen.x >= 0 && seen.x < w && seen.y >= 0 && seen.y < h) a->away = 0;
        else if (!a->away) a->away = now;
        /* forgotten after a while out of sight, or at once when more than four card widths off */
        if ((a->away && now - a->away >= G_FORGET_US) || fabsf(a->x - w / 2) > 4 * w || fabsf(a->y - h / 2) > 4 * w) {
            a->used = false;
            continue;
        }
        if (!a->away || now - a->away < G_AWAY_US) live++;
    }
    return live;
}

/* Lets the next monster appear, a few seconds after the last one has gone. */
static void schedule_spawn(game *g, uint64_t now, int live, int card_w, int card_h) {
    if (!g->next_spawn) g->next_spawn = now + G_SPAWN_US / 2;
    if (live >= G_LIVE) g->occupied = true;
    else if (g->next_spawn != G_NEVER) {
        if (g->occupied) {                       /* it just went: a few seconds of peace */
            g->occupied = false;
            g->next_spawn = now + G_PAUSE_MIN_US + (uint64_t)(chance(g) * (float)(G_PAUSE_MAX_US - G_PAUSE_MIN_US));
        }
        if (now >= g->next_spawn) spawn(g, now, card_w, card_h), g->occupied = true;
    }
}

/* ---- soft correction ------------------------------------------------------------------------- */

/* Makes up part of what is left of a correction, by the time since the last step. */
static void settle(game *g, uint64_t now) {
    const float keep = !g->stepped || now <= g->stepped ? 1 : powf(.5f, (float)(now - g->stepped) / G_SETTLE_HALF_US);
    for (int i = 0; i < G_ALIENS; i++) {
        g_alien *a = &g->a[i];
        a->ox *= keep, a->oy *= keep, a->os *= keep;
        if (!g->soft || (fabsf(a->ox) < .5f && fabsf(a->oy) < .5f && fabsf(a->os) < .5f)) a->ox = a->oy = a->os = 0;
    }
}

/* ---- turned views ---------------------------------------------------------------------------- */

/* The drone flying left moves the picture to the right. Turning on the spot does the same: the
 * picture alone cannot tell the two apart. The averaged sideways speed picks the view; the two
 * thresholds keep it from flickering. */
static void turn_step(game *g, uint64_t now, float width) {
    if (g->stepped && now > g->stepped) {
        const float us = (float)(now - g->stepped), share = us / (us + G_TURN_SMOOTH_US);
        g->speed += share * (g->shifted / width / (us / 1e6f) - g->speed);
        g->shifted = 0;
    } else if (!g->stepped) g->shifted = 0;
    g->stepped = now;
    const float v = g->speed * (float)g->turning;        /* > 0: face left */
    if (g->view == ART_LEFT && v < G_TURN_OFF) g->view = ART_FRONT;
    if (g->view == ART_RIGHT && v > -G_TURN_OFF) g->view = ART_FRONT;
    if (v > G_TURN_ON) g->view = ART_LEFT;
    else if (v < -G_TURN_ON) g->view = ART_RIGHT;
}

/* ---- shooting -------------------------------------------------------------------------------- */

/* The monster under the crosshair (the nearest, that is largest, of several), -1 none. */
static int under_crosshair(const game *g, uint64_t now, int card_w, int card_h) {
    const float w = (float)card_w, h = (float)card_h;
    int under = -1;
    for (int i = 0; i < G_ALIENS; i++) {
        if (!alive(&g->a[i]) || now - g->a[i].born < G_GROW_US) continue;
        const g_alien a = game_seen(g, &g->a[i], card_w, card_h);
        if (fabsf(a.x - w / 2) > a.size / 2 || fabsf(a.y - h / 2) > a.size / 2) continue;
        if (under < 0 || g->a[i].size > g->a[under].size) under = i;
    }
    return under;
}

/* One shot at the monster in slot `at`: damage, kill, score, reload, next weapon. */
static void shoot(game *g, uint64_t now, int at) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    g_alien *a = &g->a[at];
    g->ammo--, g->shots++, g->hits++, g->shot_at = now, a->hit_at = now;
    a->hp -= arm->damage;
    if (a->hp <= 0) {
        a->hp = 0, a->died = now, g->kills++, g->target = -1;
        g->score += G_POINTS * (a->kind == 4 ? 6 : a->kind == 3 ? 3 : 1);
    }
    if (!g->ammo) g->reload_at = now;
    if (g->weapon + 1 < G_WEAPONS && g->kills >= G_ARMS[g->weapon + 1].from_kills) {   /* a new weapon */
        g->weapon++;
        g->ammo = G_ARMS[g->weapon].mag, g->reload_at = 0, g->unlocked_at = now;
    }
}

/* ---- one step -------------------------------------------------------------------------------- */

void game_step(game *g, uint64_t now, int card_w, int card_h) {
    settle(g, now);                      /* before turn_step, which moves g->stepped on */
    turn_step(g, now, (float)card_w);
    schedule_spawn(g, now, retire(g, now, card_w, card_h), card_w, card_h);

    const g_weapon *arm = &G_ARMS[g->weapon];
    if (g->reload_at && now - g->reload_at >= arm->reload_us) g->ammo = arm->mag, g->reload_at = 0;

    /* shooting is automatic: keep the crosshair on a monster */
    const int under = under_crosshair(g, now, card_w, card_h);
    if (under != g->target) g->target = under, g->aim_since = now;
    if (under < 0 || !g->ammo || now - g->aim_since < G_AIM_US || (g->shots && now - g->shot_at < arm->shot_us)) return;
    shoot(g, now, under);
}
