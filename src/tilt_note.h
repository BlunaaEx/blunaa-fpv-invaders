// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * What the part of the mod inside the goggles' UI (ui/osd_tap.c) tells the game about the drone's
 * attitude: one datagram at a time to a socket that has a name but no file, so that nothing stays
 * behind and the goggles' flash is left alone. Both sides are always of the same version.
 */
#ifndef FPV_INVADERS_TILT_NOTE_H
#define FPV_INVADERS_TILT_NOTE_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>

#define TILT_MAGIC 0x31544C54u
enum { TILT_PITCH = 1, TILT_ROLL = 2, TILT_HEADING = 4 };

typedef struct {
    uint32_t magic;
    uint32_t has;        /* TILT_*: which of them the OSD shows */
    int32_t pitch, roll; /* tenths of a degree as Betaflight writes them: nose down, right side down > 0 */
    int32_t heading;     /* degrees, clockwise from north or from where it was switched on */
    uint32_t messages;   /* OSD messages so far */
    uint64_t at;         /* of the last of them, us of the monotonic clock */
} tilt_note;

/* the socket's address, and its length for bind and sendto */
static inline socklen_t tilt_address(struct sockaddr_un *a) {
    static const char NAME[] = "blunaa_fpv_invaders.tilt";
    memset(a, 0, sizeof *a);
    a->sun_family = AF_UNIX;
    memcpy(a->sun_path + 1, NAME, sizeof NAME - 1); /* sun_path[0] 0: a name without a file */
    return (socklen_t)(offsetof(struct sockaddr_un, sun_path) + sizeof NAME);
}
#endif
