// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the overlay card file (overlay.c): claim, create, resize, take down, close. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "overlay.h"

int stopping(void) { return 0; }

static long size_of(const char *p) { struct stat s; return stat(p, &s) ? -1 : (long)s.st_size; }

static tg_popup_hdr head_of(const char *p) {
    tg_popup_hdr h;
    FILE *f = fopen(p, "r");
    assert(f && fread(&h, sizeof h, 1, f) == 1);
    fclose(f);
    return h;
}

int main(void) {
    char why[100] = "";
    overlay o = OVERLAY_NONE;
    assert(!overlay_claim(&o, "none/card", "none/lock", why, sizeof why) && !strcmp(why, "no overlay directory"));
    overlay_close(&o);

    FILE *f = fopen("card", "w");                     /* a previous writer's */
    assert(f);
    fclose(f);
    o = (overlay)OVERLAY_NONE;
    assert(overlay_claim(&o, "card", "lock", why, sizeof why) && access("card", F_OK) != 0);

    assert(overlay_resize(&o, 640, 360) && o.w == 640 && o.px && o.hdr);
    tg_popup_hdr h = head_of("card");
    assert(h.magic == TG_POPUP_MAGIC && h.w == 640 && h.h == 360 && h.x == 640 && h.y == 360);
    assert(size_of("card") == (long)(sizeof h + 640 * 360 * 4) && access("card.new", F_OK) != 0);

    assert(overlay_resize(&o, 1440, 1080));
    h = head_of("card");
    assert(h.w == 1440 && h.x == 240 && h.y == 0);

    overlay_take_down(&o);
    assert(!o.hdr && o.w == 0 && access("card", F_OK) != 0);
    overlay_take_down(&o);                            /* twice is harmless */
    assert(overlay_resize(&o, 1440, 1080) && access("card", F_OK) == 0);

    /* a second program finds the card in use and must leave it alone (takes about 2 s) */
    overlay other = OVERLAY_NONE;
    assert(!overlay_claim(&other, "card", "lock", why, sizeof why) && strstr(why, "overlay in use"));
    overlay_close(&other);
    assert(access("card", F_OK) == 0);

    overlay_close(&o);
    assert(o.lock == -1 && !o.px && access("card", F_OK) != 0);
    puts("overlay: claim, resize, take down and close ok");
    return 0;
}
