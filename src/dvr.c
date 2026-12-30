// SPDX-License-Identifier: AGPL-3.0-or-later
/* See dvr.h. */
#include "dvr.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

/* DJI_nnnn.MOV; what other files a folder holds does not matter */
static bool is_video(const char *name) {
    const size_t n = strlen(name);
    return n > 8 && n < 48 && !strncmp(name, "DJI_", 4) && !strcasecmp(name + n - 4, ".MOV");
}

/* The newest video by its name: DJI counts up, folders too. false: there is no DCIM to read. */
static bool newest(const char *card, char *best, size_t n) {
    char path[400];
    *best = 0;
    snprintf(path, sizeof path, "%s/DCIM", card);
    DIR *top = opendir(path);
    if (!top) return false;
    const struct dirent *folder, *file;
    while ((folder = readdir(top))) {
        if (folder->d_name[0] == '.' || strlen(folder->d_name) >= 40) continue;
        snprintf(path, sizeof path, "%s/DCIM/%.40s", card, folder->d_name);
        DIR *sub = opendir(path);
        if (!sub) continue;
        while ((file = readdir(sub))) {
            char name[96];
            if (!is_video(file->d_name)) continue;
            snprintf(name, sizeof name, "%.40s/%.48s", folder->d_name, file->d_name);
            if (strcmp(name, best) > 0) snprintf(best, n, "%s", name);
        }
        closedir(sub);
    }
    closedir(top);
    return true;
}

/* takes over what a video looks like now; true: it was written to since */
static bool grown(dvr *d, const char *card) {
    char path[400];
    struct stat st;
    snprintf(path, sizeof path, "%s/DCIM/%s", card, d->name);
    if (!*d->name || stat(path, &st)) return false;
    const int64_t written = (int64_t)st.st_mtim.tv_sec * 1000000000 + st.st_mtim.tv_nsec;
    const bool more = st.st_size != d->size || written != d->written;
    d->size = st.st_size;
    d->written = written;
    return more;
}

dvr_change dvr_look(dvr *d, const char *card, uint64_t now) {
    char name[sizeof d->name];
    const bool was_running = d->running, first = !d->card;
    d->card = newest(card, name, sizeof name);
    if (!d->card) { /* taken out */
        *d = (dvr){ 0 };
        return was_running ? DVR_STOPPED : DVR_SAME;
    }
    const int order = strcmp(name, d->name);
    if (order) {
        memcpy(d->name, name, sizeof name);
        (void)grown(d, card);
        /* one that was there before the first look may be old; one deleted uncovers an old one */
        d->running = !first && order > 0;
        d->moved_at = now;
        return d->running ? DVR_STARTED : was_running ? DVR_STOPPED : DVR_SAME;
    }
    if (grown(d, card)) {
        d->moved_at = now;
        d->running = true;
        return was_running ? DVR_SAME : DVR_STARTED;
    }
    if (was_running && now - d->moved_at >= DVR_STILL_US) {
        d->running = false;
        return DVR_STOPPED;
    }
    return DVR_SAME;
}

void dvr_stem(const dvr *d, char *out, int n) {
    const char *file = strrchr(d->name, '/');
    file = file ? file + 1 : d->name;
    snprintf(out, (size_t)n, "%.*s", (int)strcspn(file, "."), file);
}
