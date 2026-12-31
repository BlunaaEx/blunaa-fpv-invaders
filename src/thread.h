// SPDX-License-Identifier: AGPL-3.0-or-later
/* The name of a thread, as a crash in it shows it in the log (host_log_crashes). */
#ifndef FPV_INVADERS_THREAD_H
#define FPV_INVADERS_THREAD_H
#include <sys/prctl.h>

/* the calling thread's; at most 15 characters */
static inline void thread_name(const char *name) { prctl(PR_SET_NAME, name); }
#endif
