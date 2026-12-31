// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * See plane.h. The display calls and the frame descriptor's fields are those tinkerglass found
 * and uses (mods/pcdisplay/bridge/dispout.c and hwdec.c, mods/analog/view/screen.c, AGPL-3.0);
 * stopping dji_arhome follows mods/pcdisplay/bridge/pcdisplay_bridge.c.
 */
#include "plane.h"
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "bridge.h"
#include "layers.h"

#if defined(__ANDROID__)
#include <sys/system_properties.h>
#else
#define PROP_VALUE_MAX 92
int __system_property_get(const char *name, char *value); /* the tests bring their own */
int __system_property_set(const char *name, const char *value);
#endif

#define GFX1         6
#define RAISES       5 /* times the UI is moved out of the way in one run */
#define BUFS         4
#define REJECT_LIMIT 30 /* pushes refused in a row: give up */
#define FRM_SIZE     0x330
#define U32(p, o)    (*(uint32_t *)((uint8_t *)(p) + (o)))
#define PTR(p, o)    (*(void **)((uint8_t *)(p) + (o)))
enum {
    FRM_MEM = 0x20,
    FRM_FMT = 0x28,
    FRM_W = 0x38,
    FRM_H = 0x3c,
    FRM_STRIDE = 0x40,
    FRM_LUMA_H = 0x4c,
    FRM_SIZE_A = 0x50,
    FRM_PLANES = 0xb0,
    FMT_ARGB8 = 20015
};

typedef struct {
    const char *name;
    void *attach, *detach, *rsv;
} hal_dev_t;
typedef struct __attribute__((packed)) {
    uint8_t enable, global_alpha, pre_blend, pad0;
    uint32_t alpha;
    uint8_t alg, order, pad1[2];
    uint32_t pos;
    int32_t x, y;
} blend_t;
typedef int (*pop_cb_t)(void *inst, int8_t plane, void *fb, void *user);

static struct {
    int (*initialize)(hal_dev_t *);
    int (*device_open)(const char *, void *, void **);
    int (*device_start)(void *, void *);
    int (*device_close)(void *);
    int (*mem_alloc)(void *, void **, uint32_t, uint32_t, uint32_t, uint32_t);
    int (*mem_map)(void *, void **);
    int (*mem_sync)(void *, uint32_t);
    int (*mem_free)(void *);
    int (*display_open)(void *, void **, uint8_t);
    int (*display_close)(void *, void **);
    int (*aquire_plane)(void *, uint8_t, int8_t *);
    int (*release_plane)(void *, int8_t);
    int (*on_frame_cycle)(void *, int8_t, pop_cb_t, void *);
    int (*push_frame)(void *, int8_t, void *);
    int (*blending_set)(void *, int8_t, void *);
} H;

enum { FREE, QUEUED };
typedef struct {
    void *fb;
    uint32_t *va;
    int state;
    uint32_t seq;
    uint64_t given; /* when it was handed over */
} buffer;

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;     /* the plane */
static pthread_mutex_t pop_mu = PTHREAD_MUTEX_INITIALIZER; /* the buffers' states */
static void *ion, *dev, *disp;
static buffer buf[BUFS];
static bool held, shown;
static int at_x, at_y, rejected;
static uint32_t seq;
static plane_counts_t counts;
static uint64_t wait_us; /* averaged */
static char marker_path[300];

static int load(void) {
    static int done;
    if (done) return done > 0 ? 0 : -1;
    done = -1;
    void *h = dlopen("libduml_hal.so", RTLD_NOW | RTLD_GLOBAL);
    if (!h) {
        vlog("plane: dlopen: %s", dlerror());
        return -1;
    }
#define L(f, n)                            \
    if (!(*(void **)&H.f = dlsym(h, n))) { \
        vlog("plane: no %s", n);           \
        return -1;                         \
    }
    L(initialize, "duss_hal_initialize")
    L(device_open, "duss_hal_device_open")
    L(device_start, "duss_hal_device_start")
    L(device_close, "duss_hal_device_close")
    L(mem_alloc, "duss_hal_mem_alloc")
    L(mem_map, "duss_hal_mem_map")
    L(mem_sync, "duss_hal_mem_sync")
    L(mem_free, "duss_hal_mem_free")
    L(display_open, "duss_hal_display_open")
    L(display_close, "duss_hal_display_close")
    L(aquire_plane, "duss_hal_display_aquire_plane")
    L(release_plane, "duss_hal_display_release_plane")
    L(on_frame_cycle, "duss_hal_display_register_frame_cycle_callback")
    L(push_frame, "duss_hal_display_push_frame")
    L(blending_set, "duss_hal_display_plane_blending_set")
#undef L
    static hal_dev_t devs[3];
    devs[0] = (hal_dev_t){ "/dev/ion0", dlsym(h, "duss_hal_attach_ion_mem"),
                           dlsym(h, "duss_hal_detach_ion_mem"), NULL };
    devs[1] = (hal_dev_t){ "/dev/dji_display", dlsym(h, "duss_hal_attach_disp"),
                           dlsym(h, "duss_hal_detach_disp"), NULL };
    if (!devs[0].attach || !devs[1].attach) {
        vlog("plane: HAL devices missing");
        return -1;
    }
    const int r = H.initialize(devs);
    if (r) {
        vlog("plane: duss_hal_initialize: %d", r);
        return -1;
    }
    done = 1;
    return 0;
}

/* ---- dji_arhome ------------------------------------------------------------------------------- */

/* waits up to 5 s for the service to be "running" or "stopped" */
static bool arhome_becomes(const char *want) {
    char state[PROP_VALUE_MAX];
    for (int i = 0; i < 50 && !stopping(); i++) {
        if (__system_property_get("init.svc.dji_arhome", state) > 0 && !strcmp(state, want)) return true;
        usleep(100000);
    }
    return false;
}

void plane_restore(const char *marker) {
    if (access(marker, F_OK) != 0) return;
    if (__system_property_set("dji.arhome_service", "1") != 0) {
        vlog("plane: dji_arhome cannot be started again; restarting the goggles does it");
        return; /* the marker stays: tried again next time */
    }
    /* Not waited for: tinkerglass kills a program that has not ended 3 s after it was told to. */
    vlog("plane: given back, dji_arhome started again");
    unlink(marker);
}

/* true: stopped, by us (the marker says so) or by someone else before (not ours to start again) */
static bool arhome_stop(const char *marker) {
    char enabled[PROP_VALUE_MAX] = "";
    if (__system_property_get("dji.arhome_service", enabled) <= 0) return false;
    if (!strcmp(enabled, "0")) return arhome_becomes("stopped");
    /* switched on but not yet running: we have just given it back */
    if (strcmp(enabled, "1") != 0 || !arhome_becomes("running")) return false;
    FILE *f = fopen(marker, "w"); /* before the stop, so that a crash leaves it */
    if (!f) return false;
    fclose(f);
    if (__system_property_set("dji.arhome_service", "0") != 0) {
        unlink(marker);
        return false;
    }
    return arhome_becomes("stopped");
}

/* ---- the plane -------------------------------------------------------------------------------- */

#define WAIT_MAX_US 200000u /* longer: the plane was not shown meanwhile */

/* The display has let go of the picture before this one, so this one is on the screen from now on.
 * Under pop_mu. */
static void waited(const buffer *b) {
    const uint64_t us = now_us() - b->given;
    if (us > WAIT_MAX_US) return;
    counts.waits++;
    counts.wait_us += us;
    if (us > counts.longest_us) counts.longest_us = us;
    wait_us = wait_us ? (wait_us * 7 + us) / 8 : us;
}

/* Frames come back in order, but skipped ones do not come back at all: when one returns,
 * everything queued before it is free too. */
static int on_pop(void *inst, int8_t plane, void *fb, void *user) {
    (void)inst;
    (void)plane;
    (void)user;
    pthread_mutex_lock(&pop_mu);
    for (int i = 0; i < BUFS; i++) {
        if (buf[i].fb != fb || buf[i].state != QUEUED) continue;
        const uint32_t n = buf[i].seq;
        buf[i].state = FREE;
        for (int k = 0; k < BUFS; k++)
            if (buf[k].state == QUEUED && (int32_t)(buf[k].seq - n) < 0) {
                buf[k].state = FREE;
                counts.dropped++;
            }
        const buffer *next = NULL;
        for (int k = 0; k < BUFS; k++)
            if (buf[k].state == QUEUED && (!next || (int32_t)(buf[k].seq - next->seq) < 0)) next = &buf[k];
        if (next) waited(next);
        break;
    }
    pthread_mutex_unlock(&pop_mu);
    return 0;
}

static int blend(bool on) {
    /* per-pixel alpha; the unused overall alpha is 255 as in PC Display's see-through pane */
    blend_t b = { .enable = on, .alpha = 255, .order = LAYER_OURS, .x = at_x, .y = at_y };
    return H.blending_set(disp, GFX1, &b);
}

/* under mu */
static void give_back(void) {
    if (disp) {
        if (held) {
            shown = false;
            blend(false);
            H.release_plane(disp, GFX1);
            held = false;
        }
        H.display_close(dev, &disp);
        disp = NULL;
    }
    if (dev) {
        H.device_close(dev);
        dev = NULL;
    }
    for (int i = 0; i < BUFS; i++) {
        if (buf[i].fb) {
            if (PTR(buf[i].fb, FRM_MEM)) H.mem_free(PTR(buf[i].fb, FRM_MEM));
            free(buf[i].fb);
        }
        buf[i] = (buffer){ 0 };
    }
    if (ion) {
        H.device_close(ion);
        ion = NULL;
    }
    if (marker_path[0]) plane_restore(marker_path);
}

/* The UI must not be where our plane is, or the display drops it (layers.h). false: it is still
 * there, or its place is not known. */
static bool ui_above(void) {
    static int raised;
    const int place = layers_ui();
    if (place == LAYER_UI) return true;
    if (place < 0 || raised >= RAISES) return false;
    raised++;
    const bool ok = layers_raise_ui();
    vlog("plane: the goggles' UI was at place %d of the display's layers, now at %d", place, layers_ui());
    return ok;
}

static const char *take(void) {
    uint32_t zero = 0;
    if (H.device_open("/dev/ion0", &zero, &ion) || H.device_start(ion, &zero))
        return "no picture memory (ion)";
    const uint32_t size = PLANE_MAX_SIDE * PLANE_MAX_SIDE * 4;
    for (int i = 0; i < BUFS; i++) {
        uint8_t *f = calloc(1, FRM_SIZE);
        buf[i] = (buffer){ .fb = f, .state = FREE };
        void *va = NULL;
        if (!f || H.mem_alloc(ion, &PTR(f, FRM_MEM), size, 0x80, 0, 0) || H.mem_map(PTR(f, FRM_MEM), &va) ||
            !va)
            return "no memory for the plane";
        buf[i].va = va;
        U32(f, FRM_FMT) = FMT_ARGB8;
        U32(f, FRM_PLANES) = 1;
    }
    if (H.device_open("/dev/dji_display", &zero, &dev) || H.display_open(dev, &disp, 0))
        return "display not opened";
    int8_t plane = GFX1;
    if (H.aquire_plane(disp, 6, &plane)) return "GFX1 not free";
    if (plane != GFX1) {
        H.release_plane(disp, plane);
        return "GFX1 not free";
    }
    held = true;
    if (H.on_frame_cycle(disp, GFX1, on_pop, NULL)) return "no frame callback";
    return NULL;
}

bool plane_open(const char *marker, char *why, size_t n) {
    pthread_mutex_lock(&mu);
    const char *fail = NULL;
    snprintf(marker_path, sizeof marker_path, "%s", marker);
    if (load() < 0)
        fail = "no display library";
    else if (!arhome_stop(marker))
        fail = "dji_arhome did not stop";
    else if (!ui_above())
        fail = "the goggles' UI is in its place";
    else
        fail = take();
    if (fail) {
        snprintf(why, n, "%s", fail);
        if (H.device_close) give_back();
    }
    rejected = 0;
    shown = false;
    pthread_mutex_unlock(&mu);
    return !fail;
}

bool plane_is_open(void) {
    pthread_mutex_lock(&mu);
    const bool is = held;
    pthread_mutex_unlock(&mu);
    return is;
}

bool plane_check(void) {
    pthread_mutex_lock(&mu);
    if (held && layers_ui() != LAYER_UI) {
        if (shown) { /* out of the UI's way first */
            shown = false;
            blend(false);
        }
        if (!ui_above()) {
            vlog("plane: given back, the goggles' UI needs its place");
            give_back();
        }
    }
    const bool is = held;
    pthread_mutex_unlock(&mu);
    return is;
}

bool plane_show(const uint32_t *px, int side, int x, int y) {
    bool ok = false;
    pthread_mutex_lock(&mu);
    if (held && side > 0 && side <= PLANE_MAX_SIDE && !(side & 63)) {
        buffer *b = NULL;
        pthread_mutex_lock(&pop_mu);
        for (int i = 0; i < BUFS && !b; i++)
            if (buf[i].state == FREE) b = &buf[i];
        pthread_mutex_unlock(&pop_mu);
        if (b) {
            memcpy(b->va, px, (size_t)side * (size_t)side * 4);
            U32(b->fb, FRM_W) = U32(b->fb, FRM_H) = U32(b->fb, FRM_LUMA_H) = (uint32_t)side;
            U32(b->fb, FRM_STRIDE) = (uint32_t)side * 4;
            U32(b->fb, FRM_SIZE_A) = (uint32_t)side * (uint32_t)side * 4;
            H.mem_sync(PTR(b->fb, FRM_MEM), 1);
            at_x = x;
            at_y = y;
            pthread_mutex_lock(&pop_mu);
            b->state = QUEUED;
            b->given = now_us();
            b->seq = seq++;
            pthread_mutex_unlock(&pop_mu);
            int r = blend(true);
            if (!r) r = H.push_frame(disp, GFX1, b->fb);
            if (!r) {
                ok = shown = true;
                rejected = 0;
                counts.pushed++;
            } else {
                pthread_mutex_lock(&pop_mu);
                b->state = FREE;
                pthread_mutex_unlock(&pop_mu);
                if (counts.errors++ < 20) vlog("plane: not shown: %d", r);
                if (++rejected >= REJECT_LIMIT) {
                    vlog("plane: refused %d times in a row, given back", rejected);
                    give_back();
                }
            }
        }
    }
    pthread_mutex_unlock(&mu);
    return ok;
}

bool plane_move(int x, int y) {
    bool ok = false;
    pthread_mutex_lock(&mu);
    if (held && shown) {
        if (x == at_x && y == at_y)
            ok = true;
        else {
            at_x = x;
            at_y = y;
            ok = blend(true) == 0;
            if (ok)
                counts.moves++;
            else if (counts.errors++ < 20)
                vlog("plane: not moved");
        }
    }
    pthread_mutex_unlock(&mu);
    return ok;
}

void plane_hide(void) {
    pthread_mutex_lock(&mu);
    if (held && shown) {
        shown = false;
        blend(false);
    }
    pthread_mutex_unlock(&mu);
}

void plane_close(void) {
    pthread_mutex_lock(&mu);
    if (H.device_close) give_back();
    pthread_mutex_unlock(&mu);
}

plane_counts_t plane_counts(void) {
    pthread_mutex_lock(&mu);
    pthread_mutex_lock(&pop_mu);
    const plane_counts_t c = counts;
    counts.waits = 0;
    counts.wait_us = counts.longest_us = 0;
    pthread_mutex_unlock(&pop_mu);
    pthread_mutex_unlock(&mu);
    return c;
}

uint64_t plane_wait_us(void) {
    pthread_mutex_lock(&pop_mu);
    const uint64_t us = wait_us;
    pthread_mutex_unlock(&pop_mu);
    return us;
}
