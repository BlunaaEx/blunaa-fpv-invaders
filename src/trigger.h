// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Two switches of the radio (tilt.h) as orders for the game: the first shoots, the second brings the
 * next weapon each time it is moved. After fr0gOS (github.com/fr0gzero/fr0gzero-Goggle, MIT).
 */
#ifndef FPV_INVADERS_TRIGGER_H
#define FPV_INVADERS_TRIGGER_H
#include <stdbool.h>
#include <stdint.h>
#include "tilt.h"

#define TRIGGER_ON      300      /* pulled from here on, let go below -300 (of -1000 .. 1000) */
#define TRIGGER_MOVED   400      /* the weapon's switch has another place when it is so far from the last */
#define TRIGGER_BACK_US 500000u  /* back where it was so soon: a button was let go, not a switch moved */
#define TRIGGER_GONE_US 3000000u /* missing for so long: the game shoots by itself again */

/* Start with all zero. */
typedef struct {
    bool seen, down;
    uint64_t seen_at;      /* when the switches were last there */
    bool placed;           /* the next two are known */
    int place, before;     /* of the weapon's switch: now, and before it was last moved */
    uint64_t moved_at;     /* when that was */
    unsigned pulls, swaps; /* since the last report, for the log */
} trigger;

typedef struct {
    bool by_hand;    /* the player shoots; false: the game does */
    bool pulled;     /* the trigger is held */
    bool own_weapon; /* the player chooses the weapon: a kill does not bring the next one */
    bool swap;       /* the next weapon, now */
} orders;

/* wanted: the setting. The orders for this moment. */
orders trigger_step(trigger *t, const switches *s, bool wanted, uint64_t now);
#endif
