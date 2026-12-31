// SPDX-License-Identifier: AGPL-3.0-or-later
/* See camera.h. */
#include "camera.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "bridge.h"
#include "thread.h"

static int g_lens, g_memory = 1, g_forget; /* set by the main thread */
static int g_done;                         /* camera_stop was called */
static bool g_threaded;
static pthread_t g_thread;

void camera_configure(int lens, int memory) {
    __atomic_store_n(&g_lens, lens, __ATOMIC_RELAXED);
    __atomic_store_n(&g_memory, memory, __ATOMIC_RELAXED);
}

void camera_forget(void) { __atomic_store_n(&g_forget, 1, __ATOMIC_RELEASE); }

/* ---- the last movements, for late correction ---------------------------------------------- */

#define PAST 32
static pthread_mutex_t past_mu = PTHREAD_MUTEX_INITIALIZER;
static struct {
    uint64_t at;
    motion step;
    bool known;
} past[PAST];
static unsigned long past_n; /* pictures ever recorded */
static void (*g_on_picture)(void);

void camera_on_picture(void (*fn)(void)) { __atomic_store_n(&g_on_picture, fn, __ATOMIC_RELEASE); }

static void record(const sighting *s) {
    if (s->kind != 1) return;
    pthread_mutex_lock(&past_mu);
    past[past_n % PAST].at = s->at;
    past[past_n % PAST].step = s->step;
    past[past_n % PAST].known = s->known;
    past_n++;
    pthread_mutex_unlock(&past_mu);
    void (*const fn)(void) = __atomic_load_n(&g_on_picture, __ATOMIC_ACQUIRE);
    if (fn) fn();
}

bool camera_since(uint64_t after, motion *step, uint64_t *newest) {
    motion sum = motion_still();
    uint64_t last = 0;
    bool ok = false, reached = false;
    pthread_mutex_lock(&past_mu);
    const unsigned long n = past_n < PAST ? past_n : PAST;
    unsigned long first = past_n - n;
    while (first < past_n && past[first % PAST].at <= after) {
        first++;
        reached = true;
    }
    if (first < past_n && (reached || past_n <= PAST)) {
        ok = true;
        for (unsigned long i = first; i < past_n; i++) {
            ok = ok && past[i % PAST].known;
            sum = motion_then(sum, past[i % PAST].step);
            last = past[i % PAST].at;
        }
    }
    pthread_mutex_unlock(&past_mu);
    if (ok) {
        *step = sum;
        *newest = last;
    }
    return ok;
}

/* One picture, from the drone to a sighting. Runs on one thread only: the tracker is its own. */
static void look(sighting *s) {
    static uint8_t small[T_MAX_W * T_MAX_H];
    static tracker tr;
    static unsigned long pictures;
    static unsigned light;
    memset(s, 0, sizeof *s);
    dframe_t f;
    s->kind = drone_next(&f, 200);
    if (s->kind != 1) return;
    /* after the wait: the video may have been lost while this thread was waiting for the picture */
    if (__atomic_exchange_n(&g_forget, 0, __ATOMIC_ACQ_REL)) track_reset(&tr);
    s->at = now_us();
    int sw, sh;
    s->shrink = track_shrink(f.data, f.w, f.h, small, &sw, &sh); /* brightness plane only */
    tr.k1 = (float)__atomic_load_n(&g_lens, __ATOMIC_RELAXED) / 100.0f;
    tr.no_memory = !__atomic_load_n(&g_memory, __ATOMIC_RELAXED);
    s->known = track_step(&tr, small, sw, sh, &s->step);
    s->place = tr.place;
    s->serial = tr.serial;
    s->from = tr.key_to_prev;
    s->returned = tr.returned;
    s->rough = tr.rough;
    s->places = track_places(&tr);
    if (pictures++ % 16 == 0 && sw && sh) { /* for the log only, so not every time */
        unsigned long sum = 0;
        for (int i = 0; i < sw * sh; i++) sum += small[i];
        light = (unsigned)(sum / (unsigned long)(sw * sh));
    }
    s->light = light;
    s->fw = f.w;
    s->fh = f.h;
    free(f.data);
    s->track_us = now_us() - s->at;
    record(s);
}

/* ---- the one-place box between the threads ---------------------------------------------------- */

static pthread_mutex_t box_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t box_cv = PTHREAD_COND_INITIALIZER;
static sighting box;
static int box_full;

static bool ending(void) { return stopping() || __atomic_load_n(&g_done, __ATOMIC_ACQUIRE); }

/* waits, with box_mu held, while the box is full (1) or empty (0); gives up when ending. The
 * timeout is there because a signal does not wake a condition wait. */
static void box_wait(int while_full) {
    while (box_full == while_full && !ending()) {
        struct timespec t;
        clock_gettime(CLOCK_REALTIME, &t);
        t.tv_nsec += 50000000;
        if (t.tv_nsec >= 1000000000) {
            t.tv_nsec -= 1000000000;
            t.tv_sec++;
        }
        pthread_cond_timedwait(&box_cv, &box_mu, &t);
    }
}

static void *camera_thread(void *arg) {
    (void)arg;
    thread_name("camera");
    while (!ending()) {
        sighting s;
        look(&s);
        pthread_mutex_lock(&box_mu);
        if (!(box_full && sighting_fold(&box, &s))) {
            box_wait(1);
            if (!box_full) {
                box = s;
                box_full = 1;
                pthread_cond_signal(&box_cv);
            }
        }
        pthread_mutex_unlock(&box_mu);
        if (s.kind < 0) break;
    }
    return NULL;
}

bool camera_start_thread(void) {
    g_threaded = pthread_create(&g_thread, NULL, camera_thread, NULL) == 0;
    return g_threaded;
}

bool camera_next(sighting *s) {
    if (!g_threaded) {
        look(s);
        return true;
    }
    pthread_mutex_lock(&box_mu);
    box_wait(0);
    const bool got = box_full;
    if (got) {
        *s = box;
        box_full = 0;
        pthread_cond_signal(&box_cv);
    }
    pthread_mutex_unlock(&box_mu);
    return got;
}

void camera_stop(void) {
    if (!g_threaded) return;
    __atomic_store_n(&g_done, 1, __ATOMIC_RELEASE);
    pthread_join(g_thread, NULL);
    g_threaded = false;
}
