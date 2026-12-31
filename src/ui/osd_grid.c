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

/* ---- the switches ---------------------------------------------------------------------------- */

#define FOUR_US  300000u /* the numbers may be half written or gone for so long */
#define APART_US 200000u /* two numbers that differ for so long are of two switches */
#define NEAR     8       /* a channel trembles by one or two */
#define AN_END   900     /* where a switch rests or is pulled to, at least */

static bool blank(uint8_t c) { return c == ' ' || !c; }

/* "%5d" with its last digit at row, col */
static bool read_number(const osd_grid *g, int row, int col, int *out) {
    const uint8_t *c = g->cell[row];
    if (col < 4 || col >= OSD_COLS || digit(c[col]) < 0) return false;
    if (col + 1 < OSD_COLS && !blank(c[col + 1])) return false;
    int i = col, value = 0, unit = 1;
    for (; i > col - 5 && digit(c[i]) >= 0; i--, unit *= 10) value += digit(c[i]) * unit;
    if (i > col - 5 && c[i] == '-') {
        value = -value;
        i--;
    }
    for (; i > col - 5; i--)
        if (!blank(c[i])) return false;
    *out = value;
    return value >= -TILT_SWITCH_MAX && value <= TILT_SWITCH_MAX;
}

static bool near(int a, int b) { return a - b <= NEAR && b - a <= NEAR; }

/* the four numbers at row, col: the first and the third of them, if each pair agrees */
static bool read_four(const osd_grid *g, int row, int col, int *trigger, int *guns) {
    int v[4];
    if (row < 0 || row + 3 >= OSD_ROWS) return false;
    for (int i = 0; i < 4; i++)
        if (!read_number(g, row + i, col, &v[i])) return false;
    *trigger = v[0];
    *guns = v[2];
    return near(v[0], v[1]) && near(v[2], v[3]);
}

/* The four numbers are where they were: notes them. */
static bool follow_four(osd_grid *g, uint64_t now) {
    int trigger, guns;
    if (!g->four.found || !read_four(g, g->four.row, g->four.col, &trigger, &guns)) return false;
    g->four.seen_at = now;
    g->note.trigger = trigger;
    g->note.guns = guns;
    if (near(trigger, guns))
        g->four.apart = 0;
    else if (!g->four.apart)
        g->four.apart = now;
    else if (now - g->four.apart >= APART_US)
        g->four.two = true;
    return true;
}

/* Looks for them where row `row`, columns from .. to - 1 is one of them. Four numbers that belong to
 * something else will hardly have the first at an end. */
static void find_four(osd_grid *g, int row, int from, int to) {
    for (int r = row > 3 ? row - 3 : 0; r <= row; r++)
        for (int col = from > 4 ? from : 4; col < to; col++) {
            int trigger, guns;
            if (!read_four(g, r, col, &trigger, &guns) || (trigger > -AN_END && trigger < AN_END)) continue;
            g->four.found = true;
            g->four.row = r;
            g->four.col = col;
            return;
        }
}

/* After something was written there; row < 0: all was cleared. */
static void read_switches(osd_grid *g, int row, int from, int to, uint64_t now) {
    if (!follow_four(g, now)) {
        if (g->four.found && now - g->four.seen_at >= FOUR_US) {
            memset(&g->four, 0, sizeof g->four);
            g->note.trigger = g->note.guns = 0;
        }
        if (!g->four.found && row >= 0) {
            find_four(g, row, from, to);
            (void)follow_four(g, now);
        }
    }
    if (g->four.found) g->note.has |= TILT_TRIGGER | (g->four.two ? (uint32_t)TILT_GUNS : 0u);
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
    read_switches(g, row, from, to, now);
    return true;
}
