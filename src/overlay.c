// SPDX-License-Identifier: AGPL-3.0-or-later
/* See overlay.h. */
#include "overlay.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <unistd.h>
#include "bridge.h"

bool overlay_claim(overlay *o, const char *path, const char *lock_path, char *why, size_t n) {
    o->path = path;
    o->lock = open(lock_path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (o->lock < 0) {
        snprintf(why, n, "no overlay directory");
        return false;
    }
    /* core.display looks at the lock every 20 ms and holds it shared for a moment */
    int tries = 50;
    while (flock(o->lock, LOCK_EX | LOCK_NB) != 0) {
        if (stopping() || --tries == 0) {
            close(o->lock);
            o->lock = -1; /* the card is not ours: overlay_close leaves it */
            snprintf(why, n, "overlay in use (switch off Analog HUD)");
            return false;
        }
        usleep(37000);
    }
    unlink(path); /* a previous writer's */
    return true;
}

/* The card is made under another name and renamed, so the reader never sees half of one. */
static tg_popup_hdr *card_create(const char *path, int w, int h, size_t *len) {
    char tmp[320];
    snprintf(tmp, sizeof tmp, "%s.new", path);
    *len = sizeof(tg_popup_hdr) + (size_t)w * h * 4;
    const int fd = open(tmp, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) return NULL;
    tg_popup_hdr *m = MAP_FAILED;
    if (posix_fallocate(fd, 0, (off_t)*len) == 0)
        m = mmap(NULL, *len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (m == MAP_FAILED) {
        unlink(tmp);
        return NULL;
    }
    *m = (tg_popup_hdr){
        .magic = TG_POPUP_MAGIC, .x = (SCREEN_W - w) / 2, .y = (SCREEN_H - h) / 2, .w = w, .h = h
    };
    if (rename(tmp, path) != 0) {
        munmap(m, *len);
        unlink(tmp);
        return NULL;
    }
    return m;
}

bool overlay_resize(overlay *o, int w, int h) {
    if (o->hdr) {
        munmap(o->hdr, o->len);
        o->hdr = NULL;
    }
    free(o->px);
    o->px = malloc((size_t)w * h * 4);
    o->hdr = o->px ? card_create(o->path, w, h, &o->len) : NULL;
    if (!o->hdr) return false;
    o->w = w;
    return true;
}

void overlay_take_down(overlay *o) {
    if (!o->hdr) return;
    munmap(o->hdr, o->len);
    o->hdr = NULL;
    o->w = 0;
    unlink(o->path);
}

void overlay_close(overlay *o) {
    if (o->hdr) {
        munmap(o->hdr, o->len);
        o->hdr = NULL;
    }
    if (o->lock >= 0) {
        unlink(o->path);
        close(o->lock);
        o->lock = -1;
    }
    free(o->px);
    o->px = NULL;
}
