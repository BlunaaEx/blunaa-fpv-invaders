// SPDX-License-Identifier: AGPL-3.0-or-later
/* Reads the overlay card as core.display does.  check_overlay FILE WIDTH [kills]
 * kills: the yellow score digit must show 1 or more. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tg_popup.h"

int main(int argc, char **argv) {
    assert(argc >= 3);
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    tg_popup_hdr h;
    assert(fread(&h, sizeof h, 1, f) == 1);
    const int w = atoi(argv[2]);
    assert(h.magic == TG_POPUP_MAGIC && h.w == w && h.h == 1080 && h.x == (1920 - w) / 2 && h.y == 0 && h.seq != 0);
    uint32_t *px = malloc((size_t)w * 1080 * 4);
    assert(px && fread(px, 4, (size_t)w * 1080, f) == (size_t)w * 1080);
    assert(px[540 * w + w / 2 - 16] >> 24);                 /* crosshair */
    assert(px[0] == 0);                                     /* the rest is see-through */
    if (argc > 3) {
        /* "0" lights the left column of the middle row of the digit, "1" does not */
        const uint32_t p = px[(size_t)145 * w + w / 2 - 20 + 5];
        assert(p != 0xFFFFD43Bu);
    }
    free(px);
    fclose(f);
    return 0;
}
