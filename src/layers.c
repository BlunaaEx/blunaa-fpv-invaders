// SPDX-License-Identifier: AGPL-3.0-or-later
/* See layers.h. */
#include "layers.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include "bridge.h"
#include "tg_contract.h"

#define STEP_US 20000 /* core.display looks this often */
#define STEPS   50    /* a second */

static char list[300], request[300], answer[300];

void layers_start(const char *root, const char *list_path) {
    snprintf(list, sizeof list, "%s", list_path);
    snprintf(request, sizeof request, "%s/%s", root, TG_FILE_GUI_HIDE);
    snprintf(answer, sizeof answer, "%s/%s", root, TG_FILE_GUI_HIDDEN);
}

/* The list has a block for each layer of each display; the first display's gfx0 is the UI. */
int layers_ui(void) {
    FILE *f = fopen(list, "r");
    if (!f) return -1;
    char line[200];
    bool inside = false, enabled = false, seen = false;
    int place = 0;
    while (fgets(line, sizeof line, f)) {
        const char *order;
        if (strstr(line, "plane ") && strstr(line, " - ")) {
            if (inside) break; /* the next layer */
            inside = seen = strstr(line, "gfx0") != NULL;
        } else if (inside && strstr(line, "actually enabled"))
            enabled = true;
        else if (inside && (order = strstr(line, "order: ")))
            place = atoi(order + 7);
    }
    fclose(f);
    return !seen ? -1 : enabled && place > 0 ? place : 0;
}

/* The request counts only while its file is locked. core.display removes one that nobody has locked,
 * which may happen between opening and locking it: then once more. -1: another program has it. */
static int ask(void) {
    for (int i = 0; i < 10; i++) {
        const int fd = open(request, O_RDWR | O_CREAT | O_CLOEXEC, 0666);
        if (fd < 0) return -1;
        struct stat locked, named;
        if (flock(fd, LOCK_EX | LOCK_NB) == 0) {
            if (fstat(fd, &locked) == 0 && stat(request, &named) == 0 && locked.st_ino == named.st_ino) {
                /* 255: as visible as ever, and no keys */
                char text[40];
                const int n = snprintf(text, sizeof text, "%d alpha=255\n", (int)getpid());
                if (ftruncate(fd, 0) == 0 && pwrite(fd, text, (size_t)n, 0) == n) return fd;
            }
        }
        close(fd);
        usleep(STEP_US / 2); /* core.display itself locks it for a moment to look */
    }
    return -1;
}

bool layers_raise_ui(void) {
    const int fd = ask();
    if (fd < 0) return false;
    for (int i = 0; i < STEPS && access(answer, F_OK) != 0 && !stopping(); i++) usleep(STEP_US);
    unlink(request);
    close(fd);
    for (int i = 0; i < STEPS && !stopping(); i++) {
        if (access(answer, F_OK) != 0 && layers_ui() == LAYER_UI) return true;
        usleep(STEP_US);
    }
    return false;
}
