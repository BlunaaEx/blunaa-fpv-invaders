// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The drone's picture as the goggles show it at this moment: where the display controller reads it from
 * (/proc/display) and what is there (/dev/mem, opened for reading only). Nothing is ever written, and
 * nothing is read that is not ordinary memory (/proc/iomem): reading a device's address could stop the
 * goggles.
 *
 * After Whoop Gates of Quintin (github.com/Quintin-Online/tinkerglass-mod-whoopgates,
 * AGPL-3.0-or-later, src/see/picture), which reads it this way in flight, and tinkerglass's own
 * screenshot (host/core/src/screen.ts), which knows the registers. One thread at a time.
 */
#ifndef FPV_INVADERS_PANEL_H
#define FPV_INVADERS_PANEL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "bridge.h"

/* A picture in the goggles' memory: brightness, and colour (U and V in turn) at half the size. */
typedef struct {
    int w, h, stride, uv_stride;
    uint64_t y, uv; /* addresses of the upper left corner; y changes with every new picture */
} panel_video;

/* From the texts of /proc/display/regcfg and /proc/display/plane. false: no video on the panel, or in a
 * form that is not known here. */
bool panel_parse(const char *regcfg, const char *plane, panel_video *v);
/* Whether all bytes from `from` on are ordinary memory by the text of /proc/iomem. */
bool panel_is_memory(const char *iomem, uint64_t from, uint64_t bytes);

/* false: it cannot be read on these goggles; why says what is missing. */
bool panel_open(char *why, size_t n);
void panel_close(void);
/* What the panel shows now. false: no video that may be read. */
bool panel_look(panel_video *v);
/* Every scale-th pixel of every scale-th row, as drone.c hands them over; the caller frees data. pts_us
 * stays 0. */
bool panel_copy(const panel_video *v, int scale, dframe_t *out);

/* A few pixels by which a picture can be told from the one before. Two copies of the same picture have the
 * same, wherever they were taken, if the scale fits: for a frame of drone.c with scale 2 both agree. */
#define PANEL_SIGN_W 32
#define PANEL_SIGN_H 8
typedef struct {
    uint8_t px[PANEL_SIGN_H][PANEL_SIGN_W];
} panel_sign;
bool panel_sign_of(const panel_video *v, int scale, panel_sign *s);
void panel_sign_frame(const dframe_t *f, panel_sign *s);
/* How far they are apart: the sum over all pixels. */
unsigned panel_sign_apart(const panel_sign *a, const panel_sign *b);
#endif
