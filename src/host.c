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
#include <sys/stat.h>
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

/* ---- the log --------------------------------------------------------------------------------- */

/* Where the log stops growing. It is on the goggles' flash and a flight may be long; the beginning
 * (versions, settings, what was found) and the latest part say most. */
#define LOG_MOST (256 * 1024)
#define LOG_PART (64 * 1024) /* kept of each */

static bool log_file;     /* stderr is the file of log_to */
static long log_unlooked; /* bytes written since its size was last looked at */
static long log_missing;  /* taken out of it so far, bytes */
static off_t log_head;    /* where its beginning ends, once something has been taken out */

bool log_to(const char *path) {
    /* "w+": log_shorten reads it too */
    if (!freopen(path, "w+", stderr)) return false;
    setvbuf(stderr, NULL, _IOLBF, 0);
    const int fd = fileno(stderr), flags = fcntl(fd, F_GETFL);
    /* always at the end, wherever that has moved to; a log that cannot be shortened is still one */
    log_file = flags >= 0 && fcntl(fd, F_SETFL, flags | O_APPEND) == 0;
    log_unlooked = log_missing = 0;
    log_head = 0;
    return true;
}

/* Takes the middle out of a log that has become too long. Called with stderr locked. */
static void log_shorten(void) {
    static char part[LOG_PART + 1];
    const int fd = fileno(stderr);
    struct stat st;
    if (fflush(stderr) || fstat(fd, &st) || st.st_size <= LOG_MOST) return;
    /* whole lines: the beginning ends with one, the end starts with one */
    ssize_t n;
    if (!log_head) {
        n = pread(fd, part, LOG_PART, 0);
        while (n > 0 && part[n - 1] != '\n') n--;
        log_head = n > 0 ? n : 0;
    }
    n = pread(fd, part, LOG_PART, st.st_size - LOG_PART);
    if (!log_head || n <= 0) return;
    part[n] = 0;
    const char *tail = strchr(part, '\n');
    if (!tail || ftruncate(fd, log_head)) return;
    tail++;
    log_missing += (long)(st.st_size - log_head - (part + n - tail));
    fprintf(stderr, "... %ld bytes left out here ...\n", log_missing);
    fwrite(tail, 1, (size_t)(part + n - tail), stderr);
    fflush(stderr);
}

/* one line to stderr, which main points at game.log */
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    flockfile(stderr); /* several threads log: whole lines */
    const int n = vfprintf(stderr, fmt, a);
    fputc('\n', stderr);
    if (log_file && n > 0 && (log_unlooked += n + 1) >= LOG_PART) {
        log_unlooked = 0;
        log_shorten();
    }
    funlockfile(stderr);
    va_end(a);
}

/* ---- helpers --------------------------------------------------------------------------------- */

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
