// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host test: coming first on the processor (core.h). Where the machine refuses real time, as most do to
 * ordinary users, the way without it is tested instead, and the test says which it was.
 */
#define _GNU_SOURCE
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>
#include "core.h"
#include "bridge.h"

static char logged[2000];
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    const size_t n = strlen(logged);
    vsnprintf(logged + n, sizeof logged - n, fmt, a);
    va_end(a);
}

static int policy(void) { return sched_getscheduler(0) & ~SCHED_RESET_ON_FORK; }
static uint64_t cpu_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}
static void work(uint64_t us) {
    const uint64_t end = cpu_us() + us;
    while (cpu_us() < end) {}
}

static void *child(void *arg) {
    *(int *)arg = policy();
    return NULL;
}

/* as wanted, taken and given back; threads begun meanwhile are ordinary ones */
static bool test_take(void) {
    core_step();
    assert(core_how() == CORE_ORDINARY && policy() == SCHED_OTHER);
    core_want(true);
    assert(policy() == SCHED_OTHER); /* only when the thread itself comes by */
    core_step();
    const core_state how = core_how();
    if (how == CORE_REAL_TIME) {
        struct sched_param p;
        sched_getparam(0, &p);
        assert(policy() == SCHED_FIFO && p.sched_priority == sched_get_priority_min(SCHED_FIFO));
        struct rlimit r;
        assert(getrlimit(RLIMIT_RTTIME, &r) == 0 && r.rlim_cur == CORE_LONGEST_US);
    } else
        assert(policy() == SCHED_OTHER && strstr(logged, "real time is not to be had"));
    if (how == CORE_NICE) assert(getpriority(PRIO_PROCESS, 0) < 0);
    int inherited = -1;
    pthread_t t;
    assert(pthread_create(&t, NULL, child, &inherited) == 0 && pthread_join(t, NULL) == 0);
    assert(inherited == SCHED_OTHER);
    /* resting is short, and does not add up to anything */
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    for (int i = 0; i < 10; i++) core_step();
    clock_gettime(CLOCK_MONOTONIC, &b);
    const double ms = (double)(b.tv_sec - a.tv_sec) * 1e3 + (double)(b.tv_nsec - a.tv_nsec) / 1e6;
    assert(how == CORE_REAL_TIME ? ms >= 9 && ms < 200 : ms < 50);
    core_want(false);
    core_step();
    assert(core_how() == CORE_ORDINARY && policy() == SCHED_OTHER && getpriority(PRIO_PROCESS, 0) == 0);
    core_leave(); /* nothing to give back */
    core_want(true);
    core_step();
    core_leave();
    assert(policy() == SCHED_OTHER);
    return how == CORE_REAL_TIME;
}

/* a thread that works on without a rest loses it, and all others with it */
static void *second(void *arg) {
    int *stage = arg;
    core_step();
    __atomic_store_n(stage, 1, __ATOMIC_RELEASE);
    while (__atomic_load_n(stage, __ATOMIC_ACQUIRE) == 1) usleep(1000);
    assert(policy() == SCHED_OTHER);
    core_step();
    return NULL;
}
static void test_too_long(bool real) {
    int stage = 0;
    pthread_t t;
    core_want(true);
    core_step();
    assert(pthread_create(&t, NULL, second, &stage) == 0);
    while (!__atomic_load_n(&stage, __ATOMIC_ACQUIRE)) usleep(1000);
    if (real)
        work(1700000); /* the kernel looks once a second */
    else
        raise(SIGXCPU);
    assert(core_how() == CORE_TOO_LONG && policy() == SCHED_OTHER);
    __atomic_store_n(&stage, 2, __ATOMIC_RELEASE);
    pthread_join(t, NULL);
    core_step();
    core_step();
    assert(core_how() == CORE_TOO_LONG && policy() == SCHED_OTHER); /* not again in this run */
    assert(strstr(logged, "no longer first in this run"));
}

static void test_used(void) {
    core_times a, b;
    if (!core_used(core_tid(), &a)) {
        puts("core: work and waiting NOT TESTED (the kernel does not tell)");
        return;
    }
    work(30000);
    usleep(20000); /* resting is neither */
    assert(core_used(core_tid(), &b));
    assert(b.worked_us - a.worked_us >= 25000 && b.waited_us >= a.waited_us);
    assert(!core_used(0, &a) && !core_used(-1, &a) && !core_used(999999999, &a));
}

int main(void) {
    const bool real = test_take();
    test_used();
    test_too_long(real);
    printf("core: taken, given back, lost after too long (%s), work and waiting ok\n",
           real ? "real time" : "without real time");
    return 0;
}
