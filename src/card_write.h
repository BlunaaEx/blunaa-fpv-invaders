// SPDX-License-Identifier: AGPL-3.0-or-later
/* tg_popup_write_card (same seqlock protocol), looking only at the tiles that may have changed. */
#ifndef FPV_INVADERS_CARD_WRITE_H
#define FPV_INVADERS_CARD_WRITE_H
#include "gfx.h"
#include "tg_popup.h"

static inline void card_write_tiles(tg_popup_hdr *h, const uint32_t *card, const uint8_t *tiles) {
    const uint32_t seq = __atomic_load_n(&h->seq, __ATOMIC_RELAXED);
    const int first = seq == 0, cols = (h->w + GFX_TILE - 1) / GFX_TILE;
    __atomic_store_n(&h->seq, seq + 1, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_RELEASE);
    int x0 = h->w, y0 = h->h, x1 = 0, y1 = 0;
    uint32_t *o = tg_popup_pixels(h);
    for (int ty = 0; ty * GFX_TILE < h->h; ty++)
        for (int tx = 0; tx < cols; tx++) {
            if (!first && !tiles[ty * cols + tx]) continue;
            for (int y = ty * GFX_TILE; y < (ty + 1) * GFX_TILE && y < h->h; y++)
                for (int x = tx * GFX_TILE; x < (tx + 1) * GFX_TILE && x < h->w; x++) {
                    uint32_t p = card[(size_t)y * h->w + x];
                    const uint32_t a = p >> 24;
                    if (!a) p = 0;
                    else if (a != 255) {                              /* premultiplied for the reader */
                        const uint32_t r = (((p >> 16) & 255) * a + 127) / 255, g = (((p >> 8) & 255) * a + 127) / 255,
                                       b = ((p & 255) * a + 127) / 255;
                        p = a << 24 | r << 16 | g << 8 | b;
                    }
                    uint32_t *d = o + (size_t)y * h->w + x;
                    if (!first && *d == p) continue;
                    *d = p;
                    if (x < x0) x0 = x;
                    if (x >= x1) x1 = x + 1;
                    if (y < y0) y0 = y;
                    if (y >= y1) y1 = y + 1;
                }
        }
    if (x1 <= x0) { __atomic_store_n(&h->seq, seq, __ATOMIC_RELEASE); return; }
    h->dx0 = x0; h->dy0 = y0; h->dx1 = x1; h->dy1 = y1;
    uint32_t next = seq + 2;
    if (next == 0) next = 2;
    __atomic_store_n(&h->seq, next, __ATOMIC_RELEASE);
}
#endif
