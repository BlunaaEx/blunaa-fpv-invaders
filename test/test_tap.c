// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host test: pitch, roll and heading out of the flight controller's OSD messages (src/ui), and their
 * way to the game (tilt.c). The messages are made the way Betaflight makes them: the older way, a
 * clear and everything anew, and the newer one, only the cells that changed and blanks as 0.
 * DJI's own function is in a library of its own (fake_ui.c), as on the goggles.
 */
#define _GNU_SOURCE
#include <assert.h>
#include <dlfcn.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include "bridge.h"
#include "tilt.h"
#include "ui/osd_tap.c"

uint64_t now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}
static char logged[400];
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(logged, sizeof logged, fmt, a);
    va_end(a);
}

/* ---- the reader ------------------------------------------------------------------------------ */

static bool put(osd_grid *g, int row, int col, const void *text, size_t n, uint64_t now) {
    uint8_t m[80] = { 3, (uint8_t)row, (uint8_t)col, 0 };
    memcpy(m + 4, text, n);
    return osd_feed(g, m, (uint32_t)(4 + n), now);
}
static bool text(osd_grid *g, int row, int col, const char *t, uint64_t now) {
    return put(g, row, col, t, strlen(t), now);
}
static void clear(osd_grid *g, uint64_t now) {
    const uint8_t m[] = { 2 };
    assert(osd_feed(g, m, 1, now));
}

static void test_numbers(void) {
    static const struct {
        const char *text;
        int which, value; /* 0 pitch, 1 roll, 2 heading; -9999: not to be read */
    } CASE[] = {
        { "\x15 00.0", 0, 0 },
        { "\x15 02.2", 0, 22 },
        { "\x15-10.1", 0, -101 },
        { "\x14 07.9", 1, 79 },
        { "\x14-102.2", 1, -1022 },
        { "\x14 180.0", 1, 1800 },
        { "\x14 180.1", 1, -9999 },
        { "\x15 1.", 0, -9999 },
        { "\x15 12", 0, -9999 },
        { "\x15 --.-", 0, -9999 },
        { "\x15", 0, -9999 },
        { "\x60"
          "000",
          2, 0 },
        { "\x6F"
          "359",
          2, 359 },
        { "\x65"
          "360",
          2, -9999 },
        { "\x65"
          "1234",
          2, -9999 },
        { "\x65"
          "12",
          2, -9999 },
        { "\x65"
          "999",
          2, -9999 },
        { "\x65"
          "123.4",
          2, -9999 },
        { "\x70"
          "123",
          2, -9999 },
        { "X 02.2", 0, -9999 },
    };
    for (size_t i = 0; i < sizeof CASE / sizeof *CASE; i++) {
        osd_grid g = { 0 };
        assert(text(&g, 3, 10, CASE[i].text, 1000));
        const int32_t got[3] = { g.note.pitch, g.note.roll, g.note.heading };
        const bool there = CASE[i].value != -9999;
        assert(g.note.has == (there ? 1u << CASE[i].which : 0));
        assert(!there || got[CASE[i].which] == CASE[i].value);
    }
    /* at the right edge there is not enough room for a number, and nothing is read beyond it */
    osd_grid g = { 0 };
    assert(text(&g, 0, OSD_COLS - 3, "\x15 12.3", 1000) && !g.note.has);
    assert(text(&g, OSD_ROWS - 1, OSD_COLS - 6, "\x15 12.3", 1000) && g.note.has == TILT_PITCH);
    /* what is not a message of this kind */
    const uint8_t bad[][6] = {
        { 0 }, { 4 }, { 3, 1 }, { 3, OSD_ROWS, 0, 0, 'A' }, { 3, 0, OSD_COLS, 0, 'A' }, { 1, 2, 3 }
    };
    const uint32_t before = g.note.messages;
    for (int i = 0; i < 6; i++) assert(!osd_feed(&g, bad[i], i == 1 || !i ? 1 : i == 2 ? 2 : 5, 1000));
    assert(!osd_feed(&g, NULL, 4, 1000) && !osd_feed(&g, bad[0], 0, 1000) && g.note.messages == before);
}

/* a damaged number does not take the place of a good one */
static void test_damaged(void) {
    osd_grid g = { 0 };
    text(&g, 1, 5,
         "\x65"
         "271",
         1000);
    text(&g, 1, 6, "9", 2000);
    assert(g.note.has == TILT_HEADING && g.note.heading == 271); /* for a moment still the last one */
    text(&g, 1, 6, "1", 3000);
    assert(g.note.heading == 171);
}

/* everything anew each time: for a moment nothing is there, which is not the same as switched off */
static void test_whole_screens(void) {
    osd_grid g = { 0 };
    uint64_t now = 1000000;
    for (int i = 0; i < 30; i++, now += 83000) {
        char t[10];
        clear(&g, now);
        assert(!i || g.note.has == 7);
        text(&g, 1, 2, "16.2\x06", now);
        snprintf(t, sizeof t, "\x15 %02d.%d", i, i % 10);
        text(&g, 8, 5, t, now);
        snprintf(t, sizeof t, "\x14-%02d.%d", i, i % 10);
        text(&g, 9, 5, t, now);
        snprintf(t, sizeof t, "\x61%03d", i * 7);
        text(&g, 0, 25, t, now);
        text(&g, 15, 3, "LQ 99", now);
        assert(g.note.has == 7 && g.note.pitch == i * 10 + i % 10 && g.note.roll == -g.note.pitch &&
               g.note.heading == i * 7 && g.note.at == now);
    }
    /* the elements are switched off in Betaflight: gone after a while, not at once */
    for (int i = 0; i < 25; i++, now += 83000) {
        clear(&g, now);
        text(&g, 1, 2, "16.2\x06", now);
        assert((g.note.has == 0) == (i * 83000 + 83000 >= 1500000));
    }
}

/* only what changed: single digits, without the symbol, blanks as 0 */
static void test_changes(void) {
    osd_grid g = { 0 };
    uint64_t now = 1000000;
    put(&g, 8, 5,
        "\x15\0"
        "02.2",
        6, now);
    put(&g, 9, 5,
        "\x14\0"
        "10.0",
        6, now);
    assert(g.note.has == 3 && g.note.pitch == 22 && g.note.roll == 100);
    text(&g, 8, 10, "7", now += 80000);
    assert(g.note.pitch == 27);
    put(&g, 9, 6, "-", 1, now += 80000);
    assert(g.note.roll == -100);
    /* unchanged for long, while something else changes: still valid, and as of now */
    for (int i = 0; i < 60; i++) {
        text(&g, 1, 1, i & 1 ? "A" : "B", now += 100000);
        assert(g.note.has == 3 && g.note.at == now && g.note.pitch == 27);
    }
    /* the element is moved in the layout: it is found where it is now */
    clear(&g, now += 80000);
    put(&g, 2, 30,
        "\x15\0"
        "33.3",
        6, now);
    assert((g.note.has & TILT_PITCH) && g.note.pitch == 333);
}

/* ---- the radio's switches ---------------------------------------------------------------------- */

static void four(osd_grid *g, int row, int col, int trigger, int guns, uint64_t now) {
    for (int i = 0; i < 4; i++) {
        char t[8];
        snprintf(t, sizeof t, "%5d", i < 2 ? trigger : guns);
        text(g, row + i, col, t, now);
    }
}

static void test_switches(void) {
    osd_grid g = { 0 };
    uint64_t now = 1000000;
    /* somewhere in the middle it could be anything; at an end it is a switch */
    four(&g, 5, 10, 0, 0, now);
    four(&g, 5, 10, 500, -1000, now += 80000);
    assert(!g.note.has);
    four(&g, 5, 10, -1000, -1000, now += 80000);
    assert(g.note.has == TILT_TRIGGER && g.note.trigger == -1000);
    /* the older way: cleared and written anew. In between, and half written, it stays as it was */
    clear(&g, now += 80000);
    assert(g.note.has == TILT_TRIGGER && g.note.trigger == -1000);
    text(&g, 5, 10, " 1000", now);
    text(&g, 6, 10, "-1000", now);
    assert(g.note.trigger == -1000);
    four(&g, 5, 10, 1000, -1000, now += 1000);
    assert(g.note.trigger == 1000 && g.note.guns == -1000 && !(g.note.has & TILT_GUNS));
    /* they differ for longer than the writing takes: two switches, and that stays known */
    four(&g, 5, 10, 1003, -998, now += 250000);
    assert(g.note.has == (TILT_TRIGGER | TILT_GUNS) && g.note.trigger == 1003);
    four(&g, 5, 10, -1000, -1000, now += 80000);
    assert(g.note.has == (TILT_TRIGGER | TILT_GUNS));
    /* the newer way: only the cells that changed, blanks as 0; radios go a little beyond 1000 */
    put(&g, 5, 10, "\0", 1, now += 80000);
    put(&g, 6, 10, "\0", 1, now);
    assert(g.note.trigger == 1000);
    text(&g, 5, 13, "24", now += 80000);
    assert(g.note.trigger == 1000);
    text(&g, 6, 13, "24", now);
    assert(g.note.trigger == 1024);
    /* nothing changes for a second, then something else does: still there */
    text(&g, 1, 1, "LQ", now += 1000000);
    assert(g.note.has == (TILT_TRIGGER | TILT_GUNS) && g.note.trigger == 1024);
    /* taken out of the layout: let go of after a moment; and found where it is put */
    clear(&g, now += 80000);
    text(&g, 1, 1, "LQ", now += 200000);
    assert(g.note.has & TILT_TRIGGER);
    text(&g, 1, 1, "LQ", now += 100000);
    assert(!g.note.has && !g.note.trigger);
    four(&g, OSD_ROWS - 4, OSD_COLS - 5, 1000, 0, now += 80000);
    assert(g.note.has == TILT_TRIGGER && g.note.trigger == 1000 && g.note.guns == 0);
    /* what only looks like it */
    static const char *const NOT[][4] = {
        { "-1000", "-1000", "-1000", "-100A" }, { "-1000", " 1000", "-1000", "-1000" },
        { "-1000", "-1000", " 1000", "  900" }, { "-1300", "-1300", "-1300", "-1300" },
        { "-1000", "-1000", "-1000", "- 100" }, { "A1000", "A1000", " 1000", " 1000" },
        { "    -", "    -", "    -", "    -" }, { "11000", "11000", "11000", "11000" },
    };
    for (size_t i = 0; i < sizeof NOT / sizeof *NOT; i++) {
        osd_grid h = { 0 };
        for (int k = 0; k < 4; k++) text(&h, 3 + k, 20, NOT[i][k], 1000);
        assert(!h.note.has);
    }
    osd_grid h = { 0 }; /* another number right behind it, and too near the lower edge */
    four(&h, 3, 20, 1000, 1000, 1000);
    text(&h, 3, 25, "7", 1000);
    osd_grid low = { 0 };
    for (int i = 0; i < 3; i++) text(&low, OSD_ROWS - 3 + i, 5, " 1000", 1000);
    assert(!low.note.has);
}

/* ---- the way into the UI and out to the game ------------------------------------------------- */

/* what fake_ui.c got */
extern int ui_calls;
extern uint8_t ui_last[600];
extern uint32_t ui_len;

static int message_to_ui(const void *data, uint32_t len) {
    static uint32_t room[200];
    message *m = (message *)room;
    memset(room, 0xAB, sizeof room);
    m->len = len;
    memcpy(m->data, data, len);
    return DisplayPortProcess((void *)1, m, (void *)2);
}

/* sends it as another user. false: that is not possible here (only root can) */
static bool from_an_app(const tilt_note *n, const struct sockaddr_un *to, socklen_t len) {
    const pid_t child = fork();
    if (!child) {
        const int s = socket(AF_UNIX, SOCK_DGRAM, 0);
        if (setgid(10123) || setuid(10123)) _exit(2);
        _exit(sendto(s, n, sizeof *n, 0, (const struct sockaddr *)to, len) == (ssize_t)sizeof *n ? 0 : 1);
    }
    int how = 0;
    assert(child > 0 && waitpid(child, &how, 0) == child && WIFEXITED(how) && WEXITSTATUS(how) != 1);
    if (WEXITSTATUS(how)) puts("tap: another user as the sender NOT TESTED (needs root)");
    return !WEXITSTATUS(how);
}

static void test_way(void) {
    attitude a;
    const int before = ui_calls;
    /* the game does not run: the UI gets its message all the same, unchanged */
    assert(message_to_ui("\x03\x08\x05\0\x15 02.2", 10) == 77);
    assert(ui_calls == before + 1 && ui_len == 10 && !memcmp(ui_last, "\x03\x08\x05\0\x15 02.2", 10));
    assert(!tilt_latest(&a) && !a.valid);
    tilt_listen(true);
    tilt_listen(true);
    assert(tilt_counts().on);
    message_to_ui("\x03\x09\x05\0\x14 10.0", 10); /* quiet for a second after nobody was there */
    assert(!tilt_latest(&a));
    quiet_until = 0;
    message_to_ui("\x03\x09\x05\0\x14 10.1", 10);
    assert(tilt_latest(&a) && a.valid && !a.turned);
    assert(fabsf(a.pitch + .0384f) < .0001f && fabsf(a.roll - .1763f) < .0001f); /* nose up is > 0 here */
    message_to_ui("\x03\x01\x05\0\x62"
                  "090",
                  8);
    assert(tilt_latest(&a) && a.turned && fabsf(a.heading - 1.5708f) < .001f);
    assert(clock_now() - a.at < 1000000u);
    /* the same again is not sent each time */
    tilt_counts();
    for (int i = 0; i < 50; i++)
        message_to_ui("\x03\x01\x05\0\x62"
                      "090",
                      8);
    assert(tilt_latest(&a));
    const tilt_counts_t c = tilt_counts();
    assert(c.notes <= 2 && c.has == 7 && c.on);
    /* too long, empty or none at all: DJI's business only */
    static uint8_t large[600];
    large[0] = 3;
    const uint32_t messages = grid.note.messages;
    assert(message_to_ui(large, 600) == 77 && message_to_ui(large, 0) == 77);
    assert(DisplayPortProcess(NULL, NULL, NULL) == 77 && grid.note.messages == messages);
    /* another thread is in there: the message goes on without waiting */
    pthread_mutex_lock(&mu);
    assert(message_to_ui("\x02", 1) == 77 && grid.note.messages == messages);
    pthread_mutex_unlock(&mu);
    /* the radio's switches */
    switches s;
    tilt_switches(&s);
    assert(!s.there && !s.two && !s.trigger);
    for (int i = 0; i < 4; i++) {
        char m[] = "\x03\x05\x0A\0 1000";
        m[1] = (char)(5 + i);
        message_to_ui(m, 9);
    }
    tilt_switches(&s);
    assert(s.there && !s.two && s.trigger == 1000 && s.guns == 1000);
    assert(tilt_latest(&a) && a.valid && a.turned); /* and nothing of the rest is lost */
    tilt_counts();
    /* a stranger's datagrams: too short, too long, no note, numbers that cannot be */
    struct sockaddr_un to;
    const socklen_t len = tilt_address(&to);
    const tilt_note good = { .magic = TILT_MAGIC, .has = 3, .pitch = 111, .at = clock_now() };
    tilt_note bad[9];
    for (int i = 0; i < 9; i++) bad[i] = good;
    bad[0].magic = 1;
    bad[1].has = 32;
    bad[2].pitch = 1801;
    bad[3].roll = INT32_MIN;
    bad[4].heading = 360;
    bad[5].heading = -1;
    bad[6].trigger = 1251;
    bad[7].guns = -1251;
    bad[8].at = good.at + 60000000u;
    for (int i = 0; i < 9; i++)
        assert(sendto(sock, &bad[i], sizeof bad[i], 0, (struct sockaddr *)&to, len) == sizeof bad[i]);
    char large_note[sizeof good + 1] = { 0 };
    memcpy(large_note, &good, sizeof good);
    assert(sendto(sock, large_note, sizeof large_note, 0, (struct sockaddr *)&to, len) > 0);
    assert(sendto(sock, &good, 5, 0, (struct sockaddr *)&to, len) == 5);
    assert(tilt_latest(&a) && a.valid && a.pitch > -.1f);
    assert(tilt_counts().refused == 11);
    /* the same from us is believed: it was the numbers */
    assert(sendto(sock, &good, sizeof good, 0, (struct sockaddr *)&to, len) == sizeof good);
    assert(tilt_latest(&a) && fabsf(a.pitch + .1937f) < .001f && !a.turned);
    /* somebody who sends without end does not hold the game up */
    const int flood = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK, 0);
    int more = 0;
    while (more < 100 && sendto(flood, &bad[0], sizeof bad[0], 0, (struct sockaddr *)&to, len) > 0) more++;
    tilt_counts();
    assert(tilt_latest(&a) && tilt_counts().refused == (unsigned)(more < 32 ? more : 32));
    while (tilt_latest(&a) && tilt_counts().refused) {}
    close(flood);
    /* an app: what it sends is thrown away */
    assert(tilt_trusts(0, 0) && tilt_trusts(1000, 0) && tilt_trusts(1001, 1001));
    assert(!tilt_trusts(2000, 0) && !tilt_trusts(10123, 1000));
    if (from_an_app(&good, &to, len)) assert(tilt_latest(&a) && tilt_counts().refused == 1);
    /* switched off: nothing more, and the name is free for the next start */
    tilt_listen(false);
    assert(!tilt_latest(&a) && !tilt_counts().on);
    tilt_listen(true);
    assert(tilt_counts().on && !tilt_latest(&a));
    tilt_listen(false);
    /* the name is taken: said once, and the game goes on without */
    const int other = socket(AF_UNIX, SOCK_DGRAM, 0);
    assert(bind(other, (struct sockaddr *)&to, len) == 0);
    tilt_listen(true);
    assert(strstr(logged, "tilt: no readings") && !tilt_latest(&a));
    close(other);
    tilt_listen(false);
}

int main(void) {
    test_numbers();
    test_damaged();
    test_whole_screens();
    test_changes();
    test_switches();
    test_way();
    puts(
        "tap: numbers, switches, both ways Betaflight writes, DJI's message untouched, notes to the game ok");
    return 0;
}
