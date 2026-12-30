// SPDX-License-Identifier: AGPL-3.0-or-later
/* tg_popup_write_card (same seqlock protocol), looking only at the tiles that may have changed;
 * the changed rectangle is in steps of 8 px across. */
#ifndef FPV_INVADERS_CARD_WRITE_H
#define FPV_INVADERS_CARD_WRITE_H
#include "gfx.h"
#include "kern.h"
#include "tg_popup.h"

/* h: the mapped card; card: the straight-alpha canvas of the card's size; tiles: from
 * game_changed(). seq is odd while writing, so the reader can tell a half-written picture. */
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
                for (int x = tx * GFX_TILE; x < (tx + 1) * GFX_TILE && x < h->w; x += 8) {
                    const size_t at = (size_t)y * h->w + x;
                    const int n = h->w - x < 8 ? h->w - x : 8;
                    if (!kern_premul(o + at, card + at, n)) continue; /* premultiplied for the reader */
                    if (x < x0) x0 = x;
                    if (x + n > x1) x1 = x + n;
                    if (y < y0) y0 = y;
                    if (y >= y1) y1 = y + 1;
                }
        }
    if (first) {
        x0 = y0 = 0;
        x1 = h->w;
        y1 = h->h;
    }
    if (x1 <= x0) {
        __atomic_store_n(&h->seq, seq, __ATOMIC_RELEASE);
        return;
    }
    h->dx0 = x0;
    h->dy0 = y0;
    h->dx1 = x1;
    h->dy1 = y1;
    uint32_t next = seq + 2;
    if (next == 0) next = 2;
    __atomic_store_n(&h->seq, next, __ATOMIC_RELEASE);
}
#endif
