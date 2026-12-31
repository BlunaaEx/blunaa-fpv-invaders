// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the radio's switches as orders for the game (trigger.h). */
#include <assert.h>
#include <stdio.h>
#include "trigger.h"

static uint64_t now = 1000000;
static orders step(trigger *t, int trig, int guns, bool two) {
    const switches s = { .there = true, .two = two, .trigger = trig, .guns = guns };
    return trigger_step(t, &s, true, now += 33000);
}
static orders none(trigger *t, uint64_t us) {
    const switches s = { 0 };
    return trigger_step(t, &s, true, now += us);
}

static void test_pull(void) {
    trigger t = { 0 };
    orders o = none(&t, 1000);
    assert(!o.by_hand && !o.pulled); /* nothing in the OSD: the game shoots by itself */
    o = step(&t, -1000, -1000, false);
    assert(o.by_hand && !o.pulled && !o.own_weapon && !o.swap);
    assert(!step(&t, 299, 299, false).pulled && step(&t, 300, 300, false).pulled);
    assert(step(&t, 0, 0, false).pulled && step(&t, -299, -299, false).pulled); /* it does not flicker */
    assert(!step(&t, -300, -300, false).pulled && t.pulls == 1);
    /* gone for a moment: let go of; for longer: automatic again */
    assert(step(&t, 1000, 1000, false).pulled);
    o = none(&t, 100000);
    assert(o.by_hand && !o.pulled);
    assert(step(&t, 1000, 1000, false).pulled && t.pulls == 3);
    o = none(&t, TRIGGER_GONE_US);
    assert(!o.by_hand && !o.pulled && !none(&t, 1000).by_hand);
    assert(step(&t, -1000, 0, false).by_hand);
    /* the setting is off: nothing of it */
    const switches s = { .there = true, .two = true, .trigger = 1000, .guns = 1000 };
    o = trigger_step(&t, &s, false, now);
    assert(!o.by_hand && !o.pulled && !o.own_weapon && !o.swap && t.pulls == 3 && !t.seen);
}

static void test_weapon(void) {
    trigger t = { 0 };
    orders o = step(&t, -1000, 0, true);
    assert(o.own_weapon && !o.swap); /* wherever it is at the start */
    for (int i = 0; i < 40; i++) assert(!step(&t, -1000, i % 3, true).swap);
    /* a switch with three places: each move once */
    assert(step(&t, -1000, 1000, true).swap && !step(&t, -1000, 1000, true).swap);
    now += TRIGGER_BACK_US;
    assert(step(&t, -1000, 0, true).swap);
    now += TRIGGER_BACK_US;
    assert(step(&t, -1000, -1000, true).swap && t.swaps == 3);
    now += TRIGGER_BACK_US;
    /* a button: pressing counts, letting go soon does not, and two quick presses are two */
    for (int i = 0; i < 3; i++) {
        assert(step(&t, -1000, 1000, true).swap);
        assert(!step(&t, -1000, -1000, true).swap);
    }
    assert(t.swaps == 6);
    /* held for long, then let go: that looks like a switch */
    assert(step(&t, -1000, 1000, true).swap);
    now += TRIGGER_BACK_US;
    assert(step(&t, -1000, -1000, true).swap);
    /* a dial turned slowly: once in a while */
    now += TRIGGER_BACK_US;
    const unsigned before = t.swaps;
    for (int v = -1000; v <= 1000; v += 20, now += 20000) step(&t, -1000, v, true);
    assert(t.swaps - before == 5);
    /* missing for a moment: still his weapon, and coming back is no move */
    o = none(&t, 100000);
    assert(o.by_hand && o.own_weapon && !o.swap);
    assert(!step(&t, -1000, 1000, true).swap);
    assert(!none(&t, TRIGGER_GONE_US).own_weapon);
}

int main(void) {
    test_pull();
    test_weapon();
    puts("trigger: pulled, let go, gone, weapon by switch, button and dial ok");
    return 0;
}
