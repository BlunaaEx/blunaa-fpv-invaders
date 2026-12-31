// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The hot loops, integer only. Each has a plain C form (*_c) and, on ARM, a NEON form; both give
 * bit-identical results, which test/test_kern.c checks (on a PC under qemu for the NEON form).
 * Use the names without _c. Users: track.c (shrink, sad, sample, mismatch), ground.c (alike), card_write.h (premul),
 * gfx.c (inside).
 */
#ifndef FPV_INVADERS_KERN_H
#define FPV_INVADERS_KERN_H
#include <stdint.h>
#include <string.h>
#if defined(__ARM_NEON) && !defined(KERN_PLAIN)
#include <arm_neon.h>
#define KERN_NEON 1
#endif

/* ---- 3x3 box average: n output pixels from three input rows ---------------------------------- */
static inline void kern_shrink3_c(const uint8_t *a, const uint8_t *b, const uint8_t *c, uint8_t *out, int n) {
    for (int i = 0; i < n; i++, a += 3, b += 3, c += 3)
        out[i] = (uint8_t)((a[0] + a[1] + a[2] + b[0] + b[1] + b[2] + c[0] + c[1] + c[2] + 4) / 9);
}

/* ---- sum of absolute differences ------------------------------------------------------------- */
static inline uint32_t kern_sad_c(const uint8_t *a, const uint8_t *b, int n) {
    uint32_t s = 0;
    for (int i = 0; i < n; i++) s += a[i] > b[i] ? a[i] - b[i] : b[i] - a[i];
    return s;
}

/* ---- how alike two rows are: adds up b, b * b and a * b ------------------------------------------ */
static inline void kern_alike_c(const uint8_t *a, const uint8_t *b, int n, uint32_t sum[3]) {
    for (int i = 0; i < n; i++) {
        sum[0] += b[i];
        sum[1] += (uint32_t)b[i] * b[i];
        sum[2] += (uint32_t)a[i] * b[i];
    }
}

/* ---- n bilinear samples along a row, weights fx, fy in 1/128 px; result is grey * 16 --------- */
static inline void kern_sample_c(const uint8_t *p, int stride, int fx, int fy, int16_t *out, int n) {
    for (int i = 0; i < n; i++) {
        const unsigned top = p[i] * (128u - fx) + p[i + 1] * (unsigned)fx;
        const unsigned low = p[i + stride] * (128u - fx) + p[i + stride + 1] * (unsigned)fx;
        out[i] = (int16_t)((top * (128u - fy) + low * (unsigned)fy + 512) >> 10);
    }
}

/* ---- sums of gx*e and gy*e with e = got - want ------------------------------------------------ */
static inline void kern_mismatch_c(const int16_t *got, const int16_t *want, const int16_t *gx,
                                   const int16_t *gy, int n, int32_t *bx, int32_t *by) {
    int32_t x = 0, y = 0;
    for (int i = 0; i < n; i++) {
        const int32_t e = got[i] - want[i];
        x += e * gx[i];
        y += e * gy[i];
    }
    *bx = x;
    *by = y;
}

/* ---- straight alpha -> premultiplied, stored only where different; 1 if anything differed ----- */
static inline uint32_t kern_premul_px(uint32_t p) {
    const uint32_t a = p >> 24;
    const uint32_t r = (((p >> 16) & 255) * a + 127) / 255, g = (((p >> 8) & 255) * a + 127) / 255,
                   b = ((p & 255) * a + 127) / 255;
    return a << 24 | r << 16 | g << 8 | b;
}
static inline int kern_premul_c(uint32_t *dst, const uint32_t *src, int n) {
    int changed = 0;
    for (int i = 0; i < n; i++) {
        const uint32_t p = kern_premul_px(src[i]);
        if (dst[i] != p) {
            dst[i] = p;
            changed = 1;
        }
    }
    return changed;
}

/* ---- scaling the opaque inside of a picture ----------------------------------------------------- */
/* n pixels at the 16.16 columns u, u + du ..., fv/256 of the way from row a to row b */
static inline void kern_inside_c(uint32_t *out, const uint32_t *a, const uint32_t *b, int32_t u, int32_t du,
                                 int fv, int n) {
    for (int i = 0; i < n; i++, u += du) {
        const uint32_t *p = a + (u >> 16), *q = b + (u >> 16);
        const uint32_t f = (uint32_t)(u >> 8) & 255, g = (uint32_t)fv;
        uint32_t c = 0;
        for (int k = 0; k < 32; k += 8) {
            const uint32_t left = (p[0] >> k & 255) * (256 - g) + (q[0] >> k & 255) * g;
            const uint32_t right = (p[1] >> k & 255) * (256 - g) + (q[1] >> k & 255) * g;
            c |= ((left * (256 - f) + right * f) >> 16) << k;
        }
        out[i] = c;
    }
}

#ifdef KERN_NEON
static inline void kern_shrink3(const uint8_t *a, const uint8_t *b, const uint8_t *c, uint8_t *out, int n) {
    int i = 0;
    for (; i + 8 <= n; i += 8, a += 24, b += 24, c += 24) {
        const uint8x8x3_t x = vld3_u8(a), y = vld3_u8(b), z = vld3_u8(c);
        uint16x8_t s = vaddq_u16(vaddl_u8(x.val[0], x.val[1]), vaddl_u8(x.val[2], y.val[0]));
        s = vaddq_u16(s, vaddq_u16(vaddl_u8(y.val[1], y.val[2]), vaddl_u8(z.val[0], z.val[1])));
        s = vaddq_u16(vaddw_u8(s, z.val[2]), vdupq_n_u16(4));
        const uint32x4_t lo = vmull_n_u16(vget_low_u16(s), 7282),
                         hi = vmull_n_u16(vget_high_u16(s), 7282); /* /9 */
        vst1_u8(out + i, vmovn_u16(vcombine_u16(vshrn_n_u32(lo, 16), vshrn_n_u32(hi, 16))));
    }
    kern_shrink3_c(a, b, c, out + i, n - i);
}

static inline uint32_t kern_sad(const uint8_t *a, const uint8_t *b, int n) {
    uint32x4_t s = vdupq_n_u32(0);
    int i = 0;
    for (; i + 16 <= n; i += 16) {
        const uint8x16_t x = vld1q_u8(a + i), y = vld1q_u8(b + i);
        uint16x8_t d = vabdl_u8(vget_low_u8(x), vget_low_u8(y));
        d = vabal_u8(d, vget_high_u8(x), vget_high_u8(y));
        s = vpadalq_u16(s, d);
    }
    const uint32x2_t two = vadd_u32(vget_low_u32(s), vget_high_u32(s));
    return vget_lane_u32(vpadd_u32(two, two), 0) + kern_sad_c(a + i, b + i, n - i);
}

static inline uint32_t kern_total(uint32x4_t v) {
    const uint32x2_t two = vadd_u32(vget_low_u32(v), vget_high_u32(v));
    return vget_lane_u32(vpadd_u32(two, two), 0);
}
static inline void kern_alike(const uint8_t *a, const uint8_t *b, int n, uint32_t sum[3]) {
    uint32x4_t s = vdupq_n_u32(0), q = s, c = s;
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        const uint8x8_t x = vld1_u8(a + i), y = vld1_u8(b + i);
        s = vaddw_u16(s, vpaddl_u8(y));
        q = vpadalq_u16(q, vmull_u8(y, y));
        c = vpadalq_u16(c, vmull_u8(x, y));
    }
    sum[0] += kern_total(s), sum[1] += kern_total(q), sum[2] += kern_total(c);
    kern_alike_c(a + i, b + i, n - i, sum);
}

static inline void kern_sample(const uint8_t *p, int stride, int fx, int fy, int16_t *out, int n) {
    const uint8x8_t l = vdup_n_u8((uint8_t)(128 - fx)), r = vdup_n_u8((uint8_t)fx);
    const uint16x4_t t = vdup_n_u16((uint16_t)(128 - fy)), u = vdup_n_u16((uint16_t)fy);
    int i = 0;
    for (; i + 8 <= n; i += 8) {
        const uint16x8_t top = vmlal_u8(vmull_u8(vld1_u8(p + i), l), vld1_u8(p + i + 1), r);
        const uint16x8_t low = vmlal_u8(vmull_u8(vld1_u8(p + i + stride), l), vld1_u8(p + i + stride + 1), r);
        const uint32x4_t a = vmlal_u16(vmull_u16(vget_low_u16(top), t), vget_low_u16(low), u);
        const uint32x4_t b = vmlal_u16(vmull_u16(vget_high_u16(top), t), vget_high_u16(low), u);
        vst1q_s16(out + i, vreinterpretq_s16_u16(vcombine_u16(vrshrn_n_u32(a, 10), vrshrn_n_u32(b, 10))));
    }
    kern_sample_c(p + i, stride, fx, fy, out + i, n - i);
}

static inline int32_t kern_sum4(int32x4_t v) {
    const int32x2_t two = vadd_s32(vget_low_s32(v), vget_high_s32(v));
    return vget_lane_s32(vpadd_s32(two, two), 0);
}

static inline void kern_mismatch(const int16_t *got, const int16_t *want, const int16_t *gx,
                                 const int16_t *gy, int n, int32_t *bx, int32_t *by) {
    int32x4_t x = vdupq_n_s32(0), y = vdupq_n_s32(0);
    int i = 0;
    for (; i + 4 <= n; i += 4) {
        const int16x4_t e = vsub_s16(vld1_s16(got + i), vld1_s16(want + i));
        x = vmlal_s16(x, e, vld1_s16(gx + i));
        y = vmlal_s16(y, e, vld1_s16(gy + i));
    }
    int32_t rx, ry;
    kern_mismatch_c(got + i, want + i, gx + i, gy + i, n - i, &rx, &ry);
    *bx = kern_sum4(x) + rx, *by = kern_sum4(y) + ry;
}

static inline int kern_premul(uint32_t *dst, const uint32_t *src, int n) {
    int i = 0;
    uint8x8_t diff = vdup_n_u8(0);
    const uint16x8_t half = vdupq_n_u16(127), one = vdupq_n_u16(1);
    for (; i + 8 <= n; i += 8) {
        uint8x8x4_t p = vld4_u8((const uint8_t *)(src + i));
        for (int k = 0; k < 3; k++) {
            const uint16x8_t t = vaddq_u16(vmull_u8(p.val[k], p.val[3]), half);
            p.val[k] = vshrn_n_u16(vaddq_u16(vaddq_u16(t, one), vshrq_n_u16(t, 8)), 8); /* /255 */
        }
        const uint8x8x4_t o = vld4_u8((const uint8_t *)(dst + i));
        for (int k = 0; k < 4; k++) diff = vorr_u8(diff, veor_u8(o.val[k], p.val[k]));
        vst4_u8((uint8_t *)(dst + i), p);
    }
    const int tail = kern_premul_c(dst + i, src + i, n - i);
    return tail || vget_lane_u64(vreinterpret_u64_u8(diff), 0) != 0;
}

static inline void kern_inside(uint32_t *out, const uint32_t *a, const uint32_t *b, int32_t u, int32_t du,
                               int fv, int n) {
    const uint16x8_t from_a = vdupq_n_u16((uint16_t)(256 - fv)), from_b = vdupq_n_u16((uint16_t)fv);
    for (int i = 0; i < n; i++, u += du) {
        const uint8x8_t p = vld1_u8((const uint8_t *)(a + (u >> 16)));
        const uint8x8_t q = vld1_u8((const uint8_t *)(b + (u >> 16)));
        const uint16x8_t v = vmlaq_u16(vmulq_u16(vmovl_u8(p), from_a), vmovl_u8(q), from_b);
        const uint16_t f = (uint16_t)(u >> 8 & 255);
        const uint32x4_t s =
            vmlal_n_u16(vmull_n_u16(vget_low_u16(v), (uint16_t)(256 - f)), vget_high_u16(v), f);
        const uint16x4_t c = vshrn_n_u32(s, 16);
        vst1_lane_u32(out + i, vreinterpret_u32_u8(vmovn_u16(vcombine_u16(c, c))), 0);
    }
}
#else
#define kern_shrink3  kern_shrink3_c
#define kern_sad      kern_sad_c
#define kern_alike    kern_alike_c
#define kern_sample   kern_sample_c
#define kern_mismatch kern_mismatch_c
#define kern_premul   kern_premul_c
#define kern_inside   kern_inside_c
#endif
#endif
