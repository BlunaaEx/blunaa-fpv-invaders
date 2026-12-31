// SPDX-License-Identifier: AGPL-3.0-or-later
/* See tilt.h. */
#include "tilt.h"
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include "bridge.h"
#include "tilt_note.h"

#define TENTH .00174532925f /* of a degree, in rad */

static int sock = -1;
static bool tried;
static tilt_note newest;
static unsigned notes, counted;

void tilt_listen(bool on) {
    if (!on) {
        if (sock >= 0) close(sock);
        sock = -1;
        tried = false;
        memset(&newest, 0, sizeof newest);
        return;
    }
    if (tried) return;
    tried = true;
    sock = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    struct sockaddr_un a;
    const socklen_t len = tilt_address(&a);
    if (sock >= 0 && bind(sock, (struct sockaddr *)&a, len) == 0) return;
    vlog("tilt: no readings, error: %s", strerror(errno));
    if (sock >= 0) close(sock);
    sock = -1;
}

bool tilt_latest(attitude *a) {
    tilt_note n;
    while (sock >= 0 && recv(sock, &n, sizeof n, MSG_DONTWAIT) == (ssize_t)sizeof n) {
        if (n.magic != TILT_MAGIC) continue;
        newest = n;
        notes++;
    }
    memset(a, 0, sizeof *a);
    if (!newest.magic) return false;
    a->valid = (newest.has & (TILT_PITCH | TILT_ROLL)) == (TILT_PITCH | TILT_ROLL);
    a->turned = a->valid && (newest.has & TILT_HEADING);
    a->pitch = -(float)newest.pitch * TENTH; /* Betaflight counts nose down */
    a->roll = (float)newest.roll * TENTH;
    a->heading = (float)newest.heading * 10 * TENTH;
    a->at = newest.at;
    return true;
}

tilt_counts_t tilt_counts(void) {
    const tilt_counts_t c = { sock >= 0, notes, newest.messages - counted, newest.has };
    notes = 0;
    counted = newest.messages;
    return c;
}
