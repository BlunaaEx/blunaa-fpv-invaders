// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: each fast loop gives exactly what its plain C form gives (NEON: run under qemu). */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kern.h"

static uint8_t byte(void) {
    const int r = rand() % 20;
    return r == 0 ? 0 : r == 1 ? 255 : (uint8_t)rand();
}

int main(void) {
    static uint8_t a[4096], b[4096], c[4096];
    for (int round = 0; round < 400; round++) {
        for (int i = 0; i < 4096; i++) {
            a[i] = byte();
            b[i] = byte();
            c[i] = byte();
        }
        const int n = 1 + rand() % 90, off = rand() % 7;

        uint8_t s1[100], s2[100];
        kern_shrink3(a + off, b + off, c + off, s1, n);
        kern_shrink3_c(a + off, b + off, c + off, s2, n);
        assert(!memcmp(s1, s2, (size_t)n));
        assert(kern_sad(a + off, b + off, n) == kern_sad_c(a + off, b + off, n));

        uint32_t t1[3] = { 5, 6, 7 }, t2[3] = { 5, 6, 7 };
        kern_alike(a + off, b + off, n, t1);
        kern_alike_c(a + off, b + off, n, t2);
        assert(!memcmp(t1, t2, sizeof t1));

        int16_t g1[100], g2[100], w[100], gx[100], gy[100];
        const int fx = rand() % 129, fy = rand() % 129;
        kern_sample(a + off, 128, fx, fy, g1, n);
        kern_sample_c(a + off, 128, fx, fy, g2, n);
        assert(!memcmp(g1, g2, (size_t)n * 2));

        for (int i = 0; i < n; i++) {
            w[i] = (int16_t)(rand() % 4081);
            gx[i] = (int16_t)(rand() % 4081 - 2040);
            gy[i] = (int16_t)(rand() % 4081 - 2040);
        }
        int32_t x1, y1, x2, y2;
        kern_mismatch(g1, w, gx, gy, n, &x1, &y1);
        kern_mismatch_c(g1, w, gx, gy, n, &x2, &y2);
        assert(x1 == x2 && y1 == y2);

        uint32_t src[100], d1[100], d2[100];
        for (int i = 0; i < n; i++) {
            src[i] = (uint32_t)byte() << 24 | (uint32_t)byte() << 16 | (uint32_t)byte() << 8 | byte();
            d1[i] = d2[i] = (uint32_t)rand();
        }
        assert(kern_premul(d1, src, n) == kern_premul_c(d2, src, n) && !memcmp(d1, d2, (size_t)n * 4));
        assert(kern_premul(d1, src, n) == 0);
        d1[rand() % n] ^= 1u << (rand() % 32);
        assert(kern_premul(d1, src, n) == 1 && !memcmp(d1, d2, (size_t)n * 4));
    }
    /* scaling: random rows and steps, enlarging and shrinking */
    for (int round = 0; round < 2000; round++) {
        uint32_t r1[72], r2[72], o1[100], o2[100];
        const int n = 2 + rand() % 70, m = 1 + rand() % 100, f = rand() % 256;
        for (int i = 0; i < n; i++) {
            r1[i] = 0xFF000000u | (uint32_t)byte() << 16 | (uint32_t)byte() << 8 | byte();
            r2[i] = 0xFF000000u | (uint32_t)byte() << 16 | (uint32_t)byte() << 8 | byte();
        }
        const int32_t u = rand() % 65536, du = (int32_t)((((int64_t)(n - 1) << 16) - u - 1) / m);
        kern_inside(o1, r1, r2, u, du, f, m);
        kern_inside_c(o2, r1, r2, u, du, f, m);
        assert(!memcmp(o1, o2, (size_t)m * 4));
        for (int i = 0; i < m; i++) assert(o1[i] >> 24 == 255);
    }
    /* every value and alpha */
    for (unsigned a8 = 0; a8 < 256; a8++) {
        uint32_t src[256], d[256] = { 0 };
        for (unsigned v = 0; v < 256; v++) src[v] = a8 << 24 | v << 16 | (255 - v) << 8 | v;
        kern_premul(d, src, 256);
        for (unsigned v = 0; v < 256; v++) assert(d[v] == kern_premul_px(src[v]));
    }
#ifdef KERN_NEON
    puts("kern: NEON and plain C agree");
#else
    puts("kern: plain C ok");
#endif
    return 0;
}
