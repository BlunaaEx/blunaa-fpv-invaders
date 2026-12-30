// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Distinctive corners (Shi-Tomasi) of a reference view are followed into the current picture with
 * a pyramidal Lucas-Kanade search, and a shift+roll+zoom is fitted through them. Keeping the
 * reference over many pictures keeps still things from creeping. Earlier references are kept as
 * "places": coming back to one sets the estimate right again.
 */
#include "track.h"
#include "kern.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define WIN          12 /* patch of WIN x WIN */
#define AREA         (WIN * WIN)
#define OFF          ((WIN - 1) / 2.0f) /* patch centre from its first pixel */
#define COARSE       10                 /* first guess: +- quarter-size px */
#define ITERATIONS   10
#define UNSURE_LIMIT 12 /* pictures to look for a known view after a rough step */

int track_shrink(const uint8_t *y, int w, int h, uint8_t *out, int *ow, int *oh) {
    int f = (w + T_MAX_W - 1) / T_MAX_W, fy = (h + T_MAX_H - 1) / T_MAX_H;
    if (fy > f) f = fy;
    if (f < 1) f = 1;
    *ow = w / f;
    *oh = h / f;
    for (int j = 0; j < *oh; j++) {
        const uint8_t *row = y + (size_t)(j * f) * (size_t)w;
        if (f == 3) {
            kern_shrink3(row, row + w, row + 2 * w, out + j * *ow, *ow);
            continue;
        }
        for (int i = 0; i < *ow; i++) {
            unsigned s = 0;
            for (int v = 0; v < f; v++)
                for (int u = 0; u < f; u++) s += row[(size_t)v * (size_t)w + (size_t)(i * f + u)];
            out[j * *ow + i] = (uint8_t)((s + (unsigned)(f * f) / 2) / (unsigned)(f * f));
        }
    }
    return f;
}

/* ---- pyramid --------------------------------------------------------------------------------- */

/* offset of pyramid level l in the one buffer that holds them all */
static size_t level_at(int w, int h, int l) {
    size_t o = 0;
    for (int i = 0; i < l; i++) o += (size_t)(w >> i) * (size_t)(h >> i);
    return o;
}

/* the picture and its half and quarter size, each pixel the mean of 2x2 */
static void pyramid(uint8_t *p, const uint8_t *img, int w, int h) {
    memcpy(p, img, (size_t)w * (size_t)h);
    for (int l = 1; l < T_LEVELS; l++) {
        const uint8_t *in = p + level_at(w, h, l - 1);
        uint8_t *out = p + level_at(w, h, l);
        const int iw = w >> (l - 1), ow = w >> l, oh = h >> l;
        for (int y = 0; y < oh; y++)
            for (int x = 0; x < ow; x++) {
                const uint8_t *q = in + 2 * y * iw + 2 * x;
                out[y * ow + x] = (uint8_t)((q[0] + q[1] + q[iw] + q[iw + 1] + 2) / 4);
            }
    }
}

/* whole-picture shift from prev to cur on the quarter pictures; 0,0 when nothing stands out */
static void coarse_shift(const uint8_t *prev, const uint8_t *cur, int w, int h, float *dx, float *dy) {
    const int l = T_LEVELS - 1, sw = w >> l, sh = h >> l;
    const uint8_t *a = prev + level_at(w, h, l), *b = cur + level_at(w, h, l);
    const int mx = sw / 5 > COARSE ? sw / 5 : COARSE, my = sh / 5 > COARSE ? sh / 5 : COARSE;
    *dx = *dy = 0;
    if (sw - 2 * mx < 8 || sh - 2 * my < 6) return;
    uint32_t best = UINT32_MAX, still = 0;
    int bx = 0, by = 0;
    for (int y = -COARSE; y <= COARSE; y++)
        for (int x = -COARSE; x <= COARSE; x++) {
            uint32_t s = 0;
            for (int j = my; j < sh - my; j++)
                s += kern_sad(a + j * sw + mx, b + (j + y) * sw + mx + x, sw - 2 * mx);
            if (!x && !y) still = s;
            if (s < best) {
                best = s;
                bx = x;
                by = y;
            }
        }
    if (still - best < (uint32_t)((sw - 2 * mx) * (sh - 2 * my)))
        bx = by = 0; /* less than one grey step better */
    *dx = (float)(bx * (1 << l));
    *dy = (float)(by * (1 << l));
}

/*
 * The shift of the whole picture, for when no corners can be followed: a fast movement blurs them
 * away or carries them too far. Compares the two pictures where they overlap, at a quarter of the
 * size and over a wide range, then finer around the best shift. false: no shift stands out, as with
 * flat or repeating surfaces or an unseen jump.
 */
#define WIDE_X 26 /* +- quarter-size px, under half a picture */
#define WIDE_Y 18
#define NEAR   3 /* shifts this close to the best one belong to it */

/* mean difference per pixel, in 1/16 grey, of a and b shifted by x, y, where they overlap */
static uint32_t difference(const uint8_t *a, const uint8_t *b, int w, int h, int x, int y) {
    const int x0 = x < 0 ? -x : 0, x1 = x > 0 ? w - x : w, y0 = y < 0 ? -y : 0, y1 = y > 0 ? h - y : h;
    uint32_t sum = 0;
    for (int j = y0; j < y1; j++) sum += kern_sad(a + j * w + x0, b + (j + y) * w + x0 + x, x1 - x0);
    return sum * 16 / (uint32_t)((x1 - x0) * (y1 - y0));
}

/* the lowest point of a parabola through three values, from the middle one: -.5 .. .5 */
static float lowest(uint32_t before, uint32_t at, uint32_t after) {
    const float curve = (float)before + (float)after - 2 * (float)at;
    if (curve <= 0) return 0;
    const float x = ((float)before - (float)after) / (2 * curve);
    return x < -.5f ? -.5f : x > .5f ? .5f : x;
}

static bool whole_shift(const uint8_t *prev, const uint8_t *cur, int w, int h, float *dx, float *dy) {
    static uint32_t score[2 * WIDE_Y + 1][2 * WIDE_X + 1];
    int l = T_LEVELS - 1;
    int sw = w >> l, sh = h >> l;
    const uint8_t *a = prev + level_at(w, h, l), *b = cur + level_at(w, h, l);
    const int rx = WIDE_X < sw * 9 / 20 ? WIDE_X : sw * 9 / 20,
              ry = WIDE_Y < sh * 2 / 5 ? WIDE_Y : sh * 2 / 5;
    uint32_t best = UINT32_MAX;
    uint64_t sum = 0;
    int bx = 0, by = 0;
    for (int y = -ry; y <= ry; y++)
        for (int x = -rx; x <= rx; x++) {
            const uint32_t s = score[y + ry][x + rx] = difference(a, b, sw, sh, x, y);
            sum += s;
            if (s < best) {
                best = s;
                bx = x;
                by = y;
            }
        }
    /* it has to stand out: well below the average, and no second place far away that fits as well */
    const uint32_t mean = (uint32_t)(sum / (uint64_t)((2 * rx + 1) * (2 * ry + 1)));
    if (best + 16 > mean || best * 10 > mean * 7) return false;
    for (int y = -ry; y <= ry; y++)
        for (int x = -rx; x <= rx; x++)
            if ((abs(x - bx) > NEAR || abs(y - by) > NEAR) &&
                score[y + ry][x + rx] < best + (mean - best) / 5)
                return false;
    uint32_t around[5][5];
    while (l > 0) { /* twice the size: look again two px around */
        l--;
        sw = w >> l;
        sh = h >> l;
        a = prev + level_at(w, h, l);
        b = cur + level_at(w, h, l);
        const int cx = 2 * bx, cy = 2 * by;
        best = UINT32_MAX;
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 5; x++) {
                around[y][x] = difference(a, b, sw, sh, cx + x - 2, cy + y - 2);
                if (around[y][x] >= best) continue;
                best = around[y][x];
                bx = cx + x - 2;
                by = cy + y - 2;
            }
        if (l) continue;
        const int ix = bx - cx + 2, iy = by - cy + 2;
        *dx = (float)bx + (ix > 0 && ix < 4 ? lowest(around[iy][ix - 1], best, around[iy][ix + 1]) : 0);
        *dy = (float)by + (iy > 0 && iy < 4 ? lowest(around[iy - 1][ix], best, around[iy + 1][ix]) : 0);
    }
    return true;
}

/* ---- corners --------------------------------------------------------------------------------- */

#define CELLS_X 8
#define CELLS_Y 6

/* the most distinctive point of each cell, where there is one (Shi-Tomasi: smaller eigenvalue) */
static int find_corners(const uint8_t *img, int w, int h, t_corner *out) {
    const int edge = WIN / 2 + 1;
    int n = 0;
    for (int cy = 0; cy < CELLS_Y; cy++)
        for (int cx = 0; cx < CELLS_X; cx++) {
            float best = 12; /* grey^2 per px: less is flat or noise */
            int bx = -1, by = -1;
            for (int y = h * cy / CELLS_Y; y < h * (cy + 1) / CELLS_Y; y += 2)
                for (int x = w * cx / CELLS_X; x < w * (cx + 1) / CELLS_X; x += 2) {
                    if (x < edge || y < edge || x >= w - edge || y >= h - edge) continue;
                    int a = 0, b = 0, c = 0;
                    for (int j = -2; j <= 2; j++)
                        for (int i = -2; i <= 2; i++) {
                            const uint8_t *p = img + (y + j) * w + x + i;
                            const int gx = p[1] - p[-1], gy = p[w] - p[-w];
                            a += gx * gx;
                            b += gx * gy;
                            c += gy * gy;
                        }
                    const float fa = (float)a / 100, fb = (float)b / 100,
                                fc = (float)c / 100; /* 25 px, gradient x2 */
                    const float eig = (fa + fc) / 2 - sqrtf((fa - fc) * (fa - fc) / 4 + fb * fb);
                    if (eig > best) {
                        best = eig;
                        bx = x;
                        by = y;
                    }
                }
            if (bx >= 0 && n < T_CORNERS) out[n++] = (t_corner){ (float)bx, (float)by };
        }
    return n;
}

/* ---- Lucas-Kanade ---------------------------------------------------------------------------- */

/* grey value between pixels (bilinear), clamped to the picture */
static float grey_at(const uint8_t *img, int w, int h, float x, float y) {
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x > (float)(w - 1)) x = (float)(w - 1);
    if (y > (float)(h - 1)) y = (float)(h - 1);
    const int ix = (int)x < w - 2 ? (int)x : w - 2, iy = (int)y < h - 2 ? (int)y : h - 2;
    const float fx = x - (float)ix, fy = y - (float)iy;
    const uint8_t *p = img + iy * w + ix;
    return (p[0] * (1 - fx) + p[1] * fx) * (1 - fy) + (p[w] * (1 - fx) + p[w + 1] * fx) * fy;
}

/* WIN x WIN samples with their top left at x, y */
static void window(const uint8_t *img, int w, int h, float x, float y, int16_t *out) {
    if (x >= 0 && y >= 0 && x < (float)(w - WIN - 1) && y < (float)(h - WIN - 1)) {
        int ix = (int)x, iy = (int)y;
        int fx = (int)((x - (float)ix) * 128 + .5f), fy = (int)((y - (float)iy) * 128 + .5f);
        for (int j = 0; j < WIN; j++) kern_sample(img + (iy + j) * w + ix, w, fx, fy, out + j * WIN, WIN);
        return;
    }
    for (int j = 0; j < WIN; j++)
        for (int i = 0; i < WIN; i++)
            out[j * WIN + i] = (int16_t)(grey_at(img, w, h, x + (float)i, y + (float)j) * 16 + .5f);
}

/* Follow one corner from the reference pyramid into the current one. `back` undoes the guessed
 * roll and zoom, so the patch is taken as it should look now. qx, qy: in the guess, out found. */
static bool follow(const uint8_t *key, const uint8_t *cur, int w, int h, t_corner c, motion back, float *qx,
                   float *qy) {
    float dx = 0, dy = 0; /* found minus guess, in level px */
    for (int l = T_LEVELS - 1; l >= 0; l--) {
        const int lw = w >> l, lh = h >> l;
        const uint8_t *k = key + level_at(w, h, l), *now = cur + level_at(w, h, l);
        const float scale = 1.0f / (float)(1 << l), kx = (c.x + .5f) * scale - .5f,
                    ky = (c.y + .5f) * scale - .5f;
        float patch[(WIN + 2) * (WIN + 2)];
        for (int j = 0; j < WIN + 2; j++)
            for (int i = 0; i < WIN + 2; i++) {
                const float u = (float)i - 1 - OFF, v = (float)j - 1 - OFF;
                patch[j * (WIN + 2) + i] =
                    grey_at(k, lw, lh, kx + back.a * u - back.b * v, ky + back.b * u + back.a * v) * 16;
            }
        int16_t want[AREA], gx[AREA], gy[AREA];
        int32_t sx = 0, sy = 0;
        for (int j = 0; j < WIN; j++)
            for (int i = 0; i < WIN; i++) {
                const float *p = patch + (j + 1) * (WIN + 2) + i + 1;
                want[j * WIN + i] = (int16_t)(p[0] + .5f);
                gx[j * WIN + i] = (int16_t)lrintf((p[1] - p[-1]) / 2);
                gy[j * WIN + i] = (int16_t)lrintf((p[WIN + 2] - p[-(WIN + 2)]) / 2);
                sx += gx[j * WIN + i];
                sy += gy[j * WIN + i];
            }
        /* centred gradients: a brightness change then drops out of the sums */
        const int mx = (sx + (sx >= 0 ? AREA / 2 : -AREA / 2)) / AREA,
                  my = (sy + (sy >= 0 ? AREA / 2 : -AREA / 2)) / AREA;
        float a = 0, b = 0, d = 0;
        for (int i = 0; i < AREA; i++) {
            gx[i] = (int16_t)(gx[i] - mx);
            gy[i] = (int16_t)(gy[i] - my);
            a += (float)gx[i] * gx[i];
            b += (float)gx[i] * gy[i];
            d += (float)gy[i] * gy[i];
        }
        const float det = a * d - b * b;
        const float eig = ((a + d) / 2 - sqrtf((a - d) * (a - d) / 4 + b * b)) / (AREA * 256.0f);
        if (eig < 0.5f || det <= 0) { /* nothing to hold on to at this size */
            if (!l) return false;
            dx *= 2;
            dy *= 2;
            continue;
        }
        const float gqx = (*qx + .5f) * scale - .5f - OFF, gqy = (*qy + .5f) * scale - .5f - OFF;
        int16_t got[AREA];
        for (int it = 0; it < ITERATIONS; it++) {
            window(now, lw, lh, gqx + dx, gqy + dy, got);
            int32_t bx, by;
            kern_mismatch(got, want, gx, gy, AREA, &bx, &by);
            const float ux = (d * (float)bx - b * (float)by) / det,
                        uy = (a * (float)by - b * (float)bx) / det;
            dx -= ux;
            dy -= uy;
            if (fabsf(dx) > (float)WIN || fabsf(dy) > (float)WIN) return false;
            if (ux * ux + uy * uy < 0.02f * 0.02f) break;
        }
        if (!l) { /* does it really look like the patch? */
            window(now, lw, lh, gqx + dx, gqy + dy, got);
            int32_t mean = 0, miss = 0;
            for (int i = 0; i < AREA; i++) mean += got[i] - want[i];
            mean /= AREA;
            for (int i = 0; i < AREA; i++)
                miss += got[i] - want[i] - mean < 0 ? mean - got[i] + want[i] : got[i] - want[i] - mean;
            if (miss > 20 * 16 * AREA) return false;
        } else {
            dx *= 2;
            dy *= 2;
        }
    }
    *qx += dx;
    *qy += dy;
    return true;
}

/* ---- fit ------------------------------------------------------------------------------------- */

/* one followed corner: from (px,py) to (qx,qy); use: agrees with the fit */
typedef struct {
    float px, py, qx, qy;
    bool use;
} pair;

/* least squares for shift, roll and zoom through the pairs in use; p: place in the reference view,
 * q: where it is now. false: fewer than two, or all in one spot. */
static bool fit(const pair *p, int n, motion *m) {
    float cpx = 0, cpy = 0, cqx = 0, cqy = 0;
    int k = 0;
    for (int i = 0; i < n; i++)
        if (p[i].use) {
            cpx += p[i].px;
            cpy += p[i].py;
            cqx += p[i].qx;
            cqy += p[i].qy;
            k++;
        }
    if (k < 2) return false;
    cpx /= (float)k;
    cpy /= (float)k;
    cqx /= (float)k;
    cqy /= (float)k;
    float num_a = 0, num_b = 0, den = 0;
    for (int i = 0; i < n; i++) {
        if (!p[i].use) continue;
        const float x = p[i].px - cpx, y = p[i].py - cpy, u = p[i].qx - cqx, v = p[i].qy - cqy;
        num_a += x * u + y * v;
        num_b += x * v - y * u;
        den += x * x + y * y;
    }
    if (den < 1) return false;
    m->a = num_a / den;
    m->b = num_b / den;
    m->tx = cqx - (m->a * cpx - m->b * cpy);
    m->ty = cqy - (m->b * cpx + m->a * cpy);
    return true;
}

/* place -> cur, starting from the guess. false: too few corners agree. */
static bool match(const tracker *t, const t_place *key, int w, int h, motion guess, motion *out, float *share,
                  int *agree) {
    pair p[T_CORNERS];
    int n = 0, visible = 0;
    const float cx = (float)(w - 1) / 2, cy = (float)(h - 1) / 2, radius = hypotf((float)w, (float)h) / 2;
    const float norm = guess.a * guess.a + guess.b * guess.b;
    const motion back = { guess.a / norm, -guess.b / norm, 0, 0 };
    for (int i = 0; i < key->corners; i++) {
        float x = key->c[i].x - cx, y = key->c[i].y - cy;
        float ex = x, ey = y;
        motion_point(guess, t->k1, radius, &ex, &ey);
        ex += cx;
        ey += cy;
        if (ex < 0 || ey < 0 || ex >= (float)w || ey >= (float)h) continue; /* left the picture */
        visible++;
        if (!follow(key->pix, t->cur, w, h, key->c[i], back, &ex, &ey)) continue;
        float qx = ex - cx, qy = ey - cy;
        if (t->k1 != 0) {
            lens_undo(t->k1, radius, &x, &y);
            lens_undo(t->k1, radius, &qx, &qy);
        }
        p[n++] = (pair){ x, y, qx, qy, true };
    }
    motion m = guess;
    int inliers = 0;
    /* outliers first judged against the guess too: a few wild ones must not steer the first fit */
    for (int i = 0; i < n; i++) {
        const float u = guess.a * p[i].px - guess.b * p[i].py + guess.tx,
                    v = guess.b * p[i].px + guess.a * p[i].py + guess.ty;
        p[i].use = hypotf(u - p[i].qx, v - p[i].qy) <= 8.0f;
        inliers += p[i].use;
    }
    if (inliers < 6)
        for (int i = 0; i < n; i++) p[i].use = true;
    inliers = n;
    for (int round = 0; round < 5; round++) {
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
    *share = (float)inliers / (float)visible;
    *agree = inliers;
    return true;
}

/* ---- places ---------------------------------------------------------------------------------- */

/* has the view moved so far from its reference that another one is due? */
static bool far_from(motion m, int w, float share) {
    return share < 0.5f || hypotf(m.tx, m.ty) > (float)w / 8 || fabsf(atan2f(m.b, m.a)) > 0.12f ||
           fabsf(hypotf(m.a, m.b) - 1) > 0.1f;
}

/* Is the current picture close to a remembered view? Tries at most `most` of them. */
static int recall(tracker *t, int w, int h, int skip, int most, motion *out) {
    int tried = 0;
    for (int k = 0; k < T_PLACES && tried < most; k++) {
        const int i = (int)((t->next_try + (unsigned)k) % T_PLACES);
        const t_place *p = &t->places[i];
        if (!p->serial || p->blurred || i == skip) continue;
        float dx, dy, share;
        int agree;
        coarse_shift(p->pix, t->cur, w, h, &dx, &dy);
        const motion guess = { 1, 0, dx, dy };
        tried++;
        if (!match(t, p, w, h, guess, out, &share, &agree)) continue;
        /* only a view that need not be left again at once */
        if (agree >= 10 && share >= 0.6f &&
            !far_from((motion){ out->a, out->b, out->tx * 1.25f, out->ty * 1.25f }, w, share)) {
            t->next_try = (unsigned)i;
            return i;
        }
    }
    t->next_try += (unsigned)most + 1;
    return -1;
}

/* where a new view is kept: in place of a blurred one, in a free place, or of the longest unused one */
static int spare_place(const tracker *t) {
    if (t->no_memory) return 0;
    int at = 0;
    for (int i = 0; i < T_PLACES; i++) {
        if (t->places[i].serial && t->places[i].blurred) return i;
        if (!t->places[at].serial) continue; /* free: only a blurred one is better */
        if (!t->places[i].serial || t->places[i].used_at < t->places[at].used_at) at = i;
    }
    return at;
}

/* the current picture becomes a new reference view */
static void remember(tracker *t, int w, int h) {
    t_corner c[T_CORNERS];
    const int n = find_corners(t->cur, w, h, c);
    const int at = spare_place(t);
    t_place *p = &t->places[at];
    p->serial = ++t->next_serial;
    p->blurred = t->rough;
    p->used_at = t->steps;
    p->corners = n;
    memcpy(p->c, c, sizeof c[0] * (size_t)n);
    memcpy(p->pix, t->cur, sizeof p->pix);
    t->place = at;
    t->serial = p->serial;
    t->key_to_prev = motion_still();
}

/* ---- public ---------------------------------------------------------------------------------- */

void track_reset(tracker *t) {
    t->have = false;
    t->returned = t->rough = false;
    t->lost = t->unsure = 0;
    t->place = 0;
    t->serial = 0;
    t->key_to_prev = motion_still();
    t->next_try = 0;
    t->steps = 0;
    for (int i = 0; i < T_PLACES; i++) t->places[i].serial = 0;
}

int track_places(const tracker *t) {
    int n = 0;
    for (int i = 0; i < T_PLACES; i++) n += t->places[i].serial != 0;
    return n;
}

/* One picture: follow the reference view into it; when the view has moved on far or is lost, go
 * back to a remembered one that fits, or make this picture the new reference. */
bool track_step(tracker *t, const uint8_t *img, int w, int h, motion *step) {
    *step = motion_still();
    t->returned = t->rough = false;
    if (w < 64 || h < 64 || w > T_MAX_W || h > T_MAX_H) return false;
    pyramid(t->cur, img, w, h);
    t->steps++;
    if (!t->have || t->w != w || t->h != h) {
        track_reset(t);
        t->w = w;
        t->h = h;
        t->steps = 1;
        remember(t, w, h);
        memcpy(t->prev, t->cur, sizeof t->prev);
        t->have = true;
        return false;
    }
    t_place *ref = &t->places[t->place];
    const motion last = t->key_to_prev;
    motion now = last;
    float dx, dy, share = 0;
    int agree;
    coarse_shift(t->prev, t->cur, w, h, &dx, &dy);
    bool known = match(t, ref, w, h, motion_then(last, (motion){ 1, 0, dx, dy }), &now, &share, &agree);
    if (!known && whole_shift(t->prev, t->cur, w, h, &dx, &dy)) {
        const motion far = motion_then(last, (motion){ 1, 0, dx, dy });
        known = match(t, ref, w, h, far, &now, &share, &agree);
        if (!known) {
            now = far;
            known = t->rough = true;
        }
    }
    bool leave = false;
    if (known) {
        *step = motion_then(motion_inverse(last), now);
        t->key_to_prev = now;
        t->lost = 0;
        ref->used_at = t->steps;
        leave = t->rough || far_from(now, w, share);
        if (t->rough)
            t->unsure = UNSURE_LIMIT;
        else
            ref->blurred = false; /* it can be followed, so it can be recognised */
    } else
        t->lost++;
    memcpy(t->prev, t->cur, sizeof t->prev);

    /* The rough steps add up to an error: once the picture is clear again, look for a known view. */
    const bool search = !t->rough && t->unsure > 0;
    if (search) t->unsure--;
    if (known && !leave && !search) return true;
    if (!t->no_memory && !t->rough) {
        motion m;
        const int i = recall(t, w, h, t->place, known ? 3 : 2, &m);
        if (i >= 0) {
            t->place = i;
            t->serial = t->places[i].serial;
            t->key_to_prev = m;
            t->places[i].used_at = t->steps;
            t->returned = true;
            t->lost = t->unsure = 0;
            return known;
        }
    }
    if (leave)
        remember(t, w, h);
    else if (!known && t->lost >= 3) { /* a new view, if it has enough to hold on to */
        t_corner c[T_CORNERS];
        if (find_corners(t->cur, w, h, c) >= 10) {
            remember(t, w, h);
            t->lost = 0;
        }
    }
    return known;
}
