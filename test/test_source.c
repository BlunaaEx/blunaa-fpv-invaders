// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host test: where the pictures are taken from (source.h). A display goes over to a new picture 50 times a
 * second, and a media service hands over some of the same pictures, earlier or later. In real time.
 */
#define SOURCE_TEST_TIMES
#define GIVE_UP   2400000u
#define SILENT_US 400000u
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "source.c"

#define EVERY 20000u /* us */

static char logged[4000];
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    const size_t n = strlen(logged);
    vsnprintf(logged + n, sizeof logged - n, fmt, a);
    va_end(a);
}
uint64_t now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}
int stopping(void) { return 0; }
void core_step(void) {}
void core_leave(void) {}

/* the world; read by both threads, changed only while nothing is measured or by atomics */
static uint64_t start;
static int lag;                  /* the service is later than the display by this, us */
static int no_memory, dark;      /* the display cannot be read; it shows nothing new (atomic) */
static int same;                 /* all pictures look the same */
static int subscribed, no_video; /* the service: open; opening fails */
static int opens, closes;
static unsigned last; /* picture the service handed over */

static unsigned shown_now(void) { return (unsigned)((now_us() - start) / EVERY); }
static void sign_for(unsigned n, panel_sign *s) {
    for (int i = 0; i < PANEL_SIGN_W * PANEL_SIGN_H; i++)
        s->px[i / PANEL_SIGN_W][i % PANEL_SIGN_W] =
            (uint8_t)(same ? 9 : (n * 37 + (unsigned)i * (n % 7 + 1)));
}
bool panel_open(char *why, size_t n) {
    snprintf(why, n, "%s", no_memory ? "/dev/mem: Permission denied" : "");
    return !no_memory;
}
void panel_close(void) {}
bool panel_look(panel_video *v) {
    static unsigned frozen;
    if (!__atomic_load_n(&dark, __ATOMIC_ACQUIRE)) frozen = shown_now();
    v->uv = frozen;
    v->y = 0x1000000u * (1 + frozen % 5);
    return true;
}
bool panel_sign_of(const panel_video *v, int scale, panel_sign *s) {
    assert(scale == 2);
    sign_for((unsigned)v->uv, s);
    return true;
}
void panel_sign_frame(const dframe_t *f, panel_sign *s) {
    unsigned n;
    memcpy(&n, f->data, sizeof n);
    sign_for(n, s);
}
unsigned panel_sign_apart(const panel_sign *a, const panel_sign *b) {
    unsigned sum = 0;
    for (int i = 0; i < PANEL_SIGN_W * PANEL_SIGN_H; i++)
        sum += (unsigned)abs((&a->px[0][0])[i] - (&b->px[0][0])[i]);
    return sum;
}
static bool hand_over(dframe_t *out, unsigned n) {
    out->data = malloc(sizeof n);
    memcpy(out->data, &n, sizeof n);
    return true;
}
bool panel_copy(const panel_video *v, int scale, dframe_t *out) {
    assert(scale == 2);
    return hand_over(out, (unsigned)v->uv);
}
int drone_open(int scale, int fps, char *why, size_t n) {
    assert(scale == 2 && fps == 30);
    opens++;
    snprintf(why, n, "no video");
    if (no_video) return -1;
    subscribed = 1;
    return 0;
}
void drone_close(void) {
    closes += subscribed;
    subscribed = 0;
}
int drone_next(dframe_t *out, int ms) {
    assert(subscribed);
    unsigned n = shown_now() + 2;
    if (n < last + 2) n = last + 2; /* every other one */
    last = n;
    const uint64_t due = start + n * (uint64_t)EVERY + (uint64_t)(int64_t)lag, now = now_us();
    if (due > now) usleep((useconds_t)(due - now));
    (void)ms;
    out->pts_us = now_us();
    return hand_over(out, n);
}

static void begin(int lag_us) {
    source_stop();
    memset(&state, 0, sizeof state);
    on_panel = measured_once = false;
    fails = 0;
    silent_at = slot = 0;
    taken = 0;
    lag = lag_us;
    no_memory = same = no_video = 0;
    __atomic_store_n(&dark, 0, __ATOMIC_RELEASE);
    subscribed = 1;
    *logged = 0;
    start = now_us() - 1000000u;
    last = 0;
}

/* takes pictures for a while; returns how many, and in *worst how far *shown was off, us */
static int take(int want, unsigned us, int64_t *worst) {
    const uint64_t end = now_us() + us;
    int n = 0;
    *worst = 0;
    while (now_us() < end) {
        dframe_t f;
        int64_t shown;
        if (source_next(&f, 100, want, &shown) != 1) continue;
        n++;
        unsigned which;
        memcpy(&which, f.data, sizeof which);
        free(f.data);
        const int64_t off = llabs(shown - (int64_t)(start + which * (uint64_t)EVERY));
        if (off > *worst) *worst = off;
    }
    return n;
}

/* the service is late: after the measurement the game goes over to the display */
static void test_late(void) {
    begin(15000);
    int64_t worst;
    int n = take(SOURCE_AUTO, 2600000, &worst);
    source_state s = source_report();
    assert(s.late_us > 9000 && s.late_us < 18000); /* a change is noticed up to 3 ms late, more when busy */
    assert(!subscribed && strstr(logged, "it has them earlier"));
    /* 30 a second on average, and it is known when each was first on the screen */
    n = take(SOURCE_AUTO, 2000000, &worst);
    assert(n >= 48 && n <= 62 && worst < 15000);
    /* the setting is changed */
    take(SOURCE_SERVICE, 300000, &worst);
    assert(!source_report().display && subscribed);
}

/* the service is early: it stays, and by how much is known */
static void test_early(void) {
    begin(-12000);
    int64_t worst;
    take(SOURCE_AUTO, 2600000, &worst);
    const source_state s = source_report();
    assert(s.measured && !s.display && !s.switches && s.late_us < -9000 && s.late_us > -18000);
    take(SOURCE_AUTO, 500000, &worst);
    assert(worst < 15000 && subscribed);
}

/* it cannot be measured: everything stays as it was */
static void test_unknown(void) {
    int64_t worst;
    begin(15000);
    same = 1;
    take(SOURCE_AUTO, 2900000, &worst);
    source_state s = source_report();
    assert(!s.measured && !s.display && !s.pairs && strstr(logged, "could not be measured"));
    begin(15000);
    no_memory = 1;
    assert(take(SOURCE_AUTO, 300000, &worst) > 5);
    s = source_report();
    assert(!s.display && !strcmp(s.trouble, "/dev/mem: Permission denied"));
    assert(take(SOURCE_DISPLAY, 300000, &worst) > 5 && !source_report().display); /* nor by the setting */
    begin(15000);
    source_stop(); /* and in the middle of measuring it can be ended */
    dframe_t f;
    int64_t shown;
    assert(source_next(&f, 100, SOURCE_AUTO, &shown) == 1 && measuring);
    free(f.data);
    source_stop();
    assert(!measuring);
}

/* the display shows nothing new: the service is asked again, but not without end */
static void test_dark(void) {
    int64_t worst;
    begin(0);
    take(SOURCE_DISPLAY, 300000, &worst);
    assert(source_report().display && !subscribed);
    __atomic_store_n(&dark, 1, __ATOMIC_RELEASE);
    no_video = 1; /* the drone is off: the service has none either, and that is no pity for the display */
    opens = 0;
    assert(take(SOURCE_DISPLAY, 1500000, &worst) == 0 && opens >= 2 && source_report().display);
    __atomic_store_n(&dark, 0, __ATOMIC_RELEASE);
    assert(take(SOURCE_DISPLAY, 300000, &worst) > 5); /* it is back */
    __atomic_store_n(&dark, 1, __ATOMIC_RELEASE);
    no_video = 0; /* now only the display is not to be used: after three times it is left alone */
    for (int i = 0; i < 8; i++) take(SOURCE_DISPLAY, 600000, &worst);
    assert(fails == FAILS && !source_report().display && subscribed);
    assert(take(SOURCE_DISPLAY, 500000, &worst) > 10);
    source_stop();
}

int main(void) {
    test_late();
    test_early();
    test_unknown();
    test_dark();
    puts("source: late, early, not to be measured, dark display and settings ok");
    return 0;
}
