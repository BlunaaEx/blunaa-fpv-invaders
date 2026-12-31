// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The part of the mod that runs inside the goggles' UI (dji_glasses), as small as it can be. The UI
 * hands every OSD message of the flight controller to a function called DisplayPortProcess. This
 * library is loaded before the one that has it, so the message comes by here first: pitch, roll and
 * two switches are noted (osd_grid.c) and sent to the game, and DJI's function gets the message as it was.
 *
 * Nothing is changed, nothing waits, no memory is asked for. If the game does not run, the note
 * goes nowhere and the next one is tried a second later.
 *
 * After the HUD mod of evan-zubov (github.com/evan-zubov/tinkerglass-mod-hud, AGPL-3.0-or-later,
 * itself from tinkerglass's Pitch Ladder, (c) 2026 Zuim and contributors): that the numbers can be
 * had there, the message's layout and the way into the function.
 */
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include "osd_tap.h"
#include "tg.h"

TG_MOD("blunaa_fpv_invaders");
#define PUBLIC __attribute__((visibility("default")))

/* DJI's message: 20 bytes about it, then `len` bytes from the flight controller */
typedef struct {
    uint8_t head[16];
    uint32_t len;
    uint8_t data[];
} message;
#define LONGEST 512 /* more is not an OSD message as we know it */

#define EVERY_US 80000u   /* a note at least this often while there are messages */
#define AGAIN_US 1000000u /* nobody listens: try again after this long */

typedef int (*process_fn)(void *, message *, void *);
static process_fn dji;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static osd_grid grid;
static int sock = -1;
static tilt_note sent;
static uint64_t quiet_until;

static uint64_t clock_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

/* with mu held */
static void tell(uint64_t now) {
    const tilt_note *n = &grid.note;
    if (now < quiet_until) return;
    if (n->has == sent.has && n->pitch == sent.pitch && n->roll == sent.roll && n->heading == sent.heading &&
        n->trigger == sent.trigger && n->guns == sent.guns && now - sent.at < EVERY_US)
        return;
    if (sock < 0) sock = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    struct sockaddr_un to;
    const socklen_t len = tilt_address(&to);
    if (sock < 0 || sendto(sock, n, sizeof *n, MSG_DONTWAIT | MSG_NOSIGNAL, (struct sockaddr *)&to, len) < 0)
        quiet_until = errno == EAGAIN ? now + EVERY_US : now + AGAIN_US;
    sent = *n;
}

static void look(const message *m) {
    if (!m || !m->len || m->len > LONGEST) return;
    if (pthread_mutex_trylock(&mu) != 0) return; /* never make the UI wait */
    const int before = errno;
    const uint64_t now = clock_now();
    if (osd_feed(&grid, m->data, m->len, now)) tell(now);
    errno = before;
    pthread_mutex_unlock(&mu);
}

PUBLIC int DisplayPortProcess(void *client, message *m, void *user);
PUBLIC int DisplayPortProcess(void *client, message *m, void *user) {
    look(m);
    process_fn next = __atomic_load_n(&dji, __ATOMIC_RELAXED);
    if (!next) { /* found when first needed: the libraries are not all there at the start */
        next = (process_fn)dlsym(RTLD_NEXT, "DisplayPortProcess");
        __atomic_store_n(&dji, next, __ATOMIC_RELAXED);
    }
    return next ? next(client, m, user) : 0;
}

PUBLIC int tg_mod_init(const tg_host *host) {
    TG_LOG(host, TG_INFO, "listens for pitch, roll and two switches in the flight controller's OSD");
    return 0;
}
