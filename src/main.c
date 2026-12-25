// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * fpv_invaders: started from the goggles' menu, and stopped by choosing it again.
 * Camera picture -> how it moved -> game -> overlay card over the live picture.
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "bridge.h"
#include "card_write.h"
#include "game.h"
#include "sound.h"
#include "tg_contract.h"
#include "tg_popup.h"
#include "tg_status.h"

#define SCREEN_W 1920
#define SCREEN_H 1080
#define TEST_W 640
#define TEST_H 360

static volatile sig_atomic_t g_stop;
static void on_signal(int s) { (void)s; g_stop = 1; }
int stopping(void) { return g_stop; }

uint64_t now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vfprintf(stderr, fmt, a);
    va_end(a);
    fputc('\n', stderr);
}

static const char *env_or(const char *name, const char *fallback) {
    const char *v = getenv(name);
    return v && *v ? v : fallback;
}

static void write_status(const char *path, const char *tone, const char *value, const char *detail) {
    char s[512];
    int n = tg_status_self(s, sizeof s);
    if (n < 0 || (size_t)n >= sizeof s) return;
    snprintf(s + n, sizeof s - (size_t)n, "tone=%s\nvalue=%s\ndetail=%s\n", tone, value, detail);
    if (tg_status_store(path, s) != 0) vlog("status not written");
}

/* 1: we are the only one. 0: a running one was asked to stop (the menu's switch-off). */
static int take_or_stop(const char *path) {
    const int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0) return 0;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        char b[32] = "";
        if (pread(fd, b, sizeof b - 1, 0) > 0) {
            const long pid = strtol(b, NULL, 10);          /* the lock is held, so its writer lives */
            if (pid > 1) kill((pid_t)pid, SIGTERM);
        }
        close(fd);
        return 0;
    }
    char b[32];
    const int n = snprintf(b, sizeof b, "%ld\n", (long)getpid());
    if (ftruncate(fd, 0) != 0 || pwrite(fd, b, (size_t)n, 0) != n) { close(fd); return 0; }
    return 1;                                              /* fd stays open: it holds the lock */
}

static tg_popup_hdr *card_create(const char *path, int w, int h, size_t *len) {
    char tmp[320];
    snprintf(tmp, sizeof tmp, "%s.new", path);
    *len = sizeof(tg_popup_hdr) + (size_t)w * h * 4;
    const int fd = open(tmp, O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0) return NULL;
    tg_popup_hdr *m = MAP_FAILED;
    if (posix_fallocate(fd, 0, (off_t)*len) == 0) m = mmap(NULL, *len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (m == MAP_FAILED) { unlink(tmp); return NULL; }
    *m = (tg_popup_hdr){ .magic = TG_POPUP_MAGIC, .x = (SCREEN_W - w) / 2, .y = (SCREEN_H - h) / 2, .w = w, .h = h };
    if (rename(tmp, path) != 0) { munmap(m, *len); unlink(tmp); return NULL; }
    return m;
}

/* Which sound devices the goggles show, logged when it changes (headphones on USB-C). Read only. */
static void probe_audio(const char *cards, const char *dir) {
    static char last[512] = "?";
    char now[512] = "";
    size_t n = 0;
    FILE *f = fopen(cards, "r");
    if (f) n = fread(now, 1, 300, f), fclose(f);
    for (size_t i = 0; i < n; i++)
        if (now[i] == '\n') now[i] = ' ';
    n += (size_t)snprintf(now + n, sizeof now - n, "| nodes:");
    DIR *d = opendir(dir);
    for (struct dirent *e; d && (e = readdir(d));)
        if (e->d_name[0] != '.' && n < sizeof now - 32) n += (size_t)snprintf(now + n, sizeof now - n, " %.24s", e->d_name);
    if (d) closedir(d);
    if (strcmp(now, last)) memcpy(last, now, sizeof last), vlog("audio: %s", now);
}

int main(void) {
    const char *run = env_or("TG_RUN_DIR", "."), *root = env_or("TG_RUN_ROOT", TG_PATH_RUN);
    char log[300], lock[300], status[300], card_path[300], card_lock[300];
    snprintf(log, sizeof log, "%s/game.log", run);
    snprintf(lock, sizeof lock, "%s/game.lock", run);
    snprintf(status, sizeof status, "%s/status", run);
    snprintf(card_path, sizeof card_path, "%s/%s", root, TG_FILE_OVERLAY);
    snprintf(card_lock, sizeof card_lock, "%s/%s", root, TG_FILE_OVERLAY_LOCK);
    mkdir(run, 0755);
    if (!take_or_stop(lock)) return 0;
    if (!freopen(log, "w", stderr)) return 1;
    setvbuf(stderr, NULL, _IOLBF, 0);
    struct sigaction sa = { .sa_handler = on_signal };
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    int rc = 1, locked = -1;
    tg_popup_hdr *card = NULL;
    size_t card_len = 0;
    uint32_t *px = NULL;
    static uint8_t small[T_MAX_W * T_MAX_H];
    static tracker tr;
    const char *fail = "Start failed";
    char why[200] = "see game.log";

    write_status(status, "amber", "Starting", "Waiting for the camera");
    if (drone_open(2, 30, why, sizeof why) != 0) { fail = "No video"; goto out; }
    locked = open(card_lock, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (locked < 0) { snprintf(why, sizeof why, "no overlay directory"); goto out; }
    /* core.display looks at the lock every 20 ms and holds it shared for a moment */
    int tries = 50;
    while (flock(locked, LOCK_EX | LOCK_NB) != 0) {
        if (g_stop || --tries == 0) { snprintf(why, sizeof why, "overlay in use (switch off Analog HUD)"); goto out; }
        usleep(37000);
    }
    unlink(card_path);                                     /* a previous writer's */

    game g;
    game_init(&g, (uint32_t)now_us() ^ (uint32_t)getpid());
    int card_w = 0, silent = 0;
    const uint64_t test_us = strtoull(env_or("FPV_TESTCARD_MS", "3000"), NULL, 10) * 1000u;
    uint64_t first = 0, beat = 0, busy = 0, spent[3] = { 0, 0, 0 };
    unsigned long frames = 0, tracked = 0, beat_frames = 0;
    write_status(status, "green", "Running", "Aim at an alien to shoot");
    sound_open(env_or("FPV_SND_CARDS", "/proc/asound/cards"), env_or("FPV_SND_DIR", "/dev/snd"));
    while (!g_stop) {
        dframe_t f;
        const int r = drone_next(&f, 200);
        if (r < 0) { fail = "Stopped"; snprintf(why, sizeof why, "media service died"); goto out; }
        if (r == 0) {
            if (++silent == 10 && card) {                  /* 2 s without video: take the picture down */
                munmap(card, card_len), card = NULL, card_w = 0;
                unlink(card_path);
                track_reset(&tr);
            }
            continue;
        }
        silent = 0;
        const uint64_t now = now_us();
        if (!first) first = beat = now;
        frames++;
        const bool testing = now - first < test_us;
        int w = (int)((int64_t)f.w * SCREEN_H / f.h), h = SCREEN_H;
        if (w > SCREEN_W) w = SCREEN_W;
        if (testing) w = TEST_W, h = TEST_H;
        if (w != card_w) {
            if (card) munmap(card, card_len), card = NULL;
            free(px);
            px = malloc((size_t)w * h * 4);
            game_canvas_reset();
            card = px ? card_create(card_path, w, h, &card_len) : NULL;
            if (!card) { free(f.data); snprintf(why, sizeof why, "no overlay memory"); goto out; }
            card_w = w;
            vlog("frame %dx%d, %s %dx%d", f.w, f.h, testing ? "test card" : "card", w, h);
        }
        int sw, sh;
        const int shrink = track_shrink(f.data, f.w, f.h, small, &sw, &sh);
        motion step;
        const bool known = track_step(&tr, small, sw, sh, &step);
        tracked += known;
        const uint64_t tracked_at = now_us();
        uint64_t drawn_at = tracked_at;
        if (testing) game_draw_testcard(px, w, h), tg_popup_write_card(card, px, w, 0);
        else {
            g.tracking = known;
            game_move(&g, step, (float)SCREEN_H / (float)f.h * (float)shrink, w, h);
            const unsigned shots = g.shots;
            game_step(&g, now, w, h);
            if (g.shots != shots) sound_shot(g.weapon);
            game_draw(&g, now, px, w, h);
            drawn_at = now_us();
            card_write_tiles(card, px, game_changed());
        }
        spent[0] += tracked_at - now, spent[1] += drawn_at - tracked_at, spent[2] += now_us() - drawn_at;
        const int fw = f.w, fh = f.h;
        free(f.data);
        busy += now_us() - now;
        if (now - beat >= 5000000u) {                      /* every 5 s: what the game does */
            char d[160];
            snprintf(d, sizeof d, "Frames %lu, tracked %lu, aliens %u, shots %u, kills %u", frames, tracked, g.spawned,
                     g.shots, g.kills);
            unsigned long light = 0;                        /* mean grey: 0 black .. 255 white */
            for (int i = 0; i < sw * sh; i++) light += small[i];
            vlog("%s, picture %dx%d, brightness %lu, %lu ms per frame", d, fw, fh,
                 sw && sh ? light / (unsigned long)(sw * sh) : 0, (unsigned long)(busy / 1000u / (frames - beat_frames)));
            const uint64_t n_ = (frames - beat_frames) * 1000u;
            vlog("time per frame: track %lu ms, draw %lu ms, send %lu ms", (unsigned long)(spent[0] / n_),
                 (unsigned long)(spent[1] / n_), (unsigned long)(spent[2] / n_));
            memset(spent, 0, sizeof spent);
            write_status(status, "green", "Running", d);
            probe_audio(env_or("FPV_SND_CARDS", "/proc/asound/cards"), env_or("FPV_SND_DIR", "/dev/snd"));
            beat = now, busy = 0, beat_frames = frames;
        }
    }
    rc = 0;
out:
    sound_close();
    if (rc && !g_stop) {
        vlog("%s: %s", fail, why);
        write_status(status, "red", fail, why);
        sleep(8);                                          /* long enough to read it on Home */
    }
    if (card) munmap(card, card_len);
    if (locked >= 0) { unlink(card_path); close(locked); }
    free(px);
    drone_close();
    unlink(status);
    return g_stop ? 0 : rc;
}
