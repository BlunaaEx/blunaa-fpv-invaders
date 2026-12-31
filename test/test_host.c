// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the switch-off signals the running program, whatever number the lock file shows. */
#include <assert.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "bridge.h"
#include "host.h"
#include "thread.h"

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
        } else
            assert(take_or_stop(LOCK));
        assert(write(ready[1], "r", 1) == 1);
        for (;;) pause();
    }
    char c;
    assert(read(ready[0], &c, 1) == 1);
    close(ready[0]);
    close(ready[1]);
    return pid;
}

static void ended_by_switch_off(pid_t pid) {
    int st;
    assert(waitpid(pid, &st, 0) == pid && WIFSIGNALED(st) && WTERMSIG(st) == SIGTERM);
}

static void *crash_there(void *number) {
    thread_name("other");
    raise(*(const int *)number);
    return NULL;
}

/* A log of a long game keeps its beginning and its end and stays small; every line stays whole. */
static void test_log(void) {
    const int before = dup(STDERR_FILENO);
    assert(log_to("test.log"));
    long most = 0;
    struct stat st;
    vlog("the first line");
    for (int i = 0; i < 60000; i++) {
        vlog("line %d of many, like those of a game that goes on for hours", i);
        assert(stat("test.log", &st) == 0);
        if (st.st_size > most) most = st.st_size;
    }
    vlog("the last line");
    dup2(before, STDERR_FILENO); /* what assert says is to be seen */
    assert(most > 256 * 1024 && most < 330 * 1024);
    FILE *f = fopen("test.log", "r");
    assert(f);
    char line[300], last[300] = "";
    int number, expected = 0, gaps = 0, lines = 0;
    long left_out;
    assert(fgets(line, sizeof line, f) && !strcmp(line, "the first line\n"));
    while (fgets(line, sizeof line, f)) {
        lines++;
        if (sscanf(line, "... %ld bytes left out", &left_out) == 1) {
            assert(left_out > 3000000); /* all in all, not only the last time */
            gaps++;
            expected = -1;
        } else if (sscanf(line, "line %d of many, like those of a game", &number) == 1) {
            assert(strstr(line, "for hours\n") && (expected < 0 || number == expected));
            expected = number + 1;
        } else
            assert(!strcmp(line, "the last line\n"));
        strcpy(last, line);
    }
    fclose(f);
    assert(gaps == 1 && expected == 60000 && lines > 1000 && !strcmp(last, "the last line\n"));
    /* a new one starts empty */
    assert(log_to("test.log"));
    vlog("new");
    dup2(before, STDERR_FILENO);
    close(before);
    assert(stat("test.log", &st) == 0 && st.st_size == 4);
    remove("test.log");
}

/* A crash leaves its reason in the log, and the program still ends by it. */
static void test_crash(void) {
    static const struct {
        int number;
        const char *said;
    } KIND[] = { { SIGSEGV, "signal 11 (memory)" },
                 { SIGABRT, "signal 6 (gave up)" },
                 { SIGFPE, "signal 8," } };
    for (int thread = 0; thread < 2; thread++)
        for (int i = 0; i < 3; i++) {
            const pid_t child = fork();
            assert(child >= 0);
            if (!child) {
                if (!log_to("crash.log")) _exit(9);
                host_log_crashes();
                vlog("the line before");
                host_doing("being tested");
                pthread_t other;
                if (!thread)
                    raise(KIND[i].number);
                else if (pthread_create(&other, NULL, crash_there, (void *)&KIND[i].number) == 0)
                    pthread_join(other, NULL);
                _exit(8);
            }
            int status;
            assert(waitpid(child, &status, 0) == child);
            assert(WIFSIGNALED(status) && WTERMSIG(status) == KIND[i].number);
            char text[2000] = "";
            FILE *f = fopen("crash.log", "r");
            assert(f && fread(text, 1, sizeof text - 1, f) > 0);
            fclose(f);
            assert(!strncmp(text, "the line before\ncrash: ", 23) && strstr(text, KIND[i].said));
            assert(strstr(text, "\ncrash: at ") && text[strlen(text) - 1] == '\n');
            if (thread)
                assert(strstr(text, "thread other") && !strstr(text, "while"));
            else
                assert(strstr(text, "while being tested"));
        }
    remove("crash.log");
}

int main(void) {
    remove(LOCK);
    const pid_t bystander = fork();
    if (!bystander)
        for (;;) pause();

    pid_t run = holder(0);
    FILE *f = fopen(LOCK, "r+"); /* the number of an earlier run, not yet replaced */
    assert(f);
    fprintf(f, "%ld\n", (long)bystander);
    fclose(f);
    assert(take_or_stop(LOCK) == 0);
    ended_by_switch_off(run);
    assert(waitpid(bystander, NULL, WNOHANG) == 0); /* left alone */

    run = holder(1); /* a running older version is still switched off */
    assert(take_or_stop(LOCK) == 0);
    ended_by_switch_off(run);

    assert(take_or_stop(LOCK) == 1); /* nobody there: we are the one */
    kill(bystander, SIGKILL);
    waitpid(bystander, NULL, 0);
    remove(LOCK);
    test_crash();
    test_log(); /* last: from here on vlog goes to that file */
    puts("host: switch-off, crash and log ok");
    return 0;
}
