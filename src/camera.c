// SPDX-License-Identifier: AGPL-3.0-or-later
/* See camera.h. */
#include "camera.h"
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "bridge.h"
#include "core.h"
#include "source.h"
#include "thread.h"

static int g_lens, g_memory = 1, g_from, g_forget; /* set by the main thread */
static int g_tid;                                  /* of the camera thread */
static int g_done;                                 /* camera_stop was called */
static bool g_threaded;
static pthread_t g_thread;

int camera_tid(void) { return __atomic_load_n(&g_tid, __ATOMIC_ACQUIRE); }

void camera_configure(int lens, int memory, int from) {
    __atomic_store_n(&g_from, from, __ATOMIC_RELAXED);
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

/* ---- the last reduced pictures ------------------------------------------------------------------ */

#define KEPT 3
static pthread_mutex_t kept_mu = PTHREAD_MUTEX_INITIALIZER;
static picture kept[KEPT];
static unsigned kept_n;

/* means over the fields; the colour planes have half the size, U and V in turn. Every fourth value will do. */
static void light_of(const dframe_t *f, const uint8_t *small, int w, int h, light_map *m) {
    memset(m, 128, sizeof *m);
    if (w < LIGHT_W || h < LIGHT_H) return;
    const bool colour = f->len >= (size_t)f->w * (size_t)f->h * 3 / 2;
    const uint8_t *uv = f->data + (size_t)f->w * (size_t)f->h;
    for (int j = 0; j < LIGHT_H; j++)
        for (int i = 0; i < LIGHT_W; i++) {
            unsigned long y = 0, u = 0, v = 0, n = 0;
            for (int b = j * h / LIGHT_H; b < (j + 1) * h / LIGHT_H; b += 2)
                for (int a = i * w / LIGHT_W; a < (i + 1) * w / LIGHT_W; a += 2, n++) y += small[b * w + a];
            if (n) m->y[j][i] = (uint8_t)(y / n);
            if (!colour) continue;
            n = 0;
            const int cw = f->w / 2, ch = f->h / 2;
            for (int b = j * ch / LIGHT_H; b < (j + 1) * ch / LIGHT_H; b += 4)
                for (int a = i * cw / LIGHT_W; a < (i + 1) * cw / LIGHT_W; a += 4, n++) {
                    u += uv[(size_t)b * (size_t)f->w + 2 * (size_t)a];
                    v += uv[(size_t)b * (size_t)f->w + 2 * (size_t)a + 1];
                }
            if (!n) continue;
            m->u[j][i] = (uint8_t)(u / n);
            m->v[j][i] = (uint8_t)(v / n);
        }
}

static void keep(const dframe_t *f, uint64_t at, const uint8_t *small, int w, int h) {
    light_map m;
    light_of(f, small, w, h, &m);
    pthread_mutex_lock(&kept_mu);
    picture *p = &kept[kept_n++ % KEPT];
    p->at = at;
    p->w = w;
    p->h = h;
    memcpy(p->px, small, (size_t)w * (size_t)h);
    p->light = m;
    pthread_mutex_unlock(&kept_mu);
}

bool camera_picture(uint64_t at, picture *out) {
    bool ok = false;
    pthread_mutex_lock(&kept_mu);
    for (int i = 0; i < KEPT && !ok; i++) {
        if (!at || kept[i].at != at) continue;
        memcpy(out, &kept[i], offsetof(picture, px) + (size_t)kept[i].w * (size_t)kept[i].h);
        out->light = kept[i].light;
        ok = true;
    }
    pthread_mutex_unlock(&kept_mu);
    return ok;
}

#define AGE_MAX_US 200000 /* more is not believed */

/* One picture, from the drone to a sighting. Runs on one thread only: the tracker is its own. */
static void look(sighting *s) {
    static uint8_t small[T_MAX_W * T_MAX_H];
    static tracker tr;
    static unsigned long pictures;
    static unsigned light;
    memset(s, 0, sizeof *s);
    dframe_t f;
    int64_t shown = 0;
    s->kind = source_next(&f, 200, __atomic_load_n(&g_from, __ATOMIC_RELAXED), &shown);
    if (s->kind != 1) return;
    /* after the wait: the video may have been lost while this thread was waiting for the picture */
    if (__atomic_exchange_n(&g_forget, 0, __ATOMIC_ACQ_REL)) track_reset(&tr);
    s->at = now_us();
    const int64_t age = (int64_t)s->at - shown;
    s->age_us = (int)(age < -AGE_MAX_US ? -AGE_MAX_US : age > AGE_MAX_US ? AGE_MAX_US : age);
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
    keep(&f, s->at, small, sw, sh);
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
    __atomic_store_n(&g_tid, core_tid(), __ATOMIC_RELEASE);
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
        core_step();
    }
    core_leave();
    __atomic_store_n(&g_tid, 0, __ATOMIC_RELEASE);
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
