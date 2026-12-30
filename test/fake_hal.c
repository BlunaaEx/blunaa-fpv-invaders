// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host stand-in for libduml_hal.so, the display and picture-memory part. Built as a shared
 * library for the program test. The display keeps one frame and hands back the one before. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef int (*pop_cb_t)(void *, int8_t, void *, void *);
static pop_cb_t pop;
static void *shown;

int duss_hal_initialize(void *t) { return 0; }
int duss_hal_attach_ion_mem(void) { return 0; }
int duss_hal_detach_ion_mem(void) { return 0; }
int duss_hal_attach_disp(void) { return 0; }
int duss_hal_detach_disp(void) { return 0; }
int duss_hal_device_open(const char *n, void *c, void **h) {
    *h = (void *)1;
    return 0;
}
int duss_hal_device_start(void *h, void *c) { return 0; }
int duss_hal_device_close(void *h) { return 0; }
int duss_hal_mem_alloc(void *i, void **m, uint32_t size, uint32_t a, uint32_t b, uint32_t c) {
    *m = malloc(size);
    return *m ? 0 : -1;
}
int duss_hal_mem_map(void *m, void **va) {
    *va = m;
    return 0;
}
int duss_hal_mem_sync(void *m, uint32_t d) { return 0; }
int duss_hal_mem_free(void *m) {
    free(m);
    return 0;
}
int duss_hal_display_open(void *d, void **disp, uint8_t vop) {
    *disp = (void *)2;
    return 0;
}
int duss_hal_display_close(void *d, void **disp) {
    *disp = NULL;
    shown = NULL;
    return 0;
}
int duss_hal_display_aquire_plane(void *d, uint8_t m, int8_t *p) { return *p == 6 ? 0 : -1; }
int duss_hal_display_release_plane(void *d, int8_t p) { return 0; }
int duss_hal_display_register_frame_cycle_callback(void *d, int8_t p, pop_cb_t cb, void *u) {
    pop = cb;
    return 0;
}
int duss_hal_display_push_frame(void *d, int8_t p, void *fb) {
    if (shown && pop) pop(NULL, p, shown, NULL);
    shown = fb;
    return 0;
}
int duss_hal_display_plane_blending_set(void *d, int8_t p, void *cfg) { return 0; }
