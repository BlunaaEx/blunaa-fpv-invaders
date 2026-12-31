// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: where the goggles' UI lies in the display, and having it moved by core.display, for
 * which a thread stands in that does the same with the files (tinkerglass device/core/display). */
#include <assert.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "layers.c"
#include "planes.h"

static int ending;
int stopping(void) { return ending; }

static int present = 1, moves_it = 1, quit_, asked; /* atomic */
static char text[64];
static void *core_display(void *arg) {
    (void)arg;
    bool held = false;
    while (!__atomic_load_n(&quit_, __ATOMIC_ACQUIRE)) {
        usleep(20000);
        if (!__atomic_load_n(&present, __ATOMIC_ACQUIRE)) continue;
        bool now = false;
        const int fd = open("run/display/gui_hide", O_RDONLY | O_CLOEXEC);
        if (fd >= 0) {
            now = flock(fd, LOCK_SH | LOCK_NB) != 0;
            if (!now) unlink("run/display/gui_hide"); /* nobody's */
            if (now) {
                const ssize_t n = pread(fd, text, sizeof text - 1, 0);
                text[n > 0 ? n : 0] = 0;
            }
            close(fd);
        }
        if (now == held) continue;
        held = now;
        if (__atomic_load_n(&moves_it, __ATOMIC_ACQUIRE)) planes_write("planes", 2, 0);
        if (held) {
            __atomic_add_fetch(&asked, 1, __ATOMIC_RELAXED);
            const int a = open("run/display/gui_hidden", O_WRONLY | O_CREAT | O_CLOEXEC, 0644);
            assert(a >= 0);
            close(a);
        } else
            unlink("run/display/gui_hidden");
    }
    return NULL;
}
static bool nothing_left(void) {
    return access("run/display/gui_hide", F_OK) != 0 && access("run/display/gui_hidden", F_OK) != 0;
}

int main(void) {
    assert(mkdir("run", 0755) == 0 && mkdir("run/display", 0755) == 0);
    layers_start("run", "planes");
    assert(layers_ui() == -1); /* no list */
    FILE *f = fopen("planes", "w");
    assert(f && fputs("nothing known\n", f) >= 0);
    fclose(f);
    assert(layers_ui() == -1);
    planes_write("planes", 2, 1);
    assert(layers_ui() == 2);
    planes_write("planes", 1, 2);
    assert(layers_ui() == 1);
    planes_write("planes", 0, 1); /* dropped; the second display's does not count */
    assert(layers_ui() == 0);

    pthread_t t;
    assert(pthread_create(&t, NULL, core_display, NULL) == 0);
    /* moved, asked for with full visibility, and everything taken back; many times: core.display may
     * clear the file away between opening and locking it */
    for (int i = 0; i < 15; i++) {
        planes_write("planes", i % 2, 0);
        assert(layers_raise_ui() && layers_ui() == 2 && nothing_left());
    }
    assert(__atomic_load_n(&asked, __ATOMIC_RELAXED) == 15 && strstr(text, " alpha=255"));
    assert(atoi(text) == (int)getpid());

    /* it answers but the UI stays */
    __atomic_store_n(&moves_it, 0, __ATOMIC_RELEASE);
    planes_write("planes", 1, 0);
    assert(!layers_raise_ui() && layers_ui() == 1 && nothing_left());
    __atomic_store_n(&moves_it, 1, __ATOMIC_RELEASE);

    /* another program has the UI: it is left alone */
    const int other = open("run/display/gui_hide", O_RDWR | O_CREAT, 0644);
    assert(other >= 0 && flock(other, LOCK_EX) == 0 && pwrite(other, "7 alpha=0\n", 10, 0) == 10);
    planes_write("planes", 1, 0);
    assert(!layers_raise_ui());
    char kept[11] = "";
    assert(pread(other, kept, 10, 0) == 10 && !strcmp(kept, "7 alpha=0\n"));
    close(other);
    usleep(100000);

    /* nobody answers; and no waiting when the mod is being switched off */
    __atomic_store_n(&present, 0, __ATOMIC_RELEASE);
    planes_write("planes", 1, 0);
    assert(!layers_raise_ui() && nothing_left());
    ending = 1;
    assert(!layers_raise_ui() && nothing_left());
    __atomic_store_n(&quit_, 1, __ATOMIC_RELEASE);
    pthread_join(t, NULL);
    layers_start("none", "planes");
    assert(!layers_raise_ui()); /* no such directory */
    puts("layers: the UI's place read, moved by core.display, other programs left alone ok");
    return 0;
}
