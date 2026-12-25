// SPDX-License-Identifier: AGPL-3.0-or-later
/* Reads the overlay card as core.display does.  check_overlay FILE WIDTH [kills]
 * check_overlay FILE testcard: the small card shown first.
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
    if (!strcmp(argv[2], "testcard")) {
        assert(h.w == 640 && h.h == 360 && h.x == 640 && h.y == 360 && h.seq != 0);
        uint32_t *c = malloc(640 * 360 * 4);
        assert(c && fread(c, 4, 640 * 360, f) == 640 * 360);
        assert(c[0] == 0xFFC2255Cu && c[180 * 640 + 320] == 0xFFFFD43Bu);
        free(c);
        fclose(f);
        return 0;
    }
    const int w = atoi(argv[2]);
    assert(h.magic == TG_POPUP_MAGIC && h.w == w && h.h == 1080 && h.x == (1920 - w) / 2 && h.y == 0 && h.seq != 0);
    uint32_t *px = malloc((size_t)w * 1080 * 4);
    assert(px && fread(px, 4, (size_t)w * 1080, f) == (size_t)w * 1080);
    assert(px[540 * w + w / 2 - 24] >> 24);                 /* crosshair */
    assert(px[0] == 0);                                     /* the rest is see-through */
    /* marker boxes: left edge of the inner square of id 0 and id 2 */
    const uint32_t box0 = px[(size_t)(1080 - 100) * w + w / 2 - 134 + 26];
    const uint32_t box2 = px[(size_t)(1080 - 100) * w + w / 2 - 134 + 2 * 72 + 26];
    assert(box0 == 0xFF101418u);
    assert(box2 == (argc > 3 ? 0xFF2F9E44u : 0xFF101418u));
    if (argc > 3) {
        /* "0" lights the left column of the middle row of the digit, "1" does not */
        const uint32_t p = px[(size_t)145 * w + w / 2 - 20 + 5];
        assert(p != 0xFFFFD43Bu);
    }
    free(px);
    fclose(f);
    return 0;
}
