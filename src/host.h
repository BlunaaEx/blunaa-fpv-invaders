// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The mod as a process on the goggles: signals, single instance, status for the Home page, log
 * helpers. now_us, vlog and stopping are declared in bridge.h, because drone.c needs them too.
 */
#ifndef FPV_INVADERS_HOST_H
#define FPV_INVADERS_HOST_H
#include <stdbool.h>

/* SIGTERM and SIGINT make stopping() true. */
void host_catch_signals(void);

/* From now on a crash leaves its reason in the log before the program ends as it would have: the signal,
 * the thread, what that was doing, and places in the program as offsets from its beginning. */
void host_log_crashes(void);

/* What the main thread is doing, for host_log_crashes; a text that stays. The other threads have names
 * (thread.h). */
void host_doing(const char *what);

/* The environment variable, or fallback when it is unset or empty. */
const char *env_or(const char *name, const char *fallback);

/* vlog writes to this file from now on, a new one. It never grows much beyond 256 KB: then its middle is
 * taken out. false: it cannot be opened. */
bool log_to(const char *path);

/* Writes the status file the menu and Home show, if it differs from what was last written.
 * tone: "green", "amber" or "red". */
void write_status(const char *path, const char *tone, const char *value, const char *detail);

/* The menu starts the program again to switch the mod off. 1: we are the only one and hold the
 * lock until we exit. 0: a running instance was asked to stop (or the lock cannot be used). */
int take_or_stop(const char *path);

/* Which sound devices the goggles show, logged when it changes (headphones on USB-C). Read only. */
void probe_audio(const char *cards, const char *dir);
#endif
