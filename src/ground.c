// SPDX-License-Identifier: AGPL-3.0-or-later
/* See ground.h. */
#include "ground.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "kern.h"

#define PIXELS  (GROUND_W * GROUND_H)
#define NEAR    6    /* searched each way while all is well, px */
#define FAR     14   /* ... after it was lost */
#define PLAIN   4.f  /* a patch with less contrast (standard deviation of its greys) says nothing */
#define ALIKE   .78f /* correlation from which on it is the same patch, 1: exactly */
#define SURER   .85f /* the same for the wide search, where more places look alike by chance */
#define APART   .55f /* the outer patches are so far from the middle one, in sizes */
#define AGREE   1.6f /* two patches say the same when they differ by no more, px */
#define SCALE   .2f  /* the size follows the measured one by this share a picture */
#define GIVE_UP 45   /* so many pictures without finding any: they are taken anew */
#define SHIFT   .4f  /* a patch may be taken so far beside its place to be inside the picture, in sizes */
#define WORN    .86f /* found, but so changed that it is taken anew */

void ground_forget(ground *g) {
    for (int i = 0; i < GROUND_SPOTS; i++) g->spot[i].have = false;
    g->held = false;
    g->dx = g->dy = 0;
    g->guessed = false;
}

void ground_walk(ground *g, float along, float down) {
    for (int i = 0; i < GROUND_SPOTS; i++) {
        g->spot[i].along -= along;
        g->spot[i].down -= down;
    }
}

static bool inside(ground_view v, int x, int y) {
    return x >= 0 && y >= 0 && x + GROUND_W <= v.w && y + GROUND_H <= v.h;
}

/* the middle of spot s when the ground point is `at` */
static void middle(const ground_spot *s, const ground_point *at, float *x, float *y) {
    const float a = s->along * at->size, d = s->down * at->size;
    *x = at->x + a * cosf(at->lean) + d * sinf(at->lean);
    *y = at->y + d * cosf(at->lean) - a * sinf(at->lean);
}

/* a patch as it should look now */
typedef struct {
    uint8_t px[GROUND_H][GROUND_W];
    float mean, spread;
} pattern;

/* Spot s as it looks when the monster has the size and lean of `at`: turned and scaled. */
static void expect(const ground_spot *s, const ground_point *at, pattern *p) {
    const float scale = s->size / at->size, d = at->lean - s->lean;
    const float c = cosf(d) * scale, n = sinf(d) * scale;
    uint32_t sum[3] = { 0 };
    for (int j = 0; j < GROUND_H; j++) {
        const float v = (float)j + .5f - GROUND_H / 2.0f;
        for (int i = 0; i < GROUND_W; i++) {
            const float u = (float)i + .5f - GROUND_W / 2.0f;
            const float x = fmaxf(0, fminf(GROUND_ROOM - 1.01f, c * u - n * v + GROUND_ROOM / 2.0f - .5f));
            const float y = fmaxf(0, fminf(GROUND_ROOM - 1.01f, n * u + c * v + GROUND_ROOM / 2.0f - .5f));
            const int ix = (int)x, iy = (int)y;
            const float fx = x - (float)ix, fy = y - (float)iy;
            const uint8_t *q = &s->px[iy][ix];
            p->px[j][i] =
                (uint8_t)(((float)q[0] * (1 - fx) + (float)q[1] * fx) * (1 - fy) +
                          ((float)q[GROUND_ROOM] * (1 - fx) + (float)q[GROUND_ROOM + 1] * fx) * fy + .5f);
        }
        kern_alike(p->px[j], p->px[j], GROUND_W, sum);
    }
    p->mean = (float)sum[0] / PIXELS;
    p->spread = sqrtf(fmaxf(0, (float)sum[1] / PIXELS - p->mean * p->mean));
}

/* Has the patch structure in both directions? A straight edge alone slides along itself. */
static bool distinct(const pattern *p) {
    float xx = 0, yy = 0, xy = 0;
    for (int y = 1; y < GROUND_H - 1; y++)
        for (int x = 1; x < GROUND_W - 1; x++) {
            const float gx = (float)(p->px[y][x + 1] - p->px[y][x - 1]),
                        gy = (float)(p->px[y + 1][x] - p->px[y - 1][x]);
            xx += gx * gx;
            yy += gy * gy;
            xy += gx * gy;
        }
    const float half = (xx + yy) / 2, weaker = half - sqrtf(fmaxf(0, half * half - xx * yy + xy * xy));
    return p->spread >= PLAIN && weaker > 12.f * PIXELS && weaker > .08f * half;
}

/* takes spot i as it looks now */
static void take(ground *g, int i, ground_view v, const ground_point *at) {
    ground_spot *s = &g->spot[i];
    s->have = false;
    s->missing = 0;
    s->along = (float)(i - 1) * APART;
    s->down = 0;
    float x, y;
    middle(s, at, &x, &y);
    int left = (int)lroundf(x - GROUND_W / 2.0f), top = (int)lroundf(y - GROUND_H / 2.0f);
    const int in_x = left < 0                ? 0
                     : left > v.w - GROUND_W ? v.w - GROUND_W
                                             : left,
              in_y = top < 0                ? 0
                     : top > v.h - GROUND_H ? v.h - GROUND_H
                                            : top;
    if (abs(in_x - left) + abs(in_y - top) > (int)(SHIFT * at->size) || !inside(v, in_x, in_y)) return;
    left = in_x, top = in_y;
    /* with what is around it; beyond the edge of the picture the edge goes on */
    for (int r = 0; r < GROUND_ROOM; r++) {
        const int from = top + GROUND_H / 2 - GROUND_ROOM / 2 + r, row = from < 0      ? 0
                                                                         : from >= v.h ? v.h - 1
                                                                                       : from;
        for (int c = 0; c < GROUND_ROOM; c++) {
            const int at_x = left + GROUND_W / 2 - GROUND_ROOM / 2 + c;
            s->px[r][c] = v.px[row * v.w + (at_x < 0 ? 0 : at_x >= v.w ? v.w - 1 : at_x)];
        }
    }
    s->size = at->size;
    s->lean = at->lean;
    /* its place by whole pixels, exactly */
    const float dx = (float)left + GROUND_W / 2.0f - at->x, dy = (float)top + GROUND_H / 2.0f - at->y;
    s->along = (dx * cosf(at->lean) - dy * sinf(at->lean)) / at->size;
    s->down = (dx * sinf(at->lean) + dy * cosf(at->lean)) / at->size;
    pattern p;
    expect(s, at, &p);
    s->have = distinct(&p);
    g->taken += s->have;
}

/* the correlation of p with the picture at left, top; -1 beyond its edges */
static float alike(const pattern *p, ground_view v, int left, int top) {
    if (!inside(v, left, top)) return -1;
    uint32_t sum[3] = { 0 };
    for (int r = 0; r < GROUND_H; r++) kern_alike(p->px[r], v.px + (top + r) * v.w + left, GROUND_W, sum);
    const float mean = (float)sum[0] / PIXELS, spread = sqrtf(fmaxf(0, (float)sum[1] / PIXELS - mean * mean));
    if (spread < PLAIN / 2 || p->spread < PLAIN / 2) return -1;
    return ((float)sum[2] / PIXELS - mean * p->mean) / (spread * p->spread);
}

/* where the top of a parabola through three values is, from the middle one; 0 beside the edge of the picture */
static float top_of(float before, float it, float after) {
    if (before <= -1 || after <= -1) return 0;
    const float bend = before - 2 * it + after;
    return bend < -1e-6f ? fmaxf(-.5f, fminf(.5f, (before - after) / (2 * bend))) : 0;
}

/* Looks for p within `reach` px of x, y (its middle) and puts them right. Returns the correlation, 0: not
 * found. A match at the edge of the search does not count: the true one may be beyond it. */
static float look(const pattern *p, ground_view v, float *x, float *y, int reach) {
    static float score[2 * FAR + 1][2 * FAR + 1];
    const int by_two = reach > NEAR ? 2 : 1; /* a wide search looks at every other place first */
    const int left = (int)lroundf(*x - GROUND_W / 2.0f), top = (int)lroundf(*y - GROUND_H / 2.0f);
    float best = -1;
    int bx = 0, by = 0;
    for (int j = -reach; j <= reach; j += by_two)
        for (int i = -reach; i <= reach; i += by_two) {
            const float c = alike(p, v, left + i, top + j);
            score[j + reach][i + reach] = c;
            if (c > best) best = c, bx = i, by = j;
        }
    if (by_two == 2 && best > ALIKE / 2) {
        for (int round = 0; round < 2; round++) { /* uphill from there */
            const int from_x = bx, from_y = by;
            for (int j = from_y - 1; j <= from_y + 1; j++)
                for (int i = from_x - 1; i <= from_x + 1; i++) {
                    if (abs(i) > reach || abs(j) > reach) continue;
                    const float c = alike(p, v, left + i, top + j);
                    score[j + reach][i + reach] = c;
                    if (c > best) best = c, bx = i, by = j;
                }
        }
    }
    if (best < (by_two == 2 ? SURER : ALIKE) || abs(bx) == reach || abs(by) == reach) return 0;
    const float *row = score[by + reach] + bx + reach;
    *x = (float)(left + bx) + GROUND_W / 2.0f + top_of(row[-1], row[0], row[1]);
    *y = (float)(top + by) + GROUND_H / 2.0f +
         top_of(score[by + reach - 1][bx + reach], row[0], score[by + reach + 1][bx + reach]);
    return best;
}

static bool together(const float a[2], const float b[2]) { return hypotf(a[0] - b[0], a[1] - b[1]) <= AGREE; }

/* What the found patches say together: the mean of those that agree with one another. wide: found by a wide
 * search; one patch alone is not enough then. */
static bool agree(float off[GROUND_SPOTS][2], const float score[GROUND_SPOTS], bool wide, float out[2]) {
    int best = 0, most = 0;
    for (int i = 0; i < GROUND_SPOTS; i++) {
        int n = 0;
        for (int k = 0; k < GROUND_SPOTS; k++) n += score[i] > 0 && score[k] > 0 && together(off[i], off[k]);
        if (n > most || (n && n == most && score[i] > score[best])) most = n, best = i;
    }
    int found = 0;
    for (int i = 0; i < GROUND_SPOTS; i++) found += score[i] > 0;
    if (!most || (most == 1 && (wide || found > 1 || score[best] < .9f)))
        return false; /* one alone: a good one */
    float weight = 0, x = 0, y = 0;
    for (int i = 0; i < GROUND_SPOTS; i++) {
        if (!(score[i] > 0 && together(off[i], off[best]))) continue;
        x += off[i][0] * score[i];
        y += off[i][1] * score[i];
        weight += score[i];
    }
    out[0] = x / weight;
    out[1] = y / weight;
    return true;
}

/* How much larger the ground is seen than the size says: from the distance between the outer patches found. */
static float larger(const ground *g, const float at[GROUND_SPOTS][2], const float score[GROUND_SPOTS],
                    float size) {
    int a = -1, b = -1;
    for (int i = 0; i < GROUND_SPOTS; i++) {
        if (score[i] <= 0) continue;
        if (a < 0 || g->spot[i].along < g->spot[a].along) a = i;
        if (b < 0 || g->spot[i].along > g->spot[b].along) b = i;
    }
    if (a < 0 || a == b) return 1;
    const float apart = hypotf(g->spot[b].along - g->spot[a].along, g->spot[b].down - g->spot[a].down) * size;
    if (apart < GROUND_W) return 1; /* so near together an error of half a px counts too much */
    return hypotf(at[b][0] - at[a][0], at[b][1] - at[a][1]) / apart;
}

bool ground_follow(ground *g, ground_view v, ground_point *at, float step_x, float step_y, bool sure) {
    if (!v.px || at->size < 4) {
        g->held = false;
        return false;
    }
    /* flying on, the ground goes on moving away from the rest of the picture as in the last one */
    if (g->held && sure) {
        at->x += g->dx;
        at->y += g->dy;
    }
    const float from_x = at->x - (g->held && sure ? g->dx : 0),
                from_y = at->y - (g->held && sure ? g->dy : 0);
    float off[GROUND_SPOTS][2] = { { 0 } }, seen_at[GROUND_SPOTS][2] = { { 0 } }, score[GROUND_SPOTS] = { 0 };
    const bool wide = !sure || !g->held; /* where it is now is not known well */
    bool any = false;
    for (int i = 0; i < GROUND_SPOTS; i++) {
        const ground_spot *s = &g->spot[i];
        if (!s->have) continue;
        float x, y;
        middle(s, at, &x, &y);
        const float was_x = x, was_y = y;
        if (!inside(v, (int)lroundf(x - GROUND_W / 2.0f), (int)lroundf(y - GROUND_H / 2.0f))) continue;
        any = true;
        pattern p;
        expect(s, at, &p);
        score[i] = look(&p, v, &x, &y, wide ? FAR : NEAR);
        off[i][0] = x - was_x;
        off[i][1] = y - was_y;
        seen_at[i][0] = x;
        seen_at[i][1] = y;
        /* something on the drone itself, a propeller or its guard: it stays where it is in the picture */
        const float went = hypotf(step_x, step_y);
        if (score[i] > 0 && went > 1.5f &&
            hypotf(at->x - from_x + step_x + off[i][0], at->y - from_y + step_y + off[i][1]) < .2f * went)
            score[i] = 0;
    }
    float by[2];
    const bool ok = any && agree(off, score, wide, by);
    g->looked += any;
    if (ok) {
        at->x += by[0];
        at->y += by[1];
        const float more = larger(g, seen_at, score, at->size);
        if (fabsf(more - 1) < .2f) at->size *= 1 + SCALE * (more - 1);
        const float dx = at->x - from_x, dy = at->y - from_y;
        g->moved += hypotf(dx, dy);
        g->found++;
        if (g->held && sure) { /* not from one picture alone: its noise would be carried on */
            g->dx = (g->dx + dx) / 2;
            g->dy = (g->dy + dy) / 2;
        } else
            g->dx = g->dy = 0;
    } else {
        at->x = from_x;
        at->y = from_y;
        g->dx = g->dy = 0;
    }
    g->held = ok;
    for (int i = 0; i < GROUND_SPOTS; i++) {
        ground_spot *s = &g->spot[i];
        const bool good = score[i] > 0 && ok && together(off[i], by);
        if (s->have && any && !good) s->missing++;
        if (good) s->missing = 0;
        const bool old = s->have && (at->size > 1.35f * s->size || at->size < .75f * s->size ||
                                     fabsf(at->lean - s->lean) > .5f || fabsf(s->along) > 1.2f);
        if (ok && (!good || old || score[i] < WORN)) take(g, i, v, at);
    }
    /* while nothing is found the old patches are kept for a while: the picture may come back */
    int old = 0, there = 0;
    for (int i = 0; i < GROUND_SPOTS; i++) old += g->spot[i].missing > GIVE_UP, there += g->spot[i].have;
    if (!ok && (!there || old)) {
        g->held = false;
        for (int i = 0; i < GROUND_SPOTS; i++) {
            take(g, i, v, at);
            g->held =
                g->held || g->spot[i].have; /* it is where it is: that is known until the next picture */
        }
        g->guessed = g->guessed || old;
    }
    return ok;
}
