// SPDX-License-Identifier: AGPL-3.0-or-later
/* Synthetic 36h11 marker pictures for the host tests (720x540 grey). */
#include <math.h>
#include <stdint.h>

static const unsigned long long CODE[] = {
#include "ar_codes.inc"
};
#define W 720
#define H 540

/* id's marker, edge `s` px, centred on (cx, cy), turned by `a` radians, on white paper */
static void marker(uint8_t *img, int id, float cx, float cy, float s, float a) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float acc = 0;
            int in = 0;
            for (int k = 0; k < 16; k++) {                    /* 4x4 supersampling */
                float dx = (float)x - .375f + (float)(k % 4) * .25f - cx, dy = (float)y - .375f + (float)(k / 4) * .25f - cy;
                float u = (dx * cosf(a) + dy * sinf(a)) / s + .5f, v = (-dx * sinf(a) + dy * cosf(a)) / s + .5f;
                if (u < -.15f || u > 1.15f || v < -.15f || v > 1.15f) continue;
                in++;
                if (u < 0 || u > 1 || v < 0 || v > 1) { acc += 220; continue; }
                int X = (int)(u * 8) - 1, Y = (int)(v * 8) - 1;
                int white = X >= 0 && X < 6 && Y >= 0 && Y < 6 && (CODE[id] >> (35 - (Y * 6 + X)) & 1);
                acc += white ? 220 : 20;
            }
            if (in) img[y * W + x] = (uint8_t)((acc + (float)(16 - in) * img[y * W + x]) / 16);
        }
}
