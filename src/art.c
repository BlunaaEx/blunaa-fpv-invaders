// SPDX-License-Identifier: AGPL-3.0-or-later
/* See art.h. Called from the drawing thread only. */
#include "art.h"
#include "clock.h"
#include <stdlib.h>
#include <string.h>

#define SPECTRE 7 /* its place in MONSTERS of tools/pack_assets.py */

/* run length coded pixels of a picture, through its own colours */
static void unpack(const pk_image *m, uint32_t *out) {
    const uint8_t *r = PK_RLE + m->rle;
    const size_t n = (size_t)m->w * m->h;
    for (size_t i = 0; i < n; r += 2) {
        const uint32_t c = r[1] ? PK_PALETTE[m->pal + r[1] - 1] : 0;
        for (int k = 0; k < r[0] && i < n; k++) out[i++] = c;
    }
}

surface art_picture(int n, int *x, int *y) {
    static uint32_t *done[PK_IMAGE_N];
    if (n < 0 || n >= PK_IMAGE_N) return (surface){ NULL, 0, 0, NULL };
    const pk_image *m = &PK_IMAGES[n];
    if (x) *x = m->x;
    if (y) *y = m->y;
    if (!done[n]) {
        done[n] = malloc((size_t)m->w * m->h * 4);
        if (!done[n]) return (surface){ NULL, 0, 0, NULL };
        unpack(m, done[n]);
    }
    return (surface){ done[n], m->w, m->h, NULL };
}

surface art_gun(int which, int group, int k, int *x, int *y) {
    const pk_gun *g = &PK_GUN[which];
    if (!g->n[group]) return (surface){ NULL, 0, 0, NULL };
    return art_picture(g->first[group] + k % g->n[group], x, y);
}

void art_prepare(void) {
    static int done;
    if (done) return;
    done = 1;
    for (int n = PK_KINDS * PK_VIEWS * PK_FRAMES; n < PK_IMAGE_N; n++) art_picture(n, NULL, NULL);
}

void art_cells(int kind, int view, int frame, uint32_t *out) {
    static uint32_t tmp[PK_GRID * PK_GRID];
    const pk_image *m = &PK_IMAGES[PK_MONSTER + (kind * PK_VIEWS + view) * PK_FRAMES + frame];
    memset(out, 0, sizeof tmp);
    unpack(m, tmp);
    for (int y = 0; y < m->h; y++)
        memcpy(out + (y + m->y) * PK_GRID + m->x, tmp + y * m->w, (size_t)m->w * 4);
}

static uint32_t shade(uint32_t c, int percent) {
    const uint32_t r = (c >> 16 & 255) * (uint32_t)percent / 100,
                   g = (c >> 8 & 255) * (uint32_t)percent / 100, b = (c & 255) * (uint32_t)percent / 100;
    return (c & 0xFF000000u) | (r > 255 ? 255 : r) << 16 | (g > 255 ? 255 : g) << 8 | (b > 255 ? 255 : b);
}

static void block(uint32_t *px, int x, int y, int w, int h, uint32_t c) {
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) px[(y + j) * ART_SIDE + x + i] = c;
}

/* The cubes of one picture: first their sides, two pixels down and to the right in shadow, then
 * their fronts with a light upper and a dark lower edge. */
static void build(int kind, int view, int frame, uint32_t *px) {
    static uint32_t cell[PK_GRID * PK_GRID];
    const int off = (ART_SIDE - PK_GRID * ART_CUBE) / 2;
    art_cells(kind, view, frame, cell);
    memset(px, 0, (size_t)ART_SIDE * ART_SIDE * 4);
    for (int y = 0; y < PK_GRID; y++)
        for (int x = 0; x < PK_GRID; x++)
            if (cell[y * PK_GRID + x])
                block(px, off + x * ART_CUBE + 2, off + y * ART_CUBE + 2, ART_CUBE, ART_CUBE,
                      shade(cell[y * PK_GRID + x], 40));
    for (int y = 0; y < PK_GRID; y++)
        for (int x = 0; x < PK_GRID; x++) {
            const uint32_t c = cell[y * PK_GRID + x];
            if (!c) continue;
            const int u = off + x * ART_CUBE, v = off + y * ART_CUBE;
            block(px, u, v, ART_CUBE, ART_CUBE, c);
            block(px, u, v, ART_CUBE, 1, shade(c, 125));
            block(px, u, v + ART_CUBE - 1, ART_CUBE, 1, shade(c, 72));
            block(px, u + ART_CUBE - 1, v + 1, 1, ART_CUBE - 1, shade(c, 82));
        }
    if (kind != SPECTRE) return;
    for (int i = 0; i < ART_SIDE * ART_SIDE; i++)
        if (px[i]) px[i] = (px[i] & 0x00FFFFFFu) | 0x6E000000u; /* half seen through */
}

static unsigned builds, worst;
unsigned art_builds(void) { return builds; }

unsigned art_worst_us(void) {
    const unsigned w = worst;
    worst = 0;
    return w;
}

surface art_view(int kind, int view, int frame) {
    static struct {
        int key;
        unsigned used;
        uint32_t *px;
    } slot[ART_CACHE];
    static unsigned turn;
    const int key = (kind * PK_VIEWS + view) * PK_FRAMES + frame + 1;
    int old = 0;
    turn++;
    for (int i = 0; i < ART_CACHE; i++) {
        if (slot[i].key == key) {
            slot[i].used = turn;
            return (surface){ slot[i].px, ART_SIDE, ART_SIDE, NULL };
        }
        if (slot[i].used < slot[old].used) old = i;
    }
    if (!slot[old].px && !(slot[old].px = malloc((size_t)ART_SIDE * ART_SIDE * 4)))
        return (surface){ NULL, 0, 0, NULL };
    const uint64_t from = clock_us();
    build(kind, view, frame, slot[old].px);
    if (clock_us() - from > worst) worst = (unsigned)(clock_us() - from);
    builds++;
    slot[old].key = key;
    slot[old].used = turn;
    return (surface){ slot[old].px, ART_SIDE, ART_SIDE, NULL };
}

static uint32_t in_light(uint32_t c, const uint8_t shade[3]) {
    uint32_t out = c & 0xFF000000u;
    for (int k = 0; k < 3; k++) {
        const uint32_t v = (c >> (8 * k) & 255) * shade[k] / 16;
        out |= (v > 255 ? 255 : v) << (8 * k);
    }
    return out;
}

surface art_lit(int kind, int view, int frame, const uint8_t shade[3], int feet) {
    static struct {
        uint64_t key;
        unsigned used;
        uint32_t *px;
    } slot[4];
    static unsigned turn;
    const surface art = art_view(kind, view, frame);
    if (!art.px || (shade[0] == 16 && shade[1] == 16 && shade[2] == 16 && !feet)) return art;
    const uint64_t key = (uint64_t)((kind * PK_VIEWS + view) * PK_FRAMES + frame + 1) << 40 |
                         (uint64_t)(unsigned)feet << 24 | (uint64_t)shade[0] << 16 | (uint64_t)shade[1] << 8 |
                         shade[2];
    int old = 0;
    turn++;
    for (int i = 0; i < 4; i++) {
        if (slot[i].key == key) {
            slot[i].used = turn;
            return (surface){ slot[i].px, ART_SIDE, ART_SIDE, NULL };
        }
        if (slot[i].used < slot[old].used) old = i;
    }
    if (!slot[old].px && !(slot[old].px = malloc((size_t)ART_SIDE * ART_SIDE * 4))) return art;
    uint32_t *px = slot[old].px;
    for (int i = 0; i < ART_SIDE * ART_SIDE; i++) px[i] = art.px[i] ? in_light(art.px[i], shade) : 0;
    /* the soles: away over some rows, by cubes of uneven height, as in grass */
    for (int y = feet ? feet - ART_FADE : ART_SIDE; y < ART_SIDE; y++)
        for (int x = 0; x < ART_SIDE; x++) {
            uint32_t *p = &px[y * ART_SIDE + x];
            if (!*p) continue;
            const unsigned blade = (unsigned)(x / ART_CUBE) * 2654435761u >> 28; /* 0..15 */
            const int deep = y - (feet - ART_FADE) + (int)blade / 2 - 4;
            const int left = 255 - (deep < 0 ? 0 : deep > ART_FADE ? ART_FADE : deep) * 200 / ART_FADE;
            *p = (*p & 0x00FFFFFFu) | (*p >> 24) * (uint32_t)left / 255 << 24;
        }
    slot[old].key = key;
    slot[old].used = turn;
    return (surface){ px, ART_SIDE, ART_SIDE, NULL };
}
