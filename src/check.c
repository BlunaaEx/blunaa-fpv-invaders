// SPDX-License-Identifier: AGPL-3.0-or-later
/* See check.h. */
#include "check.h"
#include <string.h>

void check_again(checklist *c) { memset(c, 0, sizeof *c); }

bool check_good(unsigned result) {
    unsigned want = 0;
    if (result & CHECK_ASK_TILT) want |= CHECK_OSD | CHECK_TILT | CHECK_HEADING;
    if (result & CHECK_ASK_SWITCHES) want |= CHECK_OSD | CHECK_SWITCHES;
    return (result & want) == want;
}

unsigned check_step(checklist *c, unsigned there, unsigned asked, uint64_t now) {
    if (!c->since || asked != c->asked) { /* at the start, or a setting was changed */
        check_again(c);
        c->since = now;
        c->asked = asked;
    }
    if (!asked || c->done) return 0;
    c->seen |= there;
    if (!c->told) {
        c->result = c->seen | asked | CHECK_SHOWN;
        if (!check_good(c->result) && now - c->since < CHECK_LOOK_US) return 0;
        c->told = now;
    }
    if (now - c->told >= (check_good(c->result) ? CHECK_GOOD_US : CHECK_BAD_US)) {
        c->done = true;
        return 0;
    }
    return c->result;
}
