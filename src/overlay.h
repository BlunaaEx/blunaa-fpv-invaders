// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The overlay card: a shared file (tg_popup.h) that the goggles show over the live picture, one
 * pixel to one screen pixel, centred. Only one program may write it, so a lock is held.
 * The pixels are written with tg_popup_write_card or card_write_tiles (card_write.h).
 */
#ifndef FPV_INVADERS_OVERLAY_H
#define FPV_INVADERS_OVERLAY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "tg_popup.h"

#define SCREEN_W 1920
#define SCREEN_H 1080

typedef struct {
    const char *path;                    /* the card file */
    int lock;                            /* descriptor of the lock file, -1 none */
    tg_popup_hdr *hdr;                   /* the mapped card, NULL none */
    size_t len;                          /* its mapped length */
    uint32_t *px;                        /* canvas to draw into, w x h */
    int w;                               /* width of the card, 0 none */
} overlay;

#define OVERLAY_NONE { .lock = -1 }

/* Takes the lock and removes a previous writer's card. false: the reason is in why. */
bool overlay_claim(overlay *o, const char *path, const char *lock_path, char *why, size_t n);
/* A new card and canvas of w x h. false: no memory, or the card file cannot be made. The canvas is
 * new: tell the renderer. */
bool overlay_resize(overlay *o, int w, int h);
/* Removes the card from the screen; the lock stays. */
void overlay_take_down(overlay *o);
/* Removes the card and gives up the lock. */
void overlay_close(overlay *o);
#endif
