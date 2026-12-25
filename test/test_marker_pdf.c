// SPDX-License-Identifier: AGPL-3.0-or-later
/* The markers on the printable sheet must be ones the game reads: page 1..4 of the PDF carry
 * ids 0..3. argv: those four page images (PGM P5), in order. The search wants a stride of 480. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ar_tags.h"
#define G_MARKERS 4
#define G_HALF_STRIDE 480
#define G_HALF_H 300

int main(int argc, char **argv) {
    const int want[G_MARKERS] = { 0, 1, 2, 3 };
    static uint8_t img[G_HALF_STRIDE * G_HALF_H];
    assert(argc == G_MARKERS + 1);
    for (int a = 1; a < argc; a++) {
        FILE *f = fopen(argv[a], "rb");
        int w, h, max;
        assert(f && fscanf(f, "P5 %d %d %d", &w, &h, &max) == 3 && max == 255);
        assert(w <= G_HALF_STRIDE && h <= G_HALF_H);
        fgetc(f);
        memset(img, 255, sizeof img);
        for (int y = 0; y < h; y++) assert(fread(img + y * G_HALF_STRIDE, 1, (size_t)w, f) == (size_t)w);
        fclose(f);
        const ar_img im = { img, w, h, G_HALF_STRIDE };
        ar_tag t[G_MARKERS];
        const int n = ar_tags_search(&im, NULL, want, G_MARKERS, t, G_MARKERS);
        if (n != 1 || t[0].id != a - 1) { printf("FAIL marker sheet page %d: n=%d id=%d\n", a, n, n ? t[0].id : -1); return 1; }
    }
    puts("marker sheet: pages 1 to 4 read as ids 0 to 3");
    return 0;
}
