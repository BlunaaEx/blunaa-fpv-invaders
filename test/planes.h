// SPDX-License-Identifier: AGPL-3.0-or-later
/* For the tests: the display's list of planes as a Goggles 3 prints it. order 0: the plane is off. */
#ifndef TEST_PLANES_H
#define TEST_PLANES_H
#include <assert.h>
#include <stdio.h>

static inline void planes_write(const char *path, int ui, int gfx1) {
    char tmp[300];
    snprintf(tmp, sizeof tmp, "%s.new", path);
    FILE *f = fopen(tmp, "w");
    assert(f);
    fputs("VOP 0 - vop_lcdc0:\n\tplane 4 - video:\n\t\tstatus   : user enabled, actually enabled, src: "
          "offline\n"
          "\t\tblending : pos: 0-0, order: 0, alpha: 255, alg: 0\n",
          f);
    for (int i = 0; i < 2; i++) {
        const int order = i ? gfx1 : ui;
        fprintf(f, "\tplane %d - gfx%d:\n", 5 + i, i);
        if (order)
            fprintf(f,
                    "\t\tstatus   : user enabled, actually enabled, src: offline\n"
                    "\t\tblending : pos: 0-0, order: %d, alpha: pixel, alg: 0\n",
                    order);
        else
            fputs("\t\tstatus   : user enabled, actually disabled, src: offline\n\t\tblending : disabled\n",
                  f);
    }
    fputs(
        "VOP 1 - vop_lcdc1:\n\tplane 5 - gfx0:\n\t\tstatus   : user enabled, actually enabled, src: offline\n"
        "\t\tblending : pos: 0-0, order: 1, alpha: pixel, alg: 0\n",
        f);
    fclose(f);
    assert(rename(tmp, path) == 0);
}
#endif
