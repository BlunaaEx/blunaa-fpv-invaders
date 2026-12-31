// SPDX-License-Identifier: AGPL-3.0-or-later
/* See host.h. */
#include "host.h"
#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <ucontext.h>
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

/* ---- a crash ---------------------------------------------------------------------------------- */

static const char *volatile doing = "starting"; /* the main thread */
void host_doing(const char *what) { doing = what; }

/* the first byte of the program in memory, set by the linker */
extern const char __executable_start[] __attribute__((weak));

/* Only what is allowed in a signal handler: no stdio, no locks, no memory. */
static void say(const char *t) {
    size_t n = 0;
    while (t[n]) n++;
    if (write(STDERR_FILENO, t, n) < 0) return; /* nothing else can be done */
}

static void say_number(uintptr_t v, unsigned base) {
    char t[24];
    int at = sizeof t - 1;
    t[at] = 0;
    do t[--at] = "0123456789abcdef"[v % base], v /= base;
    while (v);
    if (base == 16) say("0x");
    say(t + at);
}

/* a place in the program as its offset, which is the same in every run; one in a library as it is */
static void say_place(uintptr_t at) {
    const uintptr_t start = (uintptr_t)__executable_start;
    const bool ours = start && at >= start && at - start < 16u << 20;
    say(ours ? " +" : " ");
    say_number(ours ? at - start : at, 16);
}

#ifdef __aarch64__
/* The callers, by the chain of frame pointers on the stack. It is followed only upwards and in small
 * steps: a broken one must not lead astray. */
static void say_callers(uintptr_t frame) {
    for (int i = 0; i < 16 && frame && frame % sizeof frame == 0; i++) {
        const uintptr_t *const f = (const uintptr_t *)frame; /* NOLINT(performance-no-int-to-ptr) */
        if (f[1]) say_place(f[1]);
        if (f[0] <= frame || f[0] - frame > 1u << 20) break;
        frame = f[0];
    }
}
#endif

static void on_crash(int number, siginfo_t *info, void *context) {
    const ucontext_t *const c = context;
    char thread[17] = "";
    prctl(PR_GET_NAME, thread);
    say("crash: signal ");
    say_number((uintptr_t)number, 10);
    say(number == SIGSEGV || number == SIGBUS ? " (memory)" : number == SIGABRT ? " (gave up)" : "");
    say(", address ");
    say_number((uintptr_t)info->si_addr, 16);
    say(", thread ");
    say(thread);
    if (syscall(SYS_gettid) == getpid()) {
        say(", while ");
        say(doing);
    }
    say("\ncrash: at");
#if defined __aarch64__
    say_place(c->uc_mcontext.pc);
    say_place(c->uc_mcontext.regs[30]);
    say_callers(c->uc_mcontext.regs[29]);
#elif defined __x86_64__
    say_place((uintptr_t)c->uc_mcontext.gregs[16]); /* REG_RIP */
#else
    (void)c;
#endif
    say("\n");
    /* SA_RESETHAND: the signal now does what it always did, so that the system sees the crash */
    raise(number);
}

void host_log_crashes(void) {
    static char stack[64 * 1024]; /* its own: the crash may be a full stack */
    const stack_t other = { .ss_sp = stack, .ss_size = sizeof stack };
    sigaltstack(&other, NULL);
    struct sigaction sa = { .sa_sigaction = on_crash, .sa_flags = SA_SIGINFO | SA_RESETHAND | SA_ONSTACK };
    static const int SIGNALS[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT };
    for (size_t i = 0; i < sizeof SIGNALS / sizeof *SIGNALS; i++) sigaction(SIGNALS[i], &sa, NULL);
}

/* ---- the log --------------------------------------------------------------------------------- */

/* Where the log stops growing. It is on the goggles' flash and a flight may be long; the beginning
 * (versions, settings, what was found) and the latest part say most. */
#define LOG_MOST (256 * 1024)
#define LOG_PART (64 * 1024) /* kept of each */

static pthread_mutex_t log_mu = PTHREAD_MUTEX_INITIALIZER; /* for the next four, after log_to */
static bool log_file;                                      /* stderr is the file of log_to */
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

/* Takes the middle out of a log that has become too long. Called with log_mu held. */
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
    pthread_mutex_lock(&log_mu); /* several threads log: whole lines */
    const int n = vfprintf(stderr, fmt, a);
    fputc('\n', stderr);
    if (log_file && n > 0 && (log_unlooked += n + 1) >= LOG_PART) {
        log_unlooked = 0;
        log_shorten();
    }
    pthread_mutex_unlock(&log_mu);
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
