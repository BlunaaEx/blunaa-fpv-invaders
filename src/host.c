// SPDX-License-Identifier: AGPL-3.0-or-later
/* See host.h. */
#include "host.h"
#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>
#include "bridge.h"
#include "clock.h"
#include "tg_status.h"

static volatile sig_atomic_t g_stop;
/* atomic: the camera thread reads it too */
static void on_signal(int s) {
    (void)s;
    __atomic_store_n(&g_stop, 1, __ATOMIC_RELAXED);
}
int stopping(void) { return __atomic_load_n(&g_stop, __ATOMIC_RELAXED); }

void host_catch_signals(void) {
    struct sigaction sa = { .sa_handler = on_signal };
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);
}

uint64_t now_us(void) { return clock_us(); }

/* one line to stderr, which main points at game.log */
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    flockfile(stderr); /* several threads log: whole lines */
    vfprintf(stderr, fmt, a);
    fputc('\n', stderr);
    funlockfile(stderr);
    va_end(a);
}

const char *env_or(const char *name, const char *fallback) {
    const char *v = getenv(name);
    return v && *v ? v : fallback;
}

void write_status(const char *path, const char *tone, const char *value, const char *detail) {
    static char last[512];
    char s[512];
    int n = tg_status_self(s, sizeof s); /* tinkerglass's own first lines */
    if (n < 0 || (size_t)n >= sizeof s) return;
    snprintf(s + n, sizeof s - (size_t)n, "tone=%s\nvalue=%s\ndetail=%s\n", tone, value, detail);
    if (!strcmp(s, last)) return; /* the run directory is on flash */
    if (tg_status_store(path, s) != 0)
        vlog("status not written");
    else
        memcpy(last, s, sizeof last);
}

/* The holder also takes a record lock, so that the system can name its process: the number in the
 * file may still be an earlier run's for a moment. */
static struct flock whole_file(void) { return (struct flock){ .l_type = F_WRLCK, .l_whence = SEEK_SET }; }

/* the process that holds the lock, 0 if none can be found */
static long holder(int fd) {
    for (int i = 0; i < 50; i++) { /* it may be between its two locks */
        struct flock l = whole_file();
        if (fcntl(fd, F_GETLK, &l) == 0 && l.l_type != F_UNLCK) return (long)l.l_pid;
        usleep(10000);
    }
    char b[32] = ""; /* a holder before 2.4.3: only the file */
    return pread(fd, b, sizeof b - 1, 0) > 0 ? strtol(b, NULL, 10) : 0;
}

int take_or_stop(const char *path) {
    const int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    if (fd < 0) return 0;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        const long pid = holder(fd);
        if (pid > 1) kill((pid_t)pid, SIGTERM);
        close(fd);
        return 0;
    }
    struct flock l = whole_file();
    if (fcntl(fd, F_SETLK, &l) != 0) {
        close(fd);
        return 0;
    }
    char b[32];
    const int n = snprintf(b, sizeof b, "%ld\n", (long)getpid());
    if (ftruncate(fd, 0) != 0 || pwrite(fd, b, (size_t)n, 0) != n) {
        close(fd);
        return 0;
    }
    return 1; /* fd stays open: it holds the lock */
}

void probe_audio(const char *cards, const char *dir) {
    static char last[512] = "?";
    char now[512] = "";
    size_t n = 0;
    FILE *f = fopen(cards, "r");
    if (f) {
        n = fread(now, 1, 300, f);
        fclose(f);
    }
    for (size_t i = 0; i < n; i++)
        if (now[i] == '\n') now[i] = ' ';
    n += (size_t)snprintf(now + n, sizeof now - n, "| nodes:");
    DIR *d = opendir(dir);
    for (struct dirent *e; d && (e = readdir(d));)
        if (e->d_name[0] != '.' && n < sizeof now - 32)
            n += (size_t)snprintf(now + n, sizeof now - n, " %.24s", e->d_name);
    if (d) closedir(d);
    if (strcmp(now, last) != 0) {
        memcpy(last, now, sizeof last);
        vlog("audio: %s", now);
    }
}
