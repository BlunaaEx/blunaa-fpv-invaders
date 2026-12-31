// SPDX-License-Identifier: AGPL-3.0-or-later
/* See source.h. */
#include "source.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "core.h"
#include "panel.h"
#include "thread.h"

#define NAP_US    3000u   /* between two looks for a new picture, once it is due */
#define EARLY_US  4000u   /* it is looked for so long before */
#define LONGEST   50000u  /* pictures come at least this often */
#define IDLE_US   500000u /* no new one for so long: looked for less often */
#define PAIRS     40      /* so many pictures found on both sides are enough */
#define BETTER_US 2000    /* the display has to be earlier by this to be worth it */
#define FAILS     3       /* so often in vain: not again in this run */
#define ENOUGH    100     /* pictures after which it was not in vain */

#ifndef SOURCE_TEST_TIMES   /* shorter in the test */
#define GIVE_UP   20000000u /* measuring takes no longer than this */
#define SILENT_US 3000000u  /* nothing new on the display for so long: the service is asked again */
#endif

/* ---- new pictures on the display ----------------------------------------------------------------- */

/* Finds the moments at which the display goes over to another picture, with few looks. */
typedef struct {
    uint64_t address, turned, every; /* the last picture: where, since when; time between two */
} flips;

/* Waits for the next new picture until `end`. */
static bool flip_wait(flips *f, panel_video *v, uint64_t end) {
    while (!stopping()) {
        const uint64_t before = now_us();
        if (panel_look(v) && v->y != f->address) {
            const uint64_t since = before - f->turned;
            f->every = f->address && since < LONGEST ? since : 0;
            f->address = v->y;
            f->turned = before;
            return true;
        }
        const uint64_t now = now_us();
        if (now >= end) return false;
        const uint64_t due = f->turned + f->every;
        uint64_t nap = NAP_US;
        if (f->every && due > now + EARLY_US + NAP_US)
            nap = due - EARLY_US - now;
        else if (now - f->turned > IDLE_US)
            nap = 5 * NAP_US;
        usleep((useconds_t)(nap < end - now ? nap : end - now));
    }
    return false;
}

/* ---- measuring ----------------------------------------------------------------------------------- */

#define KEPT 12
typedef struct {
    uint64_t at;
    panel_sign sign;
    bool used;
} noted;

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; /* for all below */
static source_state state;
static noted on_display[KEPT], from_service[KEPT];
static unsigned displays, services;
static int late[PAIRS];

/* only on the thread that takes the pictures */
static pthread_t thread;
static bool measuring, finish; /* finish: atomic, for both */
static bool measured_once;

static void note(noted *list, unsigned *n, uint64_t at, const panel_sign *s) {
    noted *e = &list[(*n)++ % KEPT];
    e->at = at;
    e->sign = *s;
    e->used = true;
}

/* A picture of the service is settled 100 ms after it came: by then the display has shown it. It counts if it
 * is the very picture (nothing changed on the way), and no other one of the display is nearly the same. */
static void settle(uint64_t now) {
    for (int i = 0; i < KEPT && state.pairs < PAIRS; i++) {
        noted *s = &from_service[i];
        if (!s->used || now - s->at < 100000u) continue;
        s->used = false;
        unsigned best = 0, second = 0;
        int which = -1;
        for (int k = 0; k < KEPT; k++) {
            if (!on_display[k].used) continue;
            const unsigned apart = panel_sign_apart(&s->sign, &on_display[k].sign);
            if (which < 0 || apart < best) {
                second = which < 0 ? apart + 1000 : best;
                best = apart;
                which = k;
            } else if (apart < second)
                second = apart;
        }
        const unsigned pixels = PANEL_SIGN_W * PANEL_SIGN_H;
        if (which < 0 || best > pixels / 2 || second < best + pixels / 4) continue;
        late[state.pairs++] = (int)((int64_t)s->at - (int64_t)on_display[which].at);
    }
}

static int by_size(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }

static void *measure(void *arg) {
    (void)arg;
    thread_name("display");
    flips f = { 0 };
    const uint64_t since = now_us();
    bool enough = false;
    while (!enough && !stopping() && !__atomic_load_n(&finish, __ATOMIC_ACQUIRE) &&
           now_us() - since < GIVE_UP) {
        panel_video v;
        panel_sign s;
        const bool turned = flip_wait(&f, &v, now_us() + 50000u) && panel_sign_of(&v, SOURCE_SCALE, &s);
        pthread_mutex_lock(&mu);
        if (turned) note(on_display, &displays, f.turned, &s);
        settle(now_us());
        enough = state.pairs == PAIRS;
        pthread_mutex_unlock(&mu);
        core_step(); /* late in noticing a change would be a wrong result */
    }
    core_leave();
    pthread_mutex_lock(&mu);
    if (enough) {
        qsort(late, PAIRS, sizeof *late, by_size);
        const int quarter = PAIRS / 4;
        state.late_us = late[2 * quarter];
        state.measured = true;
        vlog("source: the service hands a picture over %.1f ms after the display begins to show it (half of "
             "%d between %.1f and %.1f)",
             state.late_us / 1000.0, PAIRS, late[quarter] / 1000.0, late[3 * quarter] / 1000.0);
    } else if (!stopping() && !__atomic_load_n(&finish, __ATOMIC_ACQUIRE))
        vlog("source: which of the two is earlier could not be measured: %u pictures of the display, %u of "
             "the service, %u found on both sides",
             displays, services, state.pairs);
    pthread_mutex_unlock(&mu);
    __atomic_store_n(&finish, true, __ATOMIC_RELEASE);
    return NULL;
}

static void measure_begin(void) {
    pthread_mutex_lock(&mu);
    memset(on_display, 0, sizeof on_display);
    memset(from_service, 0, sizeof from_service);
    displays = services = state.pairs = 0;
    state.measured = false;
    pthread_mutex_unlock(&mu);
    __atomic_store_n(&finish, false, __ATOMIC_RELEASE);
    measuring = pthread_create(&thread, NULL, measure, NULL) == 0;
    measured_once = true;
}

static void measure_end(void) {
    if (!measuring) return;
    __atomic_store_n(&finish, true, __ATOMIC_RELEASE);
    pthread_join(thread, NULL);
    measuring = false;
}

/* ---- the two sources ------------------------------------------------------------------------------ */

static bool opened, tried; /* the display's memory: it is open; it has been tried */
static bool on_panel;
static flips turns;
static uint64_t slot;      /* no picture is taken before this */
static uint64_t silent_at; /* the display has shown nothing new since then; 0: it does */
static unsigned taken;     /* pictures from the display since the last change to it */
static int fails;

static bool panel_ready(void) {
    if (tried) return opened;
    tried = true;
    char why[sizeof state.trouble];
    opened = panel_open(why, sizeof why);
    if (opened) return true;
    vlog("source: the display's picture is not to be had: %s", why);
    pthread_mutex_lock(&mu);
    snprintf(state.trouble, sizeof state.trouble, "%s", why);
    pthread_mutex_unlock(&mu);
    return false;
}

static void changed(bool to_display, const char *because) {
    on_panel = to_display;
    pthread_mutex_lock(&mu);
    state.display = to_display;
    state.switches++;
    pthread_mutex_unlock(&mu);
    vlog("source: pictures from %s: %s", to_display ? "the display" : "the media service", because);
}

static void to_display(const char *because) {
    measure_end();
    drone_close(); /* it would copy every picture for nobody */
    memset(&turns, 0, sizeof turns);
    slot = silent_at = 0;
    taken = 0;
    changed(true, because);
}

/* false: the service has no pictures either; it stays as it is */
static bool to_service(const char *because) {
    char why[200];
    if (drone_open(SOURCE_SCALE, SOURCE_FPS, why, sizeof why) != 0) return false;
    if (taken < ENOUGH) fails++;
    measured_once = false; /* the video may be another one now */
    changed(false, because);
    return true;
}

static int next_from_display(dframe_t *out, int ms, int64_t *shown) {
    const uint64_t end = now_us() + (uint64_t)ms * 1000u, period = 1000000u / SOURCE_FPS;
    panel_video v;
    while (flip_wait(&turns, &v, end)) {
        silent_at = 0;
        /* the rate is an average, as in drone.c: a late picture does not move the next slot */
        if (turns.turned < slot) continue;
        slot = slot + period > turns.turned ? slot + period : turns.turned + period;
        if (!panel_copy(&v, SOURCE_SCALE, out)) continue;
        out->pts_us = turns.turned;
        *shown = (int64_t)turns.turned;
        taken++;
        return 1;
    }
    if (!silent_at) silent_at = now_us();
    return 0;
}

static int next_from_service(dframe_t *out, int ms, int64_t *shown) {
    const int kind = drone_next(out, ms);
    if (kind != 1) return kind;
    if (measuring) {
        panel_sign s;
        panel_sign_frame(out, &s);
        pthread_mutex_lock(&mu);
        note(from_service, &services, out->pts_us, &s);
        pthread_mutex_unlock(&mu);
    }
    const source_state now = source_report();
    *shown = (int64_t)out->pts_us - (now.measured ? now.late_us : 0);
    return 1;
}

int source_next(dframe_t *out, int ms, int want, int64_t *shown) {
    if (on_panel) {
        if (want == SOURCE_SERVICE)
            (void)to_service("the setting");
        else if (silent_at && now_us() - silent_at >= SILENT_US &&
                 !to_service("the display shows nothing new"))
            silent_at = now_us();
    } else if (fails < FAILS) {
        if (measuring && __atomic_load_n(&finish, __ATOMIC_ACQUIRE)) {
            measure_end();
            const source_state now = source_report();
            if (want == SOURCE_AUTO && now.measured && now.late_us >= BETTER_US)
                to_display("it has them earlier");
        }
        if (!on_panel && want == SOURCE_DISPLAY && panel_ready())
            to_display("the setting");
        else if (!on_panel && !measuring && !measured_once && panel_ready())
            measure_begin();
    }
    return on_panel ? next_from_display(out, ms, shown) : next_from_service(out, ms, shown);
}

void source_stop(void) {
    measure_end();
    panel_close();
    opened = tried = false;
}

source_state source_report(void) {
    pthread_mutex_lock(&mu);
    const source_state s = state;
    pthread_mutex_unlock(&mu);
    return s;
}
