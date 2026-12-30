// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the file with the highest scores. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "best.h"

static void file(const char *text) {
    FILE *f = fopen("best.txt", "w");
    assert(f);
    fputs(text, f);
    fclose(f);
}

int main(void) {
    unsigned best[G_LEVELS] = { 1, 2, 3 };
    unlink("best.txt");
    best_read("best.txt", best);
    assert(!best[0] && !best[1] && !best[2]); /* no file yet */

    const unsigned want[G_LEVELS] = { 120, 8458, 999999999 };
    assert(best_write("best.txt", want) && access("best.txt.new", F_OK) != 0);
    best_read("best.txt", best);
    assert(!memcmp(best, want, sizeof best));

    /* what is damaged or unknown counts as nothing, the rest is kept */
    file("easy 12\nnormal -5\nhard 7x\ninsane 9\n\nnonsense\n");
    best_read("best.txt", best);
    assert(best[G_EASY] == 12 && !best[G_NORMAL] && !best[G_HARD]);
    file("hard 99999999999999999999\nnormal 3");
    best_read("best.txt", best);
    assert(!best[G_EASY] && best[G_NORMAL] == 3 && !best[G_HARD]);

    /* it cannot be written: said so, and nothing is left behind */
    assert(!best_write("no/such/directory/best.txt", want));
    assert(mkdir("taken", 0755) == 0 && mkdir("taken/x", 0755) == 0);
    assert(!best_write("taken", want) && access("taken.new", F_OK) != 0);
    puts("best: scores are kept, damaged files are survived ok");
    return 0;
}
