// SPDX-License-Identifier: AGPL-3.0-or-later
/* See osd_tap.h. */
#include <string.h>
#include "osd_tap.h"

enum { CLEAR = 2, WRITE = 3 }; /* WRITE: 3, row, column, attribute, characters */
/* Betaflight's osd_symbols.h */
#define SYM_ROLL  0x14
#define SYM_PITCH 0x15
#define ARROW_0   0x60 /* one of 16 arrows stands before the heading */
#define ARROW_15  0x6F
#define GONE_US   1500000u /* a number that is missing for so long is not shown any more */

static int digit(uint8_t c) { return c >= '0' && c <= '9' ? c - '0' : -1; }

/* " 02.2", "-10.1", "-102.2": in tenths */
static bool read_angle(const uint8_t *c, int left, int32_t *out) {
    int i = 0, value = 0, digits = 0;
    while (i < left && (c[i] == ' ' || !c[i])) i++;
    const bool minus = i < left && c[i] == '-';
    if (minus) i++;
    for (; i < left && digit(c[i]) >= 0 && digits < 3; i++, digits++) value = value * 10 + digit(c[i]);
    if (!digits || i + 1 >= left || c[i] != '.' || digit(c[i + 1]) < 0) return false;
    value = value * 10 + digit(c[i + 1]);
    if (value > 1800) return false;
    *out = minus ? -value : value;
    return true;
}

/* "090" and nothing that would make it a longer number */
static bool read_heading(const uint8_t *c, int left, int32_t *out) {
    if (left < 3 || digit(c[0]) < 0 || digit(c[1]) < 0 || digit(c[2]) < 0) return false;
    if (left > 3 && (digit(c[3]) >= 0 || c[3] == '.')) return false;
    const int value = digit(c[0]) * 100 + digit(c[1]) * 10 + digit(c[2]);
    if (value > 359) return false;
    *out = value;
    return true;
}

/* the number behind the symbol at row, col. false: there is none */
static bool read_at(osd_grid *g, int which, int row, int col) {
    const uint8_t *c = &g->cell[row][col];
    const int left = OSD_COLS - col - 1;
    switch (which) {
    case 0: return *c == SYM_PITCH && read_angle(c + 1, left, &g->note.pitch);
    case 1: return *c == SYM_ROLL && read_angle(c + 1, left, &g->note.roll);
    default: return *c >= ARROW_0 && *c <= ARROW_15 && read_heading(c + 1, left, &g->note.heading);
    }
}

bool osd_feed(osd_grid *g, const uint8_t *data, uint32_t len, uint64_t now) {
    if (!data || !len || (data[0] != CLEAR && data[0] != WRITE)) return false;
    if (data[0] == WRITE && (len <= 4 || data[1] >= OSD_ROWS || data[2] >= OSD_COLS)) return false;
    g->note.magic = TILT_MAGIC;
    g->note.messages++;
    g->note.at = now;
    int row = -1, from = 0, to = 0;
    if (data[0] == CLEAR)
        memset(g->cell, 0, sizeof g->cell);
    else {
        row = data[1];
        from = data[2];
        uint32_t n = len - 4;
        if (n > (uint32_t)(OSD_COLS - from)) n = (uint32_t)(OSD_COLS - from);
        to = from + (int)n;
        memcpy(&g->cell[row][from], data + 4, n);
    }
    g->note.has = 0;
    for (int which = 0; which < 3; which++) {
        bool there = read_at(g, which, g->row[which], g->col[which]);
        for (int col = from; col < to && !there; col++) /* has it come somewhere else? */
            if (read_at(g, which, row, col)) {
                g->row[which] = row;
                g->col[which] = col;
                there = true;
            }
        if (there) g->seen_at[which] = now;
        /* between a clear and the writing of everything it is gone for a moment */
        if (g->seen_at[which] && now - g->seen_at[which] < GONE_US) g->note.has |= 1u << which;
    }
    return true;
}
