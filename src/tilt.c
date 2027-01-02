// SPDX-License-Identifier: AGPL-3.0-or-later
/* See tilt.h. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* who sent a datagram: struct ucred */
#endif
#include "tilt.h"
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include "bridge.h"
#include "tilt_note.h"

#define TENTH   .00174532925f /* of a degree, in rad */
#define AT_ONCE 32            /* so many notes are taken at a time, whoever sends more */

static int sock = -1;
static bool tried;
static tilt_note newest;
static unsigned notes, counted, refused;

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
    const int yes = 1; /* the kernel says with each note who sent it */
    if (sock >= 0 && setsockopt(sock, SOL_SOCKET, SO_PASSCRED, &yes, sizeof yes) == 0 &&
        bind(sock, (struct sockaddr *)&a, len) == 0)
        return;
    vlog("tilt: no readings, error: %s", strerror(errno));
    if (sock >= 0) close(sock);
    sock = -1;
}

/* One datagram. 1 a note to be believed, 0 something else, -1 there is none. */
static int take(tilt_note *n) {
    union {
        struct cmsghdr first;
        char room[CMSG_SPACE(sizeof(struct ucred))];
    } extra;
    struct iovec part = { n, sizeof *n };
    struct msghdr m = {
        .msg_iov = &part, .msg_iovlen = 1, .msg_control = &extra, .msg_controllen = sizeof extra
    };
    const ssize_t got = recvmsg(sock, &m, MSG_DONTWAIT);
    if (got < 0) return -1;
    if (got != (ssize_t)sizeof *n || (m.msg_flags & MSG_TRUNC)) return 0;
    for (const struct cmsghdr *c = CMSG_FIRSTHDR(&m); c; c = CMSG_NXTHDR(&m, (struct cmsghdr *)c)) {
        if (c->cmsg_level != SOL_SOCKET || c->cmsg_type != SCM_CREDENTIALS) continue;
        struct ucred who;
        memcpy(&who, CMSG_DATA(c), sizeof who);
        return tilt_trusts(who.uid, getuid()) && tilt_sane(n, now_us());
    }
    return 0;
}

static void take_all(void) {
    for (int i = 0; sock >= 0 && i < AT_ONCE; i++) {
        tilt_note n;
        const int got = take(&n);
        if (got < 0) return;
        if (!got) {
            refused++;
            continue;
        }
        newest = n;
        notes++;
    }
}

void tilt_switches(switches *s) {
    take_all();
    const bool there = newest.magic && (newest.has & TILT_TRIGGER) && now_us() - newest.at < SWITCHES_OLD_US;
    *s = (switches){ .there = there,
                     .two = there && (newest.has & TILT_GUNS),
                     .trigger = there ? newest.trigger : 0,
                     .guns = there ? newest.guns : 0 };
}

bool tilt_latest(attitude *a) {
    take_all();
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

bool tilt_there(unsigned *has) {
    take_all();
    const bool there = newest.magic && now_us() - newest.at < SWITCHES_OLD_US;
    *has = there ? newest.has : 0;
    return there;
}

tilt_counts_t tilt_counts(void) {
    const tilt_counts_t c = { sock >= 0, notes, newest.messages - counted, newest.has, refused };
    notes = refused = 0;
    counted = newest.messages;
    return c;
}
