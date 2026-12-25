// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Patches of a reference picture are searched for in the current one and a shift+roll+zoom is
 * fitted through them. Keeping the reference over many pictures keeps still things from creeping.
 */
#include "track.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define GX 6
#define GY 5
#define HALF 5                           /* patch of 11x11 */
#define SIDE (2 * HALF + 1)
#define AREA (SIDE * SIDE)
#define REACH 4                          /* search around the expected place, px */
#define COARSE 12                        /* first guess, in half-size px */

static const motion STILL = { 1, 0, 0, 0 };

int track_shrink(const uint8_t *y, int w, int h, uint8_t *out, int *ow, int *oh) {
    int f = (w + T_MAX_W - 1) / T_MAX_W, fy = (h + T_MAX_H - 1) / T_MAX_H;
    if (fy > f) f = fy;
    if (f < 1) f = 1;
    *ow = w / f, *oh = h / f;
    for (int j = 0; j < *oh; j++)
        for (int i = 0; i < *ow; i++) {
            unsigned s = 0;
            for (int v = 0; v < f; v++)
                for (int u = 0; u < f; u++) s += y[(size_t)(j * f + v) * (size_t)w + (size_t)(i * f + u)];
            out[j * *ow + i] = (uint8_t)((s + (unsigned)(f * f) / 2) / (unsigned)(f * f));
        }
    return f;
}

void track_reset(tracker *t) { t->have = false; }

static float at(const uint8_t *img, int w, int h, float x, float y) {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x > (float)(w - 1)) x = (float)(w - 1);
    if (y > (float)(h - 1)) y = (float)(h - 1);
    const int ix = (int)x < w - 2 ? (int)x : w - 2, iy = (int)y < h - 2 ? (int)y : h - 2;
    const float fx = x - (float)ix, fy = y - (float)iy;
    const uint8_t *p = img + iy * w + ix;
    return (p[0] * (1 - fx) + p[1] * fx) * (1 - fy) + (p[w] * (1 - fx) + p[w + 1] * fx) * fy;
}

/* whole-picture shift from prev to cur, found on every second pixel; 0,0 when nothing stands out */
static void coarse_shift(const uint8_t *prev, const uint8_t *cur, int w, int h, float *dx, float *dy) {
    const int sw = w / 2, sh = h / 2, mx = sw / 5, my = sh / 5;
    long best = -1, still = 0;
    int bx = 0, by = 0;
    for (int y = -COARSE; y <= COARSE; y++)
        for (int x = -COARSE; x <= COARSE; x++) {
            long s = 0;
            int n = 0;
            for (int j = my; j < sh - my; j += 2)
                for (int i = mx; i < sw - mx; i += 2) {
                    const int u = i + x, v = j + y;
                    if (u < 0 || v < 0 || u >= sw || v >= sh) continue;
                    s += abs((int)cur[2 * v * w + 2 * u] - (int)prev[2 * j * w + 2 * i]);
                    n++;
                }
            if (!n) continue;
            s = s * 1000 / n;
            if (!x && !y) still = s;
            if (best < 0 || s < best) best = s, bx = x, by = y;
        }
    if (still - best < 1000) bx = by = 0;          /* less than one grey step better than standing still */
    *dx = (float)(2 * bx), *dy = (float)(2 * by);
}

typedef struct { float px, py, qx, qy; bool use; } pair;

static bool fit(const pair *p, int n, motion *m) {
    float cpx = 0, cpy = 0, cqx = 0, cqy = 0;
    int k = 0;
    for (int i = 0; i < n; i++)
        if (p[i].use) cpx += p[i].px, cpy += p[i].py, cqx += p[i].qx, cqy += p[i].qy, k++;
    if (k < 2) return false;
    cpx /= (float)k, cpy /= (float)k, cqx /= (float)k, cqy /= (float)k;
    float num_a = 0, num_b = 0, den = 0;
    for (int i = 0; i < n; i++) {
        if (!p[i].use) continue;
        const float x = p[i].px - cpx, y = p[i].py - cpy, u = p[i].qx - cqx, v = p[i].qy - cqy;
        num_a += x * u + y * v, num_b += x * v - y * u, den += x * x + y * y;
    }
    if (den < 1) return false;
    m->a = num_a / den, m->b = num_b / den;
    m->tx = cqx - (m->a * cpx - m->b * cpy), m->ty = cqy - (m->b * cpx + m->a * cpy);
    return true;
}

/* key -> cur, starting from the guess. false: too few patches agree. */
static bool match(const uint8_t *key, const uint8_t *cur, int w, int h, motion guess, motion *out, float *share) {
    pair p[GX * GY];
    int n = 0, textured = 0;
    const float cx = (float)w / 2, cy = (float)h / 2;
    for (int gy = 0; gy < GY; gy++)
        for (int gx = 0; gx < GX; gx++) {
            const int x = w * (2 * gx + 1) / (2 * GX), y = h * (2 * gy + 1) / (2 * GY);
            if (x < HALF || y < HALF || x >= w - HALF || y >= h - HALF) continue;
            float ref[AREA], sx[AREA], sy[AREA], mean = 0, dev = 0;
            int k = 0;
            for (int j = -HALF; j <= HALF; j++)
                for (int i = -HALF; i <= HALF; i++, k++) {
                    ref[k] = key[(y + j) * w + x + i];
                    mean += ref[k];
                    const float px = (float)(x + i) - cx, py = (float)(y + j) - cy;
                    sx[k] = guess.a * px - guess.b * py + guess.tx + cx;
                    sy[k] = guess.b * px + guess.a * py + guess.ty + cy;
                }
            mean /= AREA;
            for (k = 0; k < AREA; k++) ref[k] -= mean, dev += fabsf(ref[k]);
            if (dev / AREA < 4) continue;                  /* flat: matches anywhere */
            const float ex = sx[AREA / 2], ey = sy[AREA / 2];
            if (ex < 0 || ey < 0 || ex >= (float)w || ey >= (float)h) continue;   /* left the picture */
            textured++;
            float score[2 * REACH + 1][2 * REACH + 1], best = 1e30f;
            int bx = 0, by = 0;
            for (int v = -REACH; v <= REACH; v++)
                for (int u = -REACH; u <= REACH; u++) {
                    float got[AREA], m = 0, s = 0;
                    for (k = 0; k < AREA; k++) got[k] = at(cur, w, h, sx[k] + (float)u, sy[k] + (float)v), m += got[k];
                    m /= AREA;                              /* exposure changes must not matter */
                    for (k = 0; k < AREA; k++) s += fabsf(got[k] - m - ref[k]);
                    score[v + REACH][u + REACH] = s;
                    if (s < best) best = s, bx = u, by = v;
                }
            if (abs(bx) == REACH || abs(by) == REACH || best / AREA > 20) continue;
            float fx = (float)bx, fy = (float)by;
            const float *row = score[by + REACH];
            float l = row[bx + REACH - 1], r = row[bx + REACH + 1], d = l - 2 * best + r;
            if (d > 0) fx += 0.5f * (l - r) / d;
            l = score[by + REACH - 1][bx + REACH], r = score[by + REACH + 1][bx + REACH], d = l - 2 * best + r;
            if (d > 0) fy += 0.5f * (l - r) / d;
            p[n++] = (pair){ (float)x - cx, (float)y - cy, ex + fx - cx, ey + fy - cy, true };
        }
    motion m;
    int inliers = n;
    for (int round = 0; round < 4; round++) {
        if (inliers < 6 || !fit(p, n, &m)) return false;
        const float limit = round == 0 ? 3.0f : 1.5f;
        inliers = 0;
        for (int i = 0; i < n; i++) {
            const float u = m.a * p[i].px - m.b * p[i].py + m.tx, v = m.b * p[i].px + m.a * p[i].py + m.ty;
            p[i].use = hypotf(u - p[i].qx, v - p[i].qy) <= limit;
            inliers += p[i].use;
        }
    }
    if (inliers < 6 || inliers * 2 < n || !fit(p, n, &m)) return false;
    *out = m;
    *share = (float)inliers / (float)textured;
    return true;
}

bool track_step(tracker *t, const uint8_t *img, int w, int h, motion *step) {
    *step = STILL;
    const size_t len = (size_t)w * (size_t)h;
    if (w < 4 * SIDE || h < 4 * SIDE || w > T_MAX_W || h > T_MAX_H) return false;
    bool known = false, rekey = true;
    motion now = STILL;
    if (t->have && t->w == w && t->h == h) {
        float dx, dy, share = 0;
        coarse_shift(t->prev, img, w, h, &dx, &dy);
        const motion last = t->key_to_prev;
        const motion guess = { last.a, last.b, last.tx + dx, last.ty + dy };
        if (match(t->key, img, w, h, guess, &now, &share)) {
            /* step = now after the inverse of last */
            const float n = last.a * last.a + last.b * last.b;
            step->a = (now.a * last.a + now.b * last.b) / n;
            step->b = (now.b * last.a - now.a * last.b) / n;
            step->tx = now.tx - (step->a * last.tx - step->b * last.ty);
            step->ty = now.ty - (step->b * last.tx + step->a * last.ty);
            known = true;
            /* take a new reference before the old one gets too different to find */
            rekey = share < 0.6f || hypotf(now.tx, now.ty) > (float)w / 8 || fabsf(atan2f(now.b, now.a)) > 0.12f ||
                    fabsf(hypotf(now.a, now.b) - 1) > 0.1f;
        }
    }
    if (rekey) memcpy(t->key, img, len), now = STILL;
    memcpy(t->prev, img, len);
    t->key_to_prev = now;
    t->w = w, t->h = h, t->have = true;
    return known;
}
