// SPDX-License-Identifier: AGPL-3.0-or-later
/* The highest score of each difficulty, kept in a small text file on the goggles. */
#ifndef FPV_INVADERS_BEST_H
#define FPV_INVADERS_BEST_H
#include <stdbool.h>
#include "game.h"

/* What the file says; 0 for a level it does not name, or without a file. */
void best_read(const char *path, unsigned best[G_LEVELS]);
/* Writes all of them. false: it did not work, and an earlier file is unchanged. */
bool best_write(const char *path, const unsigned best[G_LEVELS]);
#endif
