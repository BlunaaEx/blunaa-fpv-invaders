// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * What drone.c (taken unchanged from tinkerglass mods/screencast, as are mdc.c and mdc.h) needs
 * from its host program (host.c), and what it offers. frame: copy of the brightness and colour
 * planes; the caller frees data.
 */
#ifndef FPV_INVADERS_BRIDGE_H
#define FPV_INVADERS_BRIDGE_H
#include <stddef.h>
#include <stdint.h>

uint64_t now_us(void);
void vlog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
int stopping(void);

typedef struct {
    unsigned long callbacks, dropped;
    unsigned queue;
    uint64_t t;
} lv_counters_t;
typedef struct {
    uint8_t *data;
    size_t len;
    int w, h;
    uint64_t pts_us;
} dframe_t;

int drone_open(int scale, int fps, char *why, size_t n);
int drone_next(dframe_t *out, int ms);
void drone_counters(lv_counters_t *c);
void drone_close(void);
#endif
