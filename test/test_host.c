// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the switch-off signals the running program, whatever number the lock file shows. */
#include <assert.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <unistd.h>
#include "host.h"

#define LOCK "test.lock"

/* a child that holds the lock the way the program does (old: as before 2.4.3, flock only) */
static pid_t holder(int old) {
    int ready[2];
    assert(pipe(ready) == 0);
    const pid_t pid = fork();
    assert(pid >= 0);
    if (!pid) {
        if (old) {
            const int fd = open(LOCK, O_RDWR | O_CREAT, 0644);
            assert(fd >= 0 && flock(fd, LOCK_EX) == 0 && ftruncate(fd, 0) == 0);
            dprintf(fd, "%ld\n", (long)getpid());
        } else assert(take_or_stop(LOCK));
        assert(write(ready[1], "r", 1) == 1);
        for (;;) pause();
    }
    char c;
    assert(read(ready[0], &c, 1) == 1);
    close(ready[0]), close(ready[1]);
    return pid;
}

static void ended_by_switch_off(pid_t pid) {
    int st;
    assert(waitpid(pid, &st, 0) == pid && WIFSIGNALED(st) && WTERMSIG(st) == SIGTERM);
}

int main(void) {
    remove(LOCK);
    const pid_t bystander = fork();
    if (!bystander) for (;;) pause();

    pid_t run = holder(0);
    FILE *f = fopen(LOCK, "r+");                 /* the number of an earlier run, not yet replaced */
    assert(f);
    fprintf(f, "%ld\n", (long)bystander);
    fclose(f);
    assert(take_or_stop(LOCK) == 0);
    ended_by_switch_off(run);
    assert(waitpid(bystander, NULL, WNOHANG) == 0);          /* left alone */

    run = holder(1);                             /* a running older version is still switched off */
    assert(take_or_stop(LOCK) == 0);
    ended_by_switch_off(run);

    assert(take_or_stop(LOCK) == 1);             /* nobody there: we are the one */
    kill(bystander, SIGKILL);
    waitpid(bystander, NULL, 0);
    remove(LOCK);
    puts("host: switch-off ok");
    return 0;
}
