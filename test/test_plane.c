// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the own plane. The display library and Android's properties are stand-ins:
 * what is given to the display, that buffers come back, and that dji_arhome is always started
 * again. */
#define dlopen fake_dlopen
#define dlsym  fake_dlsym
#include "../src/plane.c"
#undef dlopen
#undef dlsym
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>

void vlog(const char *fmt, ...) { (void)fmt; }
static int ending;
int stopping(void) { return ending; }
static uint64_t clock_now = 5000000;
uint64_t now_us(void) { return clock_now; }

static int ui = 2, raises, raise_works = 1; /* where the goggles' UI is */
int layers_ui(void) { return ui; }
bool layers_raise_ui(void) {
    raises++;
    if (raise_works) ui = 2;
    return raise_works;
}

static char enabled[8] = "1", state[16] = "running";
static int stops, starts, refuse_stop, slow, asked; /* slow: the service needs a while to come up */
int __system_property_get(const char *name, char *value) {
    if (!strcmp(name, "init.svc.dji_arhome") && slow && !strcmp(enabled, "1") && ++asked == 3) {
        strcpy(state, "running");
        slow = 0;
    }
    strcpy(value, !strcmp(name, "dji.arhome_service") ? enabled : state);
    return (int)strlen(value);
}
int __system_property_set(const char *name, const char *value) {
    assert(!strcmp(name, "dji.arhome_service"));
    if (!strcmp(value, "0")) {
        stops++;
        if (refuse_stop) return -1;
        strcpy(enabled, "0");
        strcpy(state, "stopped");
    } else {
        starts++;
        strcpy(enabled, "1");
        strcpy(state, slow ? "stopped" : "running");
    }
    return 0;
}

static blend_t last_blend;
static int fail_acquire, fail_push, released, allocs, frees, pushes;
static pop_cb_t pop;
static void *frames[64];
static int f_init(hal_dev_t *t) {
    assert(!strcmp(t[0].name, "/dev/ion0") && !strcmp(t[1].name, "/dev/dji_display") && !t[2].name);
    return 0;
}
static int f_attach(void) { return 0; }
static int f_open(const char *n, void *c, void **h) {
    *h = (void *)1;
    return 0;
}
static int f_start(void *h, void *c) { return 0; }
static int f_close(void *h) { return 0; }
static int f_alloc(void *i, void **m, uint32_t size, uint32_t a, uint32_t b, uint32_t c) {
    assert(size == 4u << 20);
    *m = malloc(size);
    allocs++;
    return 0;
}
static int f_map(void *m, void **va) {
    *va = m;
    return 0;
}
static int f_sync(void *m, uint32_t d) {
    assert(d == 1);
    return 0;
}
static int f_free(void *m) {
    free(m);
    frees++;
    return 0;
}
static int f_dopen(void *d, void **disp, uint8_t vop) {
    assert(vop == 0);
    *disp = (void *)2;
    return 0;
}
static int f_dclose(void *d, void **disp) {
    *disp = NULL;
    return 0;
}
static int f_acquire(void *d, uint8_t mode, int8_t *p) {
    assert(mode == 6 && *p == 6);
    return fail_acquire ? -1 : 0;
}
static int f_release(void *d, int8_t p) {
    assert(p == 6);
    released++;
    return 0;
}
static int f_cycle(void *d, int8_t p, pop_cb_t cb, void *u) {
    pop = cb;
    return 0;
}
static int f_push(void *d, int8_t p, void *fb) {
    assert(p == 6);
    if (fail_push) return -1001;
    frames[pushes++ % 64] = fb;
    return 0;
}
static int f_blend(void *d, int8_t p, void *cfg) {
    assert(p == 6);
    memcpy(&last_blend, cfg, sizeof last_blend);
    return 0;
}

void *fake_dlopen(const char *n, int f) {
    (void)n;
    (void)f;
    return (void *)1;
}
void *fake_dlsym(void *h, const char *n) {
    static const struct {
        const char *name;
        void *fn;
    } t[] = { { "duss_hal_initialize", f_init },
              { "duss_hal_attach_ion_mem", f_attach },
              { "duss_hal_detach_ion_mem", f_attach },
              { "duss_hal_attach_disp", f_attach },
              { "duss_hal_detach_disp", f_attach },
              { "duss_hal_device_open", f_open },
              { "duss_hal_device_start", f_start },
              { "duss_hal_device_close", f_close },
              { "duss_hal_mem_alloc", f_alloc },
              { "duss_hal_mem_map", f_map },
              { "duss_hal_mem_sync", f_sync },
              { "duss_hal_mem_free", f_free },
              { "duss_hal_display_open", f_dopen },
              { "duss_hal_display_close", f_dclose },
              { "duss_hal_display_aquire_plane", f_acquire },
              { "duss_hal_display_release_plane", f_release },
              { "duss_hal_display_register_frame_cycle_callback", f_cycle },
              { "duss_hal_display_push_frame", f_push },
              { "duss_hal_display_plane_blending_set", f_blend } };
    for (size_t i = 0; i < sizeof t / sizeof *t; i++)
        if (!strcmp(n, t[i].name)) return t[i].fn;
    return NULL;
}

int main(void) {
    static uint32_t px[256 * 256];
    char why[100];
    const char *marker = "arhome.stopped";
    unlink(marker);
    assert(sizeof(blend_t) == 24);
    px[0] = 0x80FF0000u;

    /* stops arhome, leaves the marker, shows and moves, gives everything back */
    assert(plane_open(marker, why, sizeof why) && plane_is_open());
    assert(stops == 1 && !strcmp(state, "stopped") && access(marker, F_OK) == 0 && allocs == BUFS);
    assert(plane_show(px, 256, 100, 50));
    assert(last_blend.enable && !last_blend.global_alpha && last_blend.alpha == 255 &&
           last_blend.order == 1 && last_blend.x == 100 && last_blend.y == 50);
    void *first = frames[0];
    assert(U32(first, FRM_W) == 256 && U32(first, FRM_H) == 256 && U32(first, FRM_STRIDE) == 1024 &&
           U32(first, FRM_FMT) == 20015 && ((uint32_t *)PTR(first, FRM_MEM))[0] == 0x80FF0000u);
    assert(plane_move(300, 20) && last_blend.x == 300 && last_blend.y == 20 && pushes == 1);
    assert(!plane_show(px, 100, 0, 0) && !plane_show(px, 2048, 0, 0)); /* size not allowed */
    for (int i = 1; i < BUFS; i++) assert(plane_show(px, 256, 0, 0));
    assert(!plane_show(px, 256, 0, 0)); /* all with the display */
    pop(NULL, 6, frames[2], NULL);      /* the third comes back: two were skipped */
    assert(plane_counts().dropped == 2 && plane_show(px, 256, 0, 0));
    /* the time to the screen: from handing a picture over until the one before it comes back */
    plane_counts();
    clock_now += 7000;
    pop(NULL, 6, frames[3], NULL); /* the last one handed over is shown now */
    plane_counts_t c = plane_counts();
    assert(c.waits == 1 && c.wait_us == 7000 && c.longest_us == 7000 && plane_wait_us() > 0);
    assert(plane_counts().waits == 0 && plane_counts().pushed == c.pushed);
    assert(plane_show(px, 256, 0, 0));
    clock_now += WAIT_MAX_US + 1; /* the plane was out of sight meanwhile */
    pop(NULL, 6, frames[4], NULL);
    assert(plane_counts().waits == 0);
    plane_hide();
    assert(!last_blend.enable && !plane_move(1, 1));
    plane_close();
    assert(!plane_is_open() && released == 1 && frees == BUFS && starts == 1 && !strcmp(state, "running") &&
           access(marker, F_OK) != 0);

    /* plane not free: arhome is started again */
    fail_acquire = 1;
    assert(!plane_open(marker, why, sizeof why) && !strcmp(why, "GFX1 not free"));
    assert(starts == 2 && !strcmp(state, "running") && access(marker, F_OK) != 0 && frees == 2 * BUFS);
    fail_acquire = 0;

    /* arhome does not let itself be stopped: nothing is taken */
    refuse_stop = 1;
    assert(!plane_open(marker, why, sizeof why) && !strcmp(why, "dji_arhome did not stop"));
    assert(starts == 2 && access(marker, F_OK) != 0 && allocs == 2 * BUFS);
    refuse_stop = 0;

    /* stopped before we came: not ours to start */
    strcpy(enabled, "0");
    strcpy(state, "stopped");
    assert(plane_open(marker, why, sizeof why) && access(marker, F_OK) != 0);
    plane_close();
    assert(starts == 2 && !strcmp(state, "stopped"));
    strcpy(enabled, "1");
    strcpy(state, "running");

    /* giving back does not wait for the service to come up; taking the plane again does, and then
     * stops it, so that it is started again afterwards */
    assert(plane_open(marker, why, sizeof why));
    slow = 1;
    asked = 0;
    plane_close();
    assert(asked == 0 && !strcmp(state, "stopped") && access(marker, F_OK) != 0);
    const int before = starts;
    assert(plane_open(marker, why, sizeof why) && asked == 3 && access(marker, F_OK) == 0);
    plane_close();
    assert(starts == before + 1 && !strcmp(state, "running"));

    /* switched off while waiting for the service: no waiting, everything given back */
    ending = 1;
    assert(!plane_open(marker, why, sizeof why) && !plane_is_open() && !strcmp(state, "running"));
    ending = 0;

    /* refused again and again: given back */
    assert(plane_open(marker, why, sizeof why));
    fail_push = 1;
    for (int i = 0; i < REJECT_LIMIT; i++) assert(!plane_show(px, 256, 0, 0));
    assert(!plane_is_open() && !strcmp(state, "running"));
    fail_push = 0;

    /* the goggles' UI is where our plane goes: it is moved before anything of ours is shown */
    ui = 1;
    assert(plane_open(marker, why, sizeof why) && raises == 1 && ui == 2 && plane_check());
    /* it comes there while the plane is up: our picture leaves, the UI is moved, on it goes */
    assert(plane_show(px, 256, 5, 5) && last_blend.enable);
    ui = 0;
    assert(plane_check() && raises == 2 && !last_blend.enable && !plane_move(1, 1));
    assert(plane_show(px, 256, 5, 5) && last_blend.enable && last_blend.order == 1);
    /* it does not move: the plane is given back, the UI comes first */
    raise_works = 0;
    ui = 1;
    assert(!plane_check() && raises == 3 && !plane_is_open() && !last_blend.enable &&
           !strcmp(state, "running"));
    assert(!plane_check()); /* nothing to check any more */
    assert(!plane_open(marker, why, sizeof why) && !strcmp(why, "the goggles' UI is in its place"));
    assert(raises == 4 && !strcmp(state, "running") && access(marker, F_OK) != 0);
    /* its place is not known: no plane, and nobody is asked */
    ui = -1;
    assert(!plane_open(marker, why, sizeof why) && raises == 4);
    /* back and forth: not for ever */
    raise_works = 1;
    ui = 2;
    assert(plane_open(marker, why, sizeof why));
    ui = 1;
    assert(plane_check() && raises == RAISES);
    ui = 1;
    assert(!plane_check() && raises == RAISES && !plane_is_open());
    ui = 2;

    /* left stopped by a crash: the next start puts it right */
    strcpy(enabled, "0");
    strcpy(state, "stopped");
    FILE *f = fopen(marker, "w");
    assert(f);
    fclose(f);
    plane_restore(marker);
    assert(!strcmp(state, "running") && access(marker, F_OK) != 0);
    puts("plane: arhome stopped and started again, buffers, position, refusals, the UI kept in sight ok");
    return 0;
}
