// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the list of flight data at the start (check.h). */
#include <assert.h>
#include <stdio.h>
#include "check.h"

#define STEP 33333u
#define TILT (CHECK_ASK_TILT)
#define ALL  (CHECK_OSD | CHECK_TILT | CHECK_HEADING)

static uint64_t now = 7000000;
/* how long the list is shown within the next `us`, and after how long first */
static uint64_t shown(checklist *c, unsigned there, unsigned asked, uint64_t us, uint64_t *first,
                      unsigned *what) {
    uint64_t sum = 0;
    *first = 0;
    for (const uint64_t since = now; now < since + us; now += STEP) {
        const unsigned r = check_step(c, there, asked, now);
        if (!r) continue;
        assert(r & CHECK_SHOWN);
        if (!sum) *first = now - since;
        *what = r;
        sum += STEP;
    }
    return sum;
}

static int near(uint64_t a, uint64_t b) { return a + 2 * STEP > b && b + 2 * STEP > a; }

int main(void) {
    uint64_t first;
    unsigned what = 0;
    /* everything there: said at once and briefly */
    checklist c = { 0 };
    assert(near(shown(&c, ALL, TILT, 20000000, &first, &what), CHECK_GOOD_US) && first == 0);
    assert(check_good(what) && (what & ALL) == ALL && !(what & CHECK_ASK_SWITCHES));
    assert(shown(&c, 0, TILT, 20000000, &first, &what) == 0); /* and not again, whatever comes */
    /* after the video was lost it is */
    check_again(&c);
    assert(near(shown(&c, ALL, TILT, 20000000, &first, &what), CHECK_GOOD_US));
    /* something missing: a while later, and longer */
    for (int i = 0; i < 4; i++) {
        static const unsigned THERE[] = { 0, CHECK_OSD, CHECK_OSD | CHECK_TILT, CHECK_OSD | CHECK_HEADING };
        check_again(&c);
        assert(near(shown(&c, THERE[i], TILT, 20000000, &first, &what), CHECK_BAD_US));
        assert(near(first, CHECK_LOOK_US) && !check_good(what) && (what & ALL) == THERE[i]);
    }
    /* it comes in pieces, and a piece that was there once counts */
    check_again(&c);
    assert(!shown(&c, CHECK_OSD | CHECK_TILT, TILT, 500000, &first, &what));
    assert(!shown(&c, 0, TILT, 500000, &first, &what));
    assert(shown(&c, CHECK_OSD | CHECK_HEADING, TILT, 9000000, &first, &what) && !first && check_good(what));
    /* the switches only if they are asked for; nothing asked for, nothing said */
    check_again(&c);
    assert(near(shown(&c, ALL, TILT | CHECK_ASK_SWITCHES, 20000000, &first, &what), CHECK_BAD_US));
    check_again(&c);
    assert(near(shown(&c, CHECK_OSD | CHECK_SWITCHES, CHECK_ASK_SWITCHES, 20000000, &first, &what),
                CHECK_GOOD_US));
    check_again(&c);
    assert(!shown(&c, 0, 0, 20000000, &first, &what));
    /* a setting changed meanwhile: looked at anew */
    assert(shown(&c, ALL, TILT, 20000000, &first, &what));
    assert(near(shown(&c, ALL, TILT | CHECK_ASK_SWITCHES, 20000000, &first, &what), CHECK_BAD_US));
    puts("check: what is there, what is missing, when it is said ok");
    return 0;
}
