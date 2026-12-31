// SPDX-License-Identifier: AGPL-3.0-or-later
/* See overlay.h. */
#include "overlay.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/vfs.h>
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

#define TMPFS 0x01021994 /* linux/magic.h */

bool overlay_use_memory(overlay *o, const char *dir) {
    struct statfs f;
    o->ram[0] = 0;
    /* a link is followed from the directory it is in: only a full path will do */
    if (dir[0] != '/' || statfs(dir, &f) != 0 || (unsigned long)f.f_type != TMPFS || access(dir, W_OK) != 0)
        return false;
    const int n = snprintf(o->ram, sizeof o->ram, "%s/blunaa_fpv_invaders.card", dir);
    if (n < 0 || (size_t)n >= sizeof o->ram) o->ram[0] = 0;
    return o->ram[0] != 0;
}

/* A card at `at`, made under another name and renamed, so the reader never sees half of one. */
static tg_popup_hdr *card_at(const char *at, int w, int h, size_t *len) {
    char tmp[320];
    snprintf(tmp, sizeof tmp, "%s.new", at);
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
    if (rename(tmp, at) != 0) {
        munmap(m, *len);
        unlink(tmp);
        return NULL;
    }
    return m;
}

/* path leads to the file in memory. The reader notices a new card by its file, not by the link. */
static bool linked(const overlay *o) {
    char to[sizeof o->ram];
    const ssize_t n = readlink(o->path, to, sizeof to);
    if (n > 0 && (size_t)n == strlen(o->ram) && !memcmp(to, o->ram, (size_t)n)) return true;
    unlink(o->path);
    return symlink(o->ram, o->path) == 0;
}

static tg_popup_hdr *card_create(overlay *o, int w, int h) {
    if (o->ram[0]) {
        tg_popup_hdr *m = card_at(o->ram, w, h, &o->len);
        if (m && linked(o)) return m;
        if (m) munmap(m, o->len);
        vlog("card: not enough memory for it, kept on the flash");
        unlink(o->ram);
        unlink(o->path);
        o->ram[0] = 0;
    }
    return card_at(o->path, w, h, &o->len);
}

/* takes the card's file away: it is gone from the screen */
static void card_remove(overlay *o) {
    if (o->hdr) munmap(o->hdr, o->len);
    o->hdr = NULL;
    unlink(o->path);
    if (o->ram[0]) unlink(o->ram);
}

bool overlay_resize(overlay *o, int w, int h) {
    if (o->hdr) {
        munmap(o->hdr, o->len);
        o->hdr = NULL;
    }
    free(o->px);
    o->px = malloc((size_t)w * h * 4);
    o->hdr = o->px ? card_create(o, w, h) : NULL;
    if (!o->hdr) return false;
    o->w = w;
    return true;
}

void overlay_take_down(overlay *o) {
    if (!o->hdr) return;
    card_remove(o);
    o->w = 0;
}

void overlay_close(overlay *o) {
    if (o->lock >= 0) {
        card_remove(o);
        close(o->lock);
        o->lock = -1;
    }
    free(o->px);
    o->px = NULL;
}
