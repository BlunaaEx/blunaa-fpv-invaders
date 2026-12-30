// SPDX-License-Identifier: AGPL-3.0-or-later
/* Adapted from tinkerglass mods/screencast/test/drone_test.c (v0.4.0, AGPL-3.0-or-later);
 * added: scale 2 as this mod uses it, the queue, the dead service, the counters.
 * The drone source (src/drone.c) with a fake media data service: the requested rate holds on
 * average with at most one frame of burst (N+1 frames in any N periods, by the stamps the PC
 * gets, whatever the copy takes), a frame that does not go out costs no slot, and a stop during
 * the first-frame wait does not go on to the fallback channel, while a plain timeout still does. */
#include <assert.h>
#include <stdarg.h>
#include "tg_contract.h"
#undef TG_LIVEVIEW_CLEAN_FIRST_FRAME_MS
#define TG_LIVEVIEW_CLEAN_FIRST_FRAME_MS 300
#include "drone.c"

static uint64_t g_clock;   /* the fake clock while set; else the real one */
static uint64_t g_stop_at; /* stopping() from then on (real clock) */
static int g_receivers;

static uint64_t real_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}
uint64_t now_us(void) { return g_clock ? g_clock : real_us(); }
int stopping(void) { return g_stop_at && real_us() >= g_stop_at; }
void vlog(const char *fmt, ...) { (void)fmt; }

static int f_connect(int a, void (*cb)(int, void *), void *u, void **svc) {
    (void)a;
    (void)cb;
    (void)u;
    *svc = &g_clock;
    return 0;
}
static int f_disconnect(void *svc) {
    (void)svc;
    return 0;
}
static int f_get_channel(void *svc, chan_attr_t *ca, void **chan) {
    (void)svc;
    (void)ca;
    *chan = &g_clock;
    return 0;
}
static int f_create_receiver(void *svc, recv_attr_t *ra, void **rx) {
    (void)svc;
    (void)ra;
    g_receivers++;
    *rx = &g_clock;
    return 0;
}
static int f_receiver_release(void *rx) {
    (void)rx;
    return 0;
}
static uint8_t g_fb[0x100], g_planes[8 * 8 * 3 / 2];
static int f_get_fb(void *buf, void **fb) {
    (void)buf;
    *fb = g_fb;
    return 0;
}
static uint64_t g_copy_us; /* how long the fake copy takes */
static int g_map_fails;
static int f_mem_map(uint64_t h, void **va) {
    (void)h;
    *va = g_planes;
    g_clock += g_copy_us;
    return g_map_fails ? -1 : 0;
}
static int f_mem_unmap(uint64_t h) {
    (void)h;
    return 0;
}
struct mdc_api mdc = { f_connect, f_disconnect, f_get_channel, f_create_receiver, f_receiver_release,
                       NULL,      f_get_fb,     f_mem_map,     f_mem_unmap };
int mdc_load(char *why, size_t n) {
    (void)why;
    (void)n;
    return 0;
}

static void put(int off, uint32_t v) { memcpy(g_fb + off, &v, 4); }

static uint64_t g_pts; /* the stamp of the frame frame_at queued */

/* a callback at fake time t; 1 when its frame was queued */
static int frame_at(uint64_t t) {
    g_clock = t;
    on_buffer(NULL, NULL, 0, NULL);
    dframe_t f;
    int r = drone_next(&f, 0);
    if (r == 1) {
        g_pts = f.pts_us;
        free(f.data);
    }
    return r == 1;
}

/* N+2 frames never fit in N/fps seconds (N up to 30), measured against the requested rate: at
 * most one frame of burst */
static int burst_ok(const uint64_t *got, int n, int fps) {
    for (int i = 0; i < n; i++)
        for (int k = 1; k <= 30 && i + k + 1 < n; k++)
            if ((got[i + k + 1] - got[i]) * (uint64_t)fps < (uint64_t)k * 1000000u) return 0;
    return 1;
}

int main(void) {
    put(FB_FORMAT, FMT_NV12);
    put(FB_W, 4);
    put(FB_H, 4);
    put(FB_STRIDE, 4);
    put(FB_UV_STRIDE, 4);
    put(FB_UV_OFF, 16);
    put(FB_PLANES, 2);

    g_open = 1;
    g_scale = 1;
    uint64_t got[600];
    int n = 0;

    /* 1 fps, a frame late in its slot: the next slot does not move, and still no burst past one frame */
    g_period_us = period_us(1);
    g_next_us = 20000000u;
    const uint64_t late[] = { 20999000u, 21000000u, 21750000u, 22000000u, 22999999u, 23000000u };
    for (size_t i = 0; i < sizeof late / sizeof late[0]; i++)
        if (frame_at(late[i])) got[n++] = g_pts;
    assert(burst_ok(got, n, 1) && n == 4);

    /* the source's 50 fps with jitter at --fps=30: 30 fps on average */
    n = 0;
    uint32_t seed = 12345;
    g_period_us = period_us(30);
    g_next_us = 0;
    for (int i = 0; i < 500; i++) {
        seed = seed * 1103515245u + 12345u;
        uint64_t t =
            100000000u + (uint64_t)i * 20000u + (seed >> 16) % 4001u; /* 20 ms apart, 0 to 4 ms late */
        g_copy_us = (seed >> 8) % 15001u;                             /* and copied in 0 to 15 ms */
        if (frame_at(t)) got[n++] = g_pts;
    }
    assert(burst_ok(got, n, 30) && n >= 298 && n <= 301);
    g_copy_us = 0;

    /* 30 fps, a source that hits every slot exactly after one frame late in its slot: 32 frames
     * would fit in just under a second if the period were rounded down */
    n = 0;
    g_next_us = 200000000u;
    uint64_t t = g_next_us + g_period_us - 1;
    if (frame_at(t)) got[n++] = g_pts;
    for (int i = 0; i < 40; i++) {
        t = g_next_us;
        if (frame_at(t)) got[n++] = g_pts;
    }
    assert(n == 41 && burst_ok(got, n, 30));

    /* a frame that is refused, or cannot be mapped, leaves its slot to the next one */
    g_period_us = period_us(1);
    g_next_us = 300000000u;
    put(FB_FORMAT, FMT_NV12 + 1);
    assert(!frame_at(300000000u));
    put(FB_FORMAT, FMT_NV12);
    g_map_fails = 1;
    assert(!frame_at(300000001u));
    g_map_fails = 0;
    assert(frame_at(300000002u) && !frame_at(300000003u));
    g_open = 0;
    g_clock = 0;

    /* stopped while the first channel gives nothing: no second subscription */
    char why[200] = "";
    g_receivers = 0;
    uint64_t t0 = real_us();
    g_stop_at = t0 + 100000u;
    assert(drone_open(2, 30, why, sizeof why) == -1);
    assert(g_receivers == 1 && strstr(why, "stopped") &&
           real_us() - t0 < TG_LIVEVIEW_CLEAN_FIRST_FRAME_MS * 1000u);
    g_stop_at = 0;

    /* no frame on either channel and no stop: both are tried */
    g_receivers = 0;
    assert(drone_open(2, 30, why, sizeof why) == -1);
    assert(g_receivers == 2 && strstr(why, "no video"));

    /* this mod's setting, scale 2: every second pixel and line of Y, every second UV pair */
    {
        static const uint8_t y8[64] = { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15,
                                        16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
                                        32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
                                        48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63 };
        static const uint8_t uv8[32] = { 101, 102, 103, 104, 105, 106, 107, 108, 111, 112, 113,
                                         114, 115, 116, 117, 118, 121, 122, 123, 124, 125, 126,
                                         127, 128, 131, 132, 133, 134, 135, 136, 137, 138 };
        memcpy(g_planes, y8, 64);
        memcpy(g_planes + 64, uv8, 32);
        put(FB_W, 8);
        put(FB_H, 8);
        put(FB_STRIDE, 8);
        put(FB_UV_STRIDE, 8);
        put(FB_UV_OFF, 64);
        g_open = 1;
        g_scale = 2;
        g_period_us = period_us(30);
        g_next_us = 0;
        g_clock = 400000000u;
        on_buffer(NULL, NULL, 0, NULL);
        dframe_t f;
        assert(drone_next(&f, 0) == 1 && f.w == 4 && f.h == 4 && f.len == 24);
        const uint8_t want[24] = { 0,  2,  4,  6,  16,  18,  20,  22,  32,  34,  36,  38,
                                   48, 50, 52, 54, 101, 102, 105, 106, 121, 122, 125, 126 };
        assert(!memcmp(f.data, want, 24));
        free(f.data);

        /* a frame not taken is replaced by the next one and counted as dropped */
        lv_counters_t a, b;
        drone_counters(&a);
        g_clock = 500000000u;
        on_buffer(NULL, NULL, 0, NULL);
        g_clock = 600000000u;
        on_buffer(NULL, NULL, 0, NULL);
        drone_counters(&b);
        assert(b.callbacks == a.callbacks + 2 && b.dropped == a.dropped + 1 && b.queue == 1);
        assert(drone_next(&f, 0) == 1 && f.pts_us == 600000000u);
        free(f.data);
        assert(drone_next(&f, 0) == 0);

        /* the media service dies */
        on_status(0, NULL);
        assert(drone_next(&f, 0) == 0);
        on_status(1, NULL);
        assert(drone_next(&f, 0) == -1);
        g_open = 0;
        g_dead = 0;
        g_clock = 0;
    }

    puts("drone source ok");
    return 0;
}
