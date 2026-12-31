// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * What the part of the mod inside the goggles' UI (ui/osd_tap.c) tells the game about the drone's
 * attitude and two switches of the radio: one datagram at a time to a socket that has a name but no
 * file, so that nothing stays behind and the goggles' flash is left alone. Both sides are always of
 * the same version. Any program can send to such a name, so the game looks at who it was
 * (tilt_trusts) and whether the numbers can be (tilt_sane).
 */
#ifndef FPV_INVADERS_TILT_NOTE_H
#define FPV_INVADERS_TILT_NOTE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>

#define TILT_MAGIC      0x32544C54u
#define TILT_SWITCH_MAX 1250 /* a switch goes from about -1000 to 1000, with some radios a little beyond */
enum { TILT_PITCH = 1, TILT_ROLL = 2, TILT_HEADING = 4, TILT_TRIGGER = 8, TILT_GUNS = 16 };

typedef struct {
    uint32_t magic;
    uint32_t has;          /* TILT_*: which of them the OSD shows */
    int32_t pitch, roll;   /* tenths of a degree as Betaflight writes them: nose down, right side down > 0 */
    int32_t heading;       /* degrees, clockwise from north or from where it was switched on */
    int32_t trigger, guns; /* the two switches, -1000 .. 1000; TILT_GUNS: the second is one of its own */
    uint32_t messages;     /* OSD messages so far */
    uint64_t at;           /* of the last of them, us of the monotonic clock */
} tilt_note;

/* Whether a note is one, made at `now` or before, with numbers that can be. */
static inline bool tilt_sane(const tilt_note *n, uint64_t now) {
    return n->magic == TILT_MAGIC && n->has < 2 * TILT_GUNS && n->at <= now && n->pitch >= -1800 &&
           n->pitch <= 1800 && n->roll >= -1800 && n->roll <= 1800 && n->heading >= 0 && n->heading < 360 &&
           n->trigger >= -TILT_SWITCH_MAX && n->trigger <= TILT_SWITCH_MAX && n->guns >= -TILT_SWITCH_MAX &&
           n->guns <= TILT_SWITCH_MAX;
}

/* Android: programs of the system have user ids below 2000, the shell 2000, apps 10000 and more. The
 * goggles' UI belongs to the system. own: the game's. */
static inline bool tilt_trusts(uid_t sender, uid_t own) { return sender < 2000 || sender == own; }

/* the socket's address, and its length for bind and sendto */
static inline socklen_t tilt_address(struct sockaddr_un *a) {
    static const char NAME[] = "blunaa_fpv_invaders.tilt";
    memset(a, 0, sizeof *a);
    a->sun_family = AF_UNIX;
    memcpy(a->sun_path + 1, NAME, sizeof NAME - 1); /* sun_path[0] 0: a name without a file */
    return (socklen_t)(offsetof(struct sockaddr_un, sun_path) + sizeof NAME);
}
#endif
