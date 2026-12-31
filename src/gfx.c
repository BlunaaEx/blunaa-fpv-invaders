// SPDX-License-Identifier: AGPL-3.0-or-later
#include "gfx.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include "kern.h"

/* "over" for straight alpha */
void gfx_blend(uint32_t *dst, uint32_t src, unsigned cover) {
    const unsigned sa = ((src >> 24) * cover + 127) / 255;
    if (!sa) return;
    const uint32_t d = *dst;
    const unsigned da = (d >> 24) * (255 - sa) / 255;
    if (sa == 255 || !da) {
        *dst = (src & 0xFFFFFFu) | (uint32_t)sa << 24;
        return;
    }
    const unsigned a = sa + da;
    uint32_t out = (uint32_t)a << 24;
    for (int k = 0; k < 24; k += 8) out |= (((src >> k & 255) * sa + (d >> k & 255) * da) / a) << k;
    *dst = out;
}

/* between colour a (t = 0) and b (t = 1), all four channels */
static uint32_t mix(uint32_t a, uint32_t b, float t) {
    if (a == b) return a;
    const unsigned u = t <= 0 ? 0 : t >= 1 ? 256 : (unsigned)(t * 256);
    uint32_t out = 0;
    for (int k = 0; k < 32; k += 8) out |= (((a >> k & 255) * (256 - u) + (b >> k & 255) * u) >> 8) << k;
    return out;
}

static unsigned cover_of(float distance) { /* signed distance, negative inside */
    const float c = 0.5f - distance;
    return c <= 0 ? 0 : c >= 1 ? 255 : (unsigned)(c * 255);
}

/* the pixels a shape can touch, x1 and y1 excluded; clipping also marks the dirty tiles */
typedef struct {
    int x0, y0, x1, y1;
} box;
static box clip(surface s, float x0, float y0, float x1, float y1) {
    box b = { (int)floorf(x0) - 1, (int)floorf(y0) - 1, (int)ceilf(x1) + 1, (int)ceilf(y1) + 1 };
    if (b.x0 < 0) b.x0 = 0;
    if (b.y0 < 0) b.y0 = 0;
    if (b.x1 > s.w) b.x1 = s.w;
    if (b.y1 > s.h) b.y1 = s.h;
    if (s.dirty && b.x0 < b.x1 && b.y0 < b.y1) {
        const int cols = (s.w + GFX_TILE - 1) / GFX_TILE;
        for (int j = b.y0 / GFX_TILE; j <= (b.y1 - 1) / GFX_TILE; j++)
            for (int i = b.x0 / GFX_TILE; i <= (b.x1 - 1) / GFX_TILE; i++) s.dirty[j * cols + i] = 1;
    }
    return b;
}

/* every pixel of the box; AT: address of a pixel. Shapes are tested at pixel centres (+.5). */
#define EACH(b)                           \
    for (int y = (b).y0; y < (b).y1; y++) \
        for (int x = (b).x0; x < (b).x1; x++)
#define AT(s, x, y) (&(s).px[(size_t)(y) * (size_t)(s).w + (size_t)(x)])

void gfx_ellipse(surface s, float cx, float cy, float rx, float ry, uint32_t c0, uint32_t c1) {
    if (rx < 0.5f || ry < 0.5f) return;
    const box b = clip(s, cx - rx, cy - ry, cx + rx, cy + ry);
    const float r = rx < ry ? rx : ry;
    EACH(b) {
        const float dx = ((float)x + .5f - cx) / rx, dy = ((float)y + .5f - cy) / ry;
        const unsigned c = cover_of((sqrtf(dx * dx + dy * dy) - 1) * r);
        if (c) gfx_blend(AT(s, x, y), mix(c0, c1, ((float)y - cy + ry) / (2 * ry)), c);
    }
}

void gfx_poly(surface s, const pt *p, int n, uint32_t c0, uint32_t c1) {
    float x0 = p[0].x, x1 = x0, y0 = p[0].y, y1 = y0;
    for (int i = 1; i < n; i++) {
        x0 = fminf(x0, p[i].x);
        x1 = fmaxf(x1, p[i].x);
        y0 = fminf(y0, p[i].y);
        y1 = fmaxf(y1, p[i].y);
    }
    const box b = clip(s, x0, y0, x1, y1);
    EACH(b) {
        const float px = (float)x + .5f, py = (float)y + .5f;
        float best = 1e12f;
        int inside = 0;
        for (int i = 0, j = n - 1; i < n; j = i++) {
            const float ex = p[j].x - p[i].x, ey = p[j].y - p[i].y, wx = px - p[i].x, wy = py - p[i].y;
            const float len = ex * ex + ey * ey;
            float t = len > 0 ? (wx * ex + wy * ey) / len : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const float dx = wx - ex * t, dy = wy - ey * t, d = dx * dx + dy * dy;
            if (d < best) best = d;
            if ((p[i].y > py) != (p[j].y > py) && px < p[i].x + ex * (py - p[i].y) / ey) inside ^= 1;
        }
        const unsigned c = cover_of(inside ? -sqrtf(best) : sqrtf(best));
        if (c) gfx_blend(AT(s, x, y), mix(c0, c1, y1 > y0 ? (py - y0) / (y1 - y0) : 0), c);
    }
}

void gfx_line(surface s, pt a, pt b_, float r0, float r1, uint32_t col) {
    const float r = fmaxf(r0, r1);
    const box b =
        clip(s, fminf(a.x, b_.x) - r, fminf(a.y, b_.y) - r, fmaxf(a.x, b_.x) + r, fmaxf(a.y, b_.y) + r);
    const float ex = b_.x - a.x, ey = b_.y - a.y, len = ex * ex + ey * ey;
    EACH(b) {
        const float wx = (float)x + .5f - a.x, wy = (float)y + .5f - a.y;
        float t = len > 0 ? (wx * ex + wy * ey) / len : 0;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        const float dx = wx - ex * t, dy = wy - ey * t;
        const unsigned c = cover_of(sqrtf(dx * dx + dy * dy) - (r0 + (r1 - r0) * t));
        if (c) gfx_blend(AT(s, x, y), col, c);
    }
}

void gfx_arc(surface s, float cx, float cy, float r, float thick, float a0, float a1, uint32_t col) {
    const float out = r + thick / 2;
    const box b = clip(s, cx - out, cy - out, cx + out, cy + out);
    EACH(b) {
        const float dx = (float)x + .5f - cx, dy = (float)y + .5f - cy;
        const unsigned c = cover_of(fabsf(sqrtf(dx * dx + dy * dy) - r) - thick / 2);
        if (!c) continue;
        float turn = atan2f(dy, dx) / 6.2831853f - a0;
        turn -= floorf(turn);
        if (turn <= a1 - a0) gfx_blend(AT(s, x, y), col, c);
    }
}

void gfx_glow(surface s, float cx, float cy, float r, uint32_t col) {
    if (r < 1) return;
    const box b = clip(s, cx - r, cy - r, cx + r, cy + r);
    EACH(b) {
        const float dx = (float)x + .5f - cx, dy = (float)y + .5f - cy;
        const float t = 1 - (dx * dx + dy * dy) / (r * r);
        if (t > 0) gfx_blend(AT(s, x, y), col, (unsigned)(t * t * 255));
    }
}

/* a colour turned towards white, flash 0..255 */
static uint32_t whitened(uint32_t c, unsigned flash) {
    if (flash)
        for (int k = 0; k < 24; k += 8) c += ((255 - (c >> k & 255)) * flash / 255) << k;
    return c;
}

/* one sprite pixel onto the canvas; mostly one of the two is opaque or empty */
static void put(uint32_t *d, uint32_t c) {
    if (c >> 24 == 255 || !(*d >> 24))
        *d = c;
    else
        gfx_blend(d, c, 255);
}

/* not scaled: a plain copy, much faster */
static void sprite_copy(surface s, surface src, int ox, int oy, unsigned flash) {
    const box b = clip(s, (float)ox + 1, (float)oy + 1, (float)(ox + src.w) - 1, (float)(oy + src.h) - 1);
    EACH(b) {
        const int i = x - ox, j = y - oy;
        if (i < 0 || j < 0 || i >= src.w || j >= src.h) continue;
        const uint32_t c = *AT(src, i, j);
        if (c >> 24) put(AT(s, x, y), whitened(c, flash));
    }
}

/* How many pixels of a source row in a row, from each one on, are opaque (> 0) or clear (< 0); 0:
 * something between. Lets gfx_sprite go through the inside of a figure without looking at alpha. */
#define SRC_MAX 512 /* widest source picture */
static void runs_of(const uint32_t *row, int n, int16_t *runs) {
    int same = 0;
    for (int i = n - 1; i >= 0; i--) {
        const uint32_t a = row[i] >> 24;
        if (a == 255)
            same = same > 0 ? same + 1 : 1;
        else if (!a)
            same = same < 0 ? same - 1 : -1;
        else
            same = 0;
        runs[i] = (int16_t)same;
    }
}

/* the colour between four source pixels, fu/256 across and fv/256 down; 0: clear */
static uint32_t between(uint32_t q0, uint32_t q1, uint32_t q2, uint32_t q3, uint32_t fu, uint32_t fv) {
    if (!((q0 | q1 | q2 | q3) >> 24)) return 0;
    /* weigh colours by alpha, so clear neighbours do not darken the edge */
    const uint32_t q[4] = { q0, q1, q2, q3 };
    const uint32_t wt[4] = { (256 - fu) * (256 - fv), fu * (256 - fv), (256 - fu) * fv, fu * fv };
    uint32_t a = 0, rgb[3] = { 0, 0, 0 }; /* fits: 65536 * 255 * 255 */
    for (int k = 0; k < 4; k++) {
        const uint32_t wa = wt[k] * (q[k] >> 24);
        a += wa;
        for (int c = 0; c < 3; c++) rgb[c] += wa * (q[k] >> (8 * c) & 255);
    }
    if (!a) return 0;
    uint32_t col = (a >> 16) << 24;
    for (int c = 0; c < 3; c++) col |= (rgb[c] / a) << (8 * c);
    return col;
}

void gfx_sprite(surface s, surface src, float x0, float y0, float w, float h, unsigned flash) {
    if (w < 1 || h < 1) return;
    if (w == (float)src.w && h == (float)src.h) {
        sprite_copy(s, src, (int)floorf(x0 + .5f), (int)floorf(y0 + .5f), flash);
        return;
    }
    if (src.w > SRC_MAX) {
        gfx_sprite_coarse(s, src, x0, y0, w, h, flash);
        return;
    }
    const box b = clip(s, x0, y0, x0 + w, y0 + h);
    /* 16.16 fixed point: source position of a pixel's centre */
    const int32_t du = (int32_t)((float)src.w / w * 65536), dv = (int32_t)((float)src.h / h * 65536);
    const int32_t u0 = (int32_t)((((float)b.x0 + .5f - x0) * (float)src.w / w - .5f) * 65536);
    int32_t v = (int32_t)((((float)b.y0 + .5f - y0) * (float)src.h / h - .5f) * 65536);
    static const uint32_t CLEAR[SRC_MAX];   /* the rows above and below the picture */
    static int16_t runs[2][SRC_MAX];        /* of two source rows; odd and even ones in turn */
    int have[2] = { INT32_MIN, INT32_MIN }; /* which rows these are */
    for (int y = b.y0; y < b.y1; y++, v += dv) {
        const int iv = v >> 16;
        if (iv < -1 || iv >= src.h) continue;
        const uint32_t *r[2] = { iv >= 0 ? AT(src, 0, iv) : CLEAR,
                                 iv + 1 < src.h ? AT(src, 0, iv + 1) : CLEAR };
        for (int k = 0; k < 2; k++)
            if (have[(iv + k) & 1] != iv + k) {
                have[(iv + k) & 1] = iv + k;
                runs_of(r[k], src.w, runs[(iv + k) & 1]);
            }
        const int16_t *n0 = runs[iv & 1], *n1 = runs[(iv + 1) & 1];
        const uint32_t fv = (uint32_t)(v >> 8) & 255;
        int32_t u = u0;
        for (int x = b.x0; x < b.x1; x++, u += du) {
            const int iu = u >> 16;
            if (iu < -1 || iu >= src.w) continue;
            uint32_t *d = AT(s, x, y);
            if (iu >= 0) {
                const int m =
                    n0[iu] > 0 ? (n0[iu] < n1[iu] ? n0[iu] : n1[iu]) : -(n0[iu] > n1[iu] ? n0[iu] : n1[iu]);
                if (m > 1) { /* all opaque, or all clear, up to column iu + m */
                    int n = (int)((((int64_t)(iu + m - 1) << 16) - u + du - 1) / du);
                    if (n > b.x1 - x) n = b.x1 - x;
                    if (n0[iu] > 0) {
                        kern_inside(d, r[0], r[1], u, du, (int)fv, n);
                        if (flash)
                            for (int i = 0; i < n; i++) d[i] = whitened(d[i], flash);
                    }
                    x += n - 1;
                    u += (n - 1) * du;
                    continue;
                }
            }
            const uint32_t q0 = iu >= 0 ? r[0][iu] : 0, q1 = iu + 1 < src.w ? r[0][iu + 1] : 0;
            const uint32_t q2 = iu >= 0 ? r[1][iu] : 0, q3 = iu + 1 < src.w ? r[1][iu + 1] : 0;
            const uint32_t c = between(q0, q1, q2, q3, (uint32_t)(u >> 8) & 255, fv);
            if (c) put(d, whitened(c, flash));
        }
    }
}

void gfx_sprite_coarse(surface s, surface src, float x0, float y0, float w, float h, unsigned flash) {
    if (w < 1 || h < 1) return;
    const box b = clip(s, x0, y0, x0 + w, y0 + h);
    /* 16.16 fixed point, as above, but the source pixel the centre falls into */
    const int32_t du = (int32_t)((float)src.w / w * 65536), dv = (int32_t)((float)src.h / h * 65536);
    const int32_t u0 = (int32_t)((((float)b.x0 + .5f - x0) * (float)src.w / w) * 65536);
    int32_t v = (int32_t)((((float)b.y0 + .5f - y0) * (float)src.h / h) * 65536);
    for (int y = b.y0; y < b.y1; y++, v += dv) {
        const int iv = v >> 16;
        if (iv < 0 || iv >= src.h) continue;
        const uint32_t *r = AT(src, 0, iv);
        int32_t u = u0;
        for (int x = b.x0; x < b.x1; x++, u += du) {
            const int iu = u >> 16;
            if (iu < 0 || iu >= src.w) continue;
            const uint32_t c = r[iu];
            if (c >> 24) put(AT(s, x, y), whitened(c, flash));
        }
    }
}

/* strokes on a 4 x 6 grid: two digits are one point, '|' lifts the pen */
static const char *const GLYPH[37] = {
    "10 30 41 45 36 16 05 01 10|14 32",
    "11 20 26|16 36",
    "01 10 30 41 42 06 46",
    "00 40 23 33 44 45 36 06",
    "36 30 04 44",
    "40 00 03 33 44 45 36 06",
    "40 10 01 05 16 36 45 44 33 03",
    "00 40 16",
    "13 02 01 10 30 41 42 33 13 04 05 16 36 45 44 33",
    "43 13 02 01 10 30 41 45 36 06",
    "06 02 20 42 46|04 44",
    "06 00 30 41 42 33 03|33 44 45 36 06",
    "41 30 10 01 05 16 36 45",
    "06 00 20 42 44 26 06",
    "40 00 06 46|03 33",
    "40 00 06|03 33",
    "41 30 10 01 05 16 36 45 43 23",
    "00 06|40 46|03 43",
    "10 30|20 26|16 36",
    "40 45 36 16 05",
    "00 06|40 04|13 46",
    "00 06 46",
    "06 00 23 40 46",
    "06 00 46 40",
    "10 30 41 45 36 16 05 01 10",
    "06 00 30 41 42 33 03",
    "10 30 41 45 36 16 05 01 10|24 46",
    "06 00 30 41 42 33 03|23 46",
    "41 30 10 01 02 13 33 44 45 36 16 05",
    "00 40|20 26",
    "00 05 16 36 45 40",
    "00 04 26 44 40",
    "00 06 23 46 40",
    "00 46|40 06",
    "00 23 40|23 26",
    "00 40 06 46",
    "21 22|24 25", /* : */
};

/* glyph order: 0-9, A-Z, then the colon */
float gfx_text_width(const char *t, float height) {
    const size_t n = strlen(t);
    return n ? (float)n * height - height / 3 : 0; /* glyph 2/3 of the height, gap 1/3 */
}

void gfx_text(surface s, float x, float y, float height, const char *t, uint32_t col) {
    const float u = height / 6, r = fmaxf(height / 14, 1);
    for (; *t; t++) {
        const float left = x;
        x += height;
        const int k = *t >= '0' && *t <= '9'   ? *t - '0'
                      : *t >= 'A' && *t <= 'Z' ? *t - 'A' + 10
                      : *t == ':'              ? 36
                                               : -1;
        if (k < 0) continue;
        pt last = { 0, 0 };
        int pen = 0;
        for (const char *p = GLYPH[k]; *p;) {
            if (*p == ' ') {
                p++;
                continue;
            }
            if (*p == '|') {
                pen = 0;
                p++;
                continue;
            }
            const pt next = { left + (float)(p[0] - '0') * u, y + (float)(p[1] - '0') * u };
            if (pen) gfx_line(s, last, next, r, r, col);
            last = next;
            pen = 1;
            p += 2;
        }
    }
}
