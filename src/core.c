// SPDX-License-Identifier: AGPL-3.0-or-later
/* See core.h. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* SCHED_RESET_ON_FORK */
#endif
#include "core.h"
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "bridge.h"

#ifndef SCHED_RESET_ON_FORK
#define SCHED_RESET_ON_FORK 0x40000000
#endif
#define NICE    (-10) /* where real time is refused; 0 is usual, less comes earlier */
#define REST_US 1000
#define THREADS 8

static int wanted;                /* atomic */
static int state = CORE_ORDINARY; /* atomic */
static int ours[THREADS];         /* atomic: ids of the threads that have the priority, 0: free */
static _Thread_local bool have;   /* this thread has asked, and it is as in state */
static pthread_once_t once = PTHREAD_ONCE_INIT;

int core_tid(void) { return (int)syscall(SYS_gettid); }

/* The kernel: a real-time thread has worked for CORE_LONGEST_US without a rest. Only calls that a signal
 * handler may make. */
static void too_long(int sig) {
    (void)sig;
    const int before = errno;
    const struct sched_param none = { 0 };
    __atomic_store_n(&state, CORE_TOO_LONG, __ATOMIC_RELEASE);
    for (int i = 0; i < THREADS; i++) {
        const int tid = __atomic_load_n(&ours[i], __ATOMIC_ACQUIRE);
        if (tid) (void)sched_setscheduler(tid, SCHED_OTHER | SCHED_RESET_ON_FORK, &none);
    }
    errno = before;
}

static void watch(void) {
    struct sigaction sa = { .sa_handler = too_long, .sa_flags = SA_RESTART };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGXCPU, &sa, NULL);
    struct rlimit r;
    if (getrlimit(RLIMIT_RTTIME, &r) != 0) return;
    r.rlim_cur = r.rlim_max == RLIM_INFINITY || r.rlim_max > CORE_LONGEST_US ? CORE_LONGEST_US : r.rlim_max;
    if (setrlimit(RLIMIT_RTTIME, &r) != 0) vlog("core: no limit for real time: %s", strerror(errno));
}

static void enlist(int from, int to) {
    for (int i = 0; i < THREADS; i++) {
        int is = from;
        if (__atomic_compare_exchange_n(&ours[i], &is, to, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return;
    }
}

static void take(void) {
    pthread_once(&once, watch);
    /* threads that this one begins later are ordinary ones */
    const struct sched_param least = { .sched_priority = sched_get_priority_min(SCHED_FIFO) };
    enlist(0, core_tid());
    have = true;
    if (sched_setscheduler(0, SCHED_FIFO | SCHED_RESET_ON_FORK, &least) == 0) {
        __atomic_store_n(&state, CORE_REAL_TIME, __ATOMIC_RELEASE);
        return;
    }
    const int why = errno;
    const bool nice = setpriority(PRIO_PROCESS, 0, NICE) == 0; /* 0: on Linux this thread alone */
    __atomic_store_n(&state, nice ? CORE_NICE : CORE_ORDINARY, __ATOMIC_RELEASE);
    static bool told; /* atomic; once is enough for all threads */
    if (!__atomic_exchange_n(&told, true, __ATOMIC_ACQ_REL))
        vlog("core: real time is not to be had (%s), %s", strerror(why),
             nice ? "but an earlier turn" : "nor an earlier turn");
}

void core_leave(void) {
    if (!have) return;
    const struct sched_param none = { 0 };
    (void)sched_setscheduler(0, SCHED_OTHER | SCHED_RESET_ON_FORK, &none);
    (void)setpriority(PRIO_PROCESS, 0, 0);
    enlist(core_tid(), 0);
    have = false;
}

void core_want(bool first) { __atomic_store_n(&wanted, first, __ATOMIC_RELEASE); }

void core_step(void) {
    const core_state now = core_how();
    if (now == CORE_TOO_LONG) {
        if (have) {
            vlog("core: a picture took more than %d ms: no longer first in this run", CORE_LONGEST_US / 1000);
            core_leave();
        }
        return;
    }
    const bool first = __atomic_load_n(&wanted, __ATOMIC_ACQUIRE);
    if (first && !have) take();
    if (!first && have) {
        core_leave();
        __atomic_store_n(&state, CORE_ORDINARY, __ATOMIC_RELEASE);
    }
    if (have && now == CORE_REAL_TIME) usleep(REST_US);
}

core_state core_how(void) { return (core_state)__atomic_load_n(&state, __ATOMIC_ACQUIRE); }

/* /proc/.../schedstat (the kernel's Documentation/scheduler/sched-stats): ns on a core, ns waiting for
 * one, turns. Kernels without it have no such file; one that does not count says 0 0 0. */
bool core_used(int tid, core_times *t) {
    char path[64];
    snprintf(path, sizeof path, "/proc/self/task/%d/schedstat", tid);
    FILE *f = tid > 0 ? fopen(path, "r") : NULL;
    if (!f) return false;
    unsigned long long worked = 0, waited = 0, turns = 0;
    const bool ok = fscanf(f, "%llu %llu %llu", &worked, &waited, &turns) == 3 && turns;
    fclose(f);
    *t = (core_times){ worked / 1000, waited / 1000 };
    return ok;
}
