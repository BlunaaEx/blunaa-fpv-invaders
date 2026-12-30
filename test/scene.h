// SPDX-License-Identifier: AGPL-3.0-or-later
/* A textured wall for the host tests, seen shifted, turned and zoomed. */
#include <math.h>
#include <stdint.h>

static float scene_hash(int x, int y) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 255);
}

static float scene_at(float x, float y, float cell) {
    const float fx = x / cell, fy = y / cell;
    const int ix = (int)floorf(fx), iy = (int)floorf(fy);
    const float u = fx - (float)ix, v = fy - (float)iy;
    return (scene_hash(ix, iy) * (1 - u) + scene_hash(ix + 1, iy) * u) * (1 - v) +
           (scene_hash(ix, iy + 1) * (1 - u) + scene_hash(ix + 1, iy + 1) * u) * v;
}

/* the picture w x h: a wall point q (from the centre) shows at zoom*R(turn)*q + (dx, dy) */
static void scene(uint8_t *img, int w, int h, float dx, float dy, float turn, float zoom) {
    const float cell = (float)w / 26;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            const float u = (float)x - (float)w / 2 - dx, v = (float)y - (float)h / 2 - dy;
            const float qx = (cosf(turn) * u + sinf(turn) * v) / zoom,
                        qy = (-sinf(turn) * u + cosf(turn) * v) / zoom;
            img[y * w + x] = (uint8_t)scene_at(qx + 4000, qy + 4000, cell);
        }
}
