// SPDX-License-Identifier: AGPL-3.0-or-later
/* See trigger.h. */
#include "trigger.h"
#include <stdlib.h>
#include <string.h>

/* true: the weapon's switch has been moved to another place */
static bool moved(trigger *t, int guns, uint64_t now) {
    if (!t->placed) {
        t->placed = true;
        t->place = t->before = guns;
        return false;
    }
    if (abs(guns - t->place) < TRIGGER_MOVED) return false;
    const bool back = abs(guns - t->before) < TRIGGER_MOVED && now - t->moved_at < TRIGGER_BACK_US;
    t->before = t->place;
    t->place = guns;
    t->moved_at = back ? 0 : now; /* a button pressed twice in a row is two presses */
    return !back;
}

orders trigger_step(trigger *t, const switches *s, bool wanted, uint64_t now) {
    orders o = { 0 };
    if (!wanted) {
        const trigger afresh = { .pulls = t->pulls, .swaps = t->swaps };
        *t = afresh;
        return o;
    }
    if (s->there) {
        t->seen = true;
        t->seen_at = now;
        if (!t->down && s->trigger >= TRIGGER_ON) t->pulls++;
        t->down = t->down ? s->trigger > -TRIGGER_ON : s->trigger >= TRIGGER_ON;
        o.own_weapon = s->two;
        o.swap = s->two && moved(t, s->guns, now);
        t->swaps += o.swap;
    } else {
        t->down = false; /* not to be seen: let go of */
        o.own_weapon = t->placed;
    }
    if (t->seen && now - t->seen_at >= TRIGGER_GONE_US) {
        const trigger afresh = { .pulls = t->pulls, .swaps = t->swaps };
        *t = afresh;
        o.own_weapon = false;
    }
    o.by_hand = t->seen;
    o.pulled = t->down;
    return o;
}
