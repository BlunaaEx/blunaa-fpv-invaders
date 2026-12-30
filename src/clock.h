// SPDX-License-Identifier: AGPL-3.0-or-later
/* The monotonic clock in microseconds: the time base of the whole program. */
#ifndef FPV_INVADERS_CLOCK_H
#define FPV_INVADERS_CLOCK_H
#include <stdint.h>
#include <time.h>

static inline uint64_t clock_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}
#endif
