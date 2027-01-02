// SPDX-License-Identifier: AGPL-3.0-or-later
/* The scene part of the picture: monsters, target lock, off-screen arrow, gun and crosshair. */
#include "draw.h"
#include <math.h>
#include <stddef.h>
#include "art.h"

float draw_bob(const g_monster *a, int slot, uint64_t now) {
    if (!G_KIND[a->kind].flies) return 0; /* its feet stay on the ground */
    return sinf((float)(game_still(a, now) % 6283185u) / 260000.0f + (float)slot * 2) * a->size * .04f;
}

/* a filled rectangle, clipped, over what is there; used for the flying cubes */
static void rect(surface s, float fx, float fy, float fw, float fh, uint32_t c) {
    int x0 = (int)lroundf(fx), y0 = (int)lroundf(fy), x1 = (int)lroundf(fx + fw), y1 = (int)lroundf(fy + fh);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > s.w) x1 = s.w;
    if (y1 > s.h) y1 = s.h;
    if (x1 <= x0 || y1 <= y0 || !(c >> 24)) return;
    for (int y = y0; y < y1; y++) {
        uint32_t *row = s.px + (size_t)y * (size_t)s.w;
        for (int x = x0; x < x1; x++)
            if (c >> 24 == 255 || !(row[x] >> 24))
                row[x] = c;
            else
                gfx_blend(row + x, c, 255);
    }
    if (s.dirty) {
        const int cols = (s.w + GFX_TILE - 1) / GFX_TILE;
        for (int j = y0 / GFX_TILE; j * GFX_TILE < y1; j++)
            for (int i = x0 / GFX_TILE; i * GFX_TILE < x1; i++) s.dirty[j * cols + i] = 1;
    }
}

/* a picture of pack_data.c, its middle at x, y, `scale` px for one of its own */
static void stamp(surface s, int n, float x, float y, float scale) {
    const surface p = art_picture(n, NULL, NULL);
    if (p.px)
        gfx_sprite_coarse(s, p, x - (float)p.w * scale / 2, y - (float)p.h * scale / 2, (float)p.w * scale,
                          (float)p.h * scale, 0);
}

/* a repeatable number 0..1 for piece n */
static float noise(unsigned n) {
    n = n * 2654435761u ^ n >> 13;
    return (float)(n % 1024u) / 1023.0f;
}

int draw_frame(const g_monster *a, int slot, uint64_t now) {
    now = game_still(a, now);
    if (a->attack_at && now >= a->attack_at) {
        const int k = (int)((now - a->attack_at) * 3 / G_ATTACK_US);
        return 5 + (k > 2 ? 2 : k);
    }
    if (a->hit_at && now - a->hit_at < 200000u) return 4;
    if (a->standing) return (int)((now / 700000u + (uint64_t)slot) % 2); /* from one leg to the other */
    return (int)((now / (a->calm ? 280000u : 110000u) + (uint64_t)slot * 3) % 4);
}

/* a point given from the monster's middle as if it stood upright, on the card */
static void leaning(const g_monster *a, float along, float down, float *x, float *y) {
    const float sinus = sinf(a->lean), cosine = cosf(a->lean);
    *x = a->x + along * cosine + down * sinus;
    *y = a->y + down * cosine - along * sinus;
}

/* on the ground under its feet; strength 0..255 */
static void shadow(surface s, const g_monster *a, float size, unsigned strength) {
    if (a->ground <= 0 || G_KIND[a->kind].flies) return; /* that of a flyer: draw_shadow_below */
    float x, y;
    leaning(a, 0, G_KIND[a->kind].feet * size - .02f * size, &x, &y);
    gfx_shadow(s, x, y, size * .42f, size * .42f * a->ground, a->lean, strength);
}

/* The dead monster: blown into its cubes, or burning up from the feet, once the hit stop is over. */
static void death(surface s, const g_monster *a, int slot, uint64_t now, int view) {
    static uint32_t cell[PK_GRID * PK_GRID];
    const float t = (float)(now - a->died - a->stop_us) / (float)(G_DEATH_US - a->stop_us);
    if (t >= 1) return;
    art_cells(a->kind, view, 4, cell);
    const float side = a->size * 1.1f, c = side * ART_CUBE / ART_SIDE, mid = PK_GRID / 2.0f;
    if (!a->blown) shadow(s, a, a->size, (unsigned)(150 * (1 - t)));
    for (int y = 0; y < PK_GRID; y++)
        for (int x = 0; x < PK_GRID; x++) {
            uint32_t col = cell[y * PK_GRID + x];
            if (!col) continue;
            const unsigned n = (unsigned)(y * PK_GRID + x + slot * 7919);
            float u = ((float)x - mid) * c, v = ((float)y - mid) * c, size = c; /* from its middle */
            unsigned alpha = 255;
            if (a->blown) { /* out from the middle, then falling */
                u += ((float)x - mid + (noise(n) - .5f) * 12) * c * t * 1.6f;
                v += ((float)y - mid - noise(n + 1) * 14) * c * t * 1.3f + t * t * a->size * .9f;
                size = c * (1 - t * .5f);
                alpha = (unsigned)(255 * (1 - t * t));
            } else { /* the fire climbs, embers rise */
                const float lit = (1 - (float)y / PK_GRID) * .55f + noise(n) * .15f;
                if (t > lit) {
                    const float e = (t - lit) / .35f;
                    if (e >= 1) continue;
                    col = e < .3f ? 0xFFFFE066u : e < .65f ? 0xFFFF7B1Au : 0xFFA01E0Au;
                    v -= e * e * a->size * .25f;
                    u += (noise(n + 2) - .5f) * e * c * 5;
                    size = c * (1 - e * .6f);
                    alpha = (unsigned)(255 * (1 - e * e));
                }
            }
            float px, py;
            leaning(a, u, v, &px, &py);
            rect(s, px, py, size + 1, size + 1, (col & 0x00FFFFFFu) | alpha << 24);
        }
    if (a->blown)
        stamp(s, PK_BOOM + (int)(t * 2 * PK_BOOM_N < PK_BOOM_N ? t * 2 * PK_BOOM_N : PK_BOOM_N - 1), a->x,
              a->y, a->size / 110.0f * (t < .5f ? 1 : 2 * (1 - t)));
}

/* a few cubes that break off where it was hit */
static void pieces(surface s, const g_monster *a, int slot, uint64_t now) {
    const float t = (float)(now - a->shown_hit) / HIT_SHOW_US;
    if (t >= 1) return;
    const float c = a->size * 1.1f * ART_CUBE / ART_SIDE;
    const unsigned alpha = (unsigned)(255 * (1 - t * t)) << 24;
    for (unsigned k = 0; k < 12; k++) {
        const unsigned n = k * 31u + (unsigned)slot * 7919u + (unsigned)(a->shown_hit / 1000u);
        float x, y;
        leaning(a, (noise(n) - .5f) * a->size * (.3f + t * 1.1f),
                (noise(n + 1) - .6f) * a->size * (.3f + t * .7f) + t * t * a->size * .5f, &x, &y);
        rect(s, x, y, c * 1.5f, c * 1.5f, alpha | (k % 3 ? 0x00B01820u : 0x00FF5030u));
    }
    stamp(s, PK_PUFF + (int)(t * PK_PUFF_N), a->x, a->y, a->size / 130.0f + 1);
}

void draw_monster_bobbed(surface s, const g_monster *a, int slot, uint64_t now, int view, bool coarse,
                         float bob) {
    if (a->died && now - a->died >= a->stop_us) {
        death(s, a, slot, now, view);
        return;
    }
    float size = a->size * 1.1f;
    if (now - a->born < G_GROW_US) size *= (float)(now - a->born) / (float)G_GROW_US;
    const bool flash = !a->calm && a->shown_hit && now - a->shown_hit < 120000u; /* white for 120 ms */
    shadow(s, a, size / 1.1f, 150);
    static const uint8_t AS_PAINTED[3] = { 16, 16, 16 };
    const bool lit = a->shade[0] || a->shade[1] || a->shade[2], walks = !G_KIND[a->kind].flies;
    /* the soles in the picture, which is drawn a tenth larger than the monster */
    const int feet =
        a->ground > 0 && walks ? (int)((float)ART_SIDE * (.5f + G_KIND[a->kind].feet / 1.1f)) : 0;
    const surface art = art_lit(a->kind, view, draw_frame(a, slot, now), lit ? a->shade : AS_PAINTED, feet);
    const bool rough = coarse && size > 2 * ART_SIDE;
    if (fabsf(a->lean) >= .01f) /* half a degree */
        gfx_sprite_turned(s, art, a->x, a->y + bob, size, size, a->lean, flash ? 160 : 0, rough);
    else
        (rough ? gfx_sprite_coarse : gfx_sprite)(s, art, a->x - size / 2, a->y + bob - size / 2, size, size,
                                                 flash ? 160 : 0);
    if (now - a->born < ART_SPAWN_US)
        stamp(s, PK_TFOG + (int)((now - a->born) * PK_TFOG_N / ART_SPAWN_US), a->x, a->y, a->size / 45.0f);
    if (a->shown_hit && now >= a->shown_hit) pieces(s, a, slot, now);
    /* hit points above the head, one bar */
    const float bar = a->size * .7f, top = -a->size * .64f;
    const float left = a->max_hp ? bar * (float)a->hp / (float)a->max_hp : 0;
    float x0, y0, x1, y1;
    leaning(a, -bar / 2, top, &x0, &y0);
    leaning(a, bar / 2, top, &x1, &y1);
    draw_line(s, x0, y0, x1, y1, 4, COL_EMPTY);
    leaning(a, -bar / 2 + left, top, &x1, &y1);
    if (left > 0) draw_line(s, x0, y0, x1, y1, 4, a->max_hp >= 10 ? COL_AMBER : COL_RED);
}

void draw_monster(surface s, const g_monster *a, int slot, uint64_t now, int view, bool coarse) {
    draw_monster_bobbed(s, a, slot, now, view, coarse, draw_bob(a, slot, now));
}

void draw_shadow_below(surface s, const game *g, const g_monster *a, uint64_t now) {
    float x, y, rx, ry, left = 1;
    if (!game_shadow(g, a, s.w, s.h, &x, &y, &rx, &ry)) return;
    if (a->died)
        left = 1 - (float)(now - a->died) / (float)G_DEATH_US;
    else if (now - a->born < G_GROW_US)
        left = (float)(now - a->born) / (float)G_GROW_US;
    if (left > 0) gfx_shadow(s, x, y, rx, ry, g->tilted ? g->skyline.lean : 0, (unsigned)(105 * left));
}

void draw_level(surface s, const game *g) {
    const float w = (float)s.w, sinus = sinf(g->skyline.lean), cosine = cosf(g->skyline.lean);
    const float x = w / 2 + g->skyline.drop * sinus, y = (float)s.h / 2 + g->skyline.drop * cosine;
    for (int side = -1; side <= 1; side += 2) { /* open in the middle, where the crosshair may be */
        const float a = (float)side * 90, b = (float)side * w * .45f;
        draw_line(s, x + a * cosine, y - a * sinus, x + b * cosine, y - b * sinus, 2,
                  g->tilted ? COL_CYAN : COL_AMBER);
    }
}

void draw_things(surface s, const game *g, uint64_t now) {
    for (int i = 0; i < G_DROPS; i++) {
        const g_drop *d = &g->drop[i];
        if (!d->used) continue;
        const uint64_t blink = g->calm ? 400000u : 150000u; /* before it goes */
        if (now - d->born > G_DROP_US - 2000000u && (now / blink) & 1) continue;
        const int n = d->health ? PK_HEALTH : PK_AMMO_SHELL + d->pool;
        const surface p = art_picture(n, NULL, NULL);
        float x = d->x, y = d->y;
        game_ahead(g, s.w, s.h, &x, &y);
        y += sinf((float)(now % 6283185u) / 200000.0f) * d->size * .08f;
        gfx_glow(s, x, y, d->size * .8f, d->health ? 0x903DFFA2u : 0x90FFC043u);
        if (p.px) stamp(s, n, x, y, d->size / (float)p.w);
        if (d->aimed && now > d->aimed) {
            const float t = fminf((float)(now - d->aimed) / G_COLLECT_US, 1);
            gfx_arc(s, x, y, d->size * .75f, 5, 0, t > .01f ? t : .01f, COL_GREEN);
        }
    }
    for (int i = 0; i < G_BALLS; i++) {
        float x, y, size;
        if (!game_ball(g, &g->ball[i], now, s.w, s.h, &x, &y, &size)) continue;
        const int n =
            (g->ball[i].blue ? PK_PLASMABALL : PK_FIREBALL) + (g->calm ? 0 : (int)((now / 90000u) % 2));
        const surface p = art_picture(n, NULL, NULL);
        gfx_glow(s, x, y, size * .9f, g->ball[i].blue ? 0xB04DA3FFu : 0xB0FF7B1Au);
        if (p.px) stamp(s, n, x, y, size / (float)p.w);
    }
}

void draw_hurt(surface s, const game *g, uint64_t now) {
    if (!g->hurt_at || now - g->hurt_at >= 300000u) return;
    const uint32_t c = (uint32_t)(200 - 190 * (now - g->hurt_at) / 300000u) << 24 | 0x00E01020u;
    const float w = (float)s.w, h = (float)s.h, t = 26;
    rect(s, 0, 0, w, t, c);
    rect(s, 0, h - t, w, t, c);
    rect(s, 0, t, t, h - 2 * t, c);
    rect(s, w - t, t, t, h - 2 * t, c);
}

void draw_mark(surface s, const game *g, uint64_t now) {
    if (!g->marked_at || now - g->marked_at >= G_MARK_US) return;
    rect(s, (float)s.w - 176, 36, 140, 140, 0xFFFFFFFFu); /* top right, where no readout covers it */
}

void draw_lock(surface s, const g_monster *a, uint64_t since, uint64_t now) {
    float t = (float)(now - since) / G_AIM_US; /* 1: aimed long enough to shoot */
    if (t > 1) t = 1;
    const float r = a->size * (.95f - .3f * t), k = r * .35f;
    for (int i = 0; i < 4; i++) {
        const float dx = i & 1 ? 1 : -1, dy = i & 2 ? 1 : -1, x = a->x + dx * r, y = a->y + dy * r;
        draw_line(s, x, y, x - dx * k, y, 3, COL_RED);
        draw_line(s, x, y, x, y - dy * k, 3, COL_RED);
    }
}

void draw_threat(surface s, const g_monster *a, float threat) {
    const float r = a->size * (1.15f - .5f * threat);
    const uint32_t c = a->attack_at ? COL_RED : COL_AMBER; /* red: now is the time to get away */
    for (int i = 0; i < 4; i++) gfx_arc(s, a->x, a->y, r, 4, (float)i / 4 + .03f, (float)i / 4 + .22f, c);
}

void draw_arrow(surface s, const g_monster *a) {
    const float w = (float)s.w, h = (float)s.h;
    if (a->x >= 0 && a->x < w && a->y >= 0 && a->y < h) return;
    /* one edge only: left or right wins over top or bottom */
    const float ox = a->x < 0 ? -1 : a->x >= w ? 1 : 0, oy = ox != 0 ? 0 : a->y < 0 ? -1 : 1;
    const float x = ox < 0 ? 4 : ox > 0 ? w - 4 : a->x < 40 ? 40 : a->x > w - 40 ? w - 40 : a->x;
    const float y = oy < 0 ? 4 : oy > 0 ? h - 4 : a->y < 40 ? 40 : a->y > h - 40 ? h - 40 : a->y;
    const pt v[] = { { x, y },
                     { x - ox * 44 - oy * 30, y - oy * 44 - ox * 30 },
                     { x - ox * 26, y - oy * 26 },
                     { x - ox * 44 + oy * 30, y - oy * 44 + ox * 30 } };
    gfx_poly(s, v, 4, COL_RED, COL_RED);
}

/* "Fewer flashes": a gun that fires several times a second holds still in its firing pose, without
 * muzzle flash, glow or kick, from the first shot until after the last. */
static bool steady(const game *g, const g_weapon *arm) { return g->calm && arm->shot_us < 400000u; }
static uint64_t firing_time(const game *g, const g_weapon *arm) {
    return steady(g, arm) ? arm->shot_us + 60000u : FIRING_US;
}

static bool raising(const game *g, uint64_t now) {
    return g->unlocked_at && now - g->unlocked_at < RAISE_US + RISE_US;
}

/* With the sight below the middle the gun goes down too, or it would hide what it is aimed at. */
static float lowered(const game *g) { return fminf(fmaxf(.5f * g->slid * g->sight, 0), 120); }

bool draw_gun_moves(const game *g, uint64_t now) {
    const g_weapon *arm = &G_ARMS[g->weapon];
    if (g->reload_at || arm->melee || raising(g, now) || lowered(g) >= 1) return true;
    if (!g->shots) return false;
    const uint64_t t = now - g->shot_at;
    return t < firing_time(g, arm) || (PK_GUN[g->weapon].n[ART_PUMP] && t < arm->shot_us);
}

/* the muzzle: the top of the flash, or of the gun when it has none */
static pt muzzle_of(surface s, int which, float k) {
    int x = 0, y = 0;
    surface p = art_gun(which, ART_FLASH, 0, &x, &y);
    if (!p.px) p = art_gun(which, ART_IDLE, 0, &x, &y);
    return (pt){ (float)s.w / 2 + ((float)x + (float)p.w / 2) * k,
                 (float)s.h + ((float)y + (float)p.h * .4f) * k };
}

/* what flies from the gun to where it is aimed at */
static void shot_effect(surface s, int which, uint64_t t, float k, pt aim, float low) {
    const uint32_t tint = G_ARMS[which].colour & 0xFFFFFFu;
    const pt at = muzzle_of(s, which, k), m = { at.x, at.y + low };
    const float done = (float)t / FIRING_US;
    if (which == 5) { /* lightning: a jagged bolt */
        pt last = m;
        for (int i = 1; i <= 8; i++) {
            const float f = (float)i / 8,
                        jitter = i < 8 ? (noise((unsigned)(t / 20000u) * 9u + (unsigned)i) - .5f) * 90 : 0;
            const pt next = { m.x + (aim.x - m.x) * f + jitter, m.y + (aim.y - m.y) * f };
            gfx_line(s, last, next, 9, 9, 0x60000000u | tint);
            gfx_line(s, last, next, 2.5f, 2.5f, 0xFFF0FCFFu);
            last = next;
        }
    } else if (which == 6) { /* railgun: a beam with rings */
        gfx_line(s, m, aim, 16, 5, 0x60000000u | tint);
        gfx_line(s, m, aim, 5, 2, 0xFFF0FCFFu);
        for (int i = 1; i < 6; i++) {
            const float f = (float)i / 6;
            gfx_arc(s, m.x + (aim.x - m.x) * f, m.y + (aim.y - m.y) * f, (26 - 18 * f) * (1 + done), 3, 0, 1,
                    0xC0000000u | tint);
        }
    } else if (which == 4 || which == 7) { /* polaric weapon and SKAG: a ball on its way */
        const float x = m.x + (aim.x - m.x) * done, y = m.y + (aim.y - m.y) * done;
        gfx_glow(s, x, y, which == 7 ? 130 : 50, 0xC0000000u | tint);
        if (which == 7)
            stamp(s, PK_SKAGBURST + (int)(done * PK_SKAGBURST_N), aim.x, aim.y, 3);
        else
            stamp(s, PK_PLASMABALL, x, y, 4);
    } else if (which == 3 || which == 11) { /* rockets: burst at the far end */
        stamp(s, PK_BOOM, aim.x, aim.y, 2 + done);
    } else if (!G_ARMS[which].melee) {
        stamp(s, PK_PUFF + (int)(done * PK_PUFF_N), aim.x, aim.y, 3);
    }
}

void draw_gun(surface s, const game *g, uint64_t now) {
    int which = g->weapon;
    uint64_t t = g->shots ? now - g->shot_at : (uint64_t)-1;
    float down = 0; /* card px below the edge */
    bool firing = g->shots && t < firing_time(g, &G_ARMS[which]);
    if (raising(g, now)) {
        const uint64_t r = now - g->unlocked_at;
        if (r < RAISE_US) {
            which = (g->weapon + G_WEAPONS - 1) % G_WEAPONS;
            firing = t < firing_time(g, &G_ARMS[which]);
        } /* the kill */
        else {
            firing = false;
            t = (uint64_t)-1;
            down = 260 * (1 - (float)(r - RAISE_US) / (float)RISE_US);
        }
    }
    const g_weapon *arm = &G_ARMS[which];
    const bool still = steady(g, arm);
    float k = ART_GUN_SCALE * (float)s.h / 1080.0f * (g->small_gun ? 2.0f / 3 : 1);
    if (which == 12) k *= .55f; /* the big saw of Freedoom: smaller, so it hides no readout */
    const int pumps = PK_GUN[which].n[ART_PUMP];
    int group = ART_IDLE, frame = arm->melee && !still ? (int)((now / 80000u) % 2) : 0;
    if (g->reload_at && which == g->weapon) {
        const float f = fminf((float)(now - g->reload_at) / (float)arm->reload_us, .999f);
        if (pumps) {
            group = ART_PUMP;
            frame = (int)(f * (float)pumps);
        } else
            down = 200 * sinf(f * 3.14159f); /* lowered and up again */
    } else if (arm->melee) {
        if (g->shots && t < 250000u) {
            group = ART_FIRE;
            down = !still && (now / 40000u) & 1 ? 10 : 0;
        }
    } else if (firing) {
        group = ART_FIRE;
        if (!still) {
            frame = (int)(g->shots % 2);
            down = 30 * (1 - (float)t / FIRING_US); /* kick back */
        }
    } else if (pumps && g->shots && t < arm->shot_us) {
        group = ART_PUMP;
        frame = (int)((t - FIRING_US) * (uint64_t)pumps / (arm->shot_us - FIRING_US));
    }
    const float low = lowered(g);
    down += low;
    const float cx = (float)s.w / 2, h = (float)s.h + down;
    int x = 0, y = 0;
    if (firing && !arm->melee && (!still || which == 5)) {
        pt aim;
        game_sight(g, s.w, s.h, &aim.x, &aim.y);
        shot_effect(s, which, still ? 0 : t, k, aim, low);
    }
    surface p = art_gun(which, group, frame, &x, &y);
    if (!p.px) p = art_gun(which, ART_IDLE, 0, &x, &y);
    if (p.px) gfx_sprite_coarse(s, p, cx + (float)x * k, h + (float)y * k, (float)p.w * k, (float)p.h * k, 0);
    if (firing && !arm->melee && !still) {
        const surface f =
            art_gun(which, ART_FLASH, (int)(t * PK_GUN[which].n[ART_FLASH] / FIRING_US), &x, &y);
        if (f.px) {
            const pt m = muzzle_of(s, which, k);
            gfx_glow(s, m.x, m.y + down, 90, 0xA0000000u | (arm->colour & 0xFFFFFFu));
            gfx_sprite_coarse(s, f, cx + (float)x * k, h + (float)y * k, (float)f.w * k, (float)f.h * k, 0);
        }
    }
}

void draw_crosshair(surface s, const game *g, float cx, float cy) {
    const uint32_t c = g->target >= 0 ? COL_RED : 0xE0E6FBFFu;
    for (int i = 0; i < 4; i++) {
        const float dx = i == 0 ? -1 : i == 1 ? 1 : 0, dy = i == 2 ? -1 : i == 3 ? 1 : 0;
        draw_line(s, cx + dx * 16, cy + dy * 16, cx + dx * 34, cy + dy * 34, 2.5f, c);
        gfx_arc(s, cx, cy, 52, 3, (float)i / 4 + .06f, (float)i / 4 + .19f,
                g->target >= 0 ? COL_RED : COL_DIM);
    }
    gfx_ellipse(s, cx, cy, 3.5f, 3.5f, c, c);
}
