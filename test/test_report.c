// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: what is written to the log. */
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "anchor.h"
#include "bridge.h"
#include "host.h"
#include "record.h"
#include "report.h"
#include "source.h"
#include "tilt.h"
#include "tilt_note.h"

static char logged[8000];
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    const size_t n = strlen(logged);
    vsnprintf(logged + n, sizeof logged - n, fmt, a);
    va_end(a);
    strncat(logged, "\n", sizeof logged - strlen(logged) - 1);
}
int stopping(void) { return 0; }
void anchor_report(void) { vlog("anchor: here"); }
const char *env_or(const char *name, const char *fallback) { return getenv(name) ? getenv(name) : fallback; }
void probe_audio(const char *cards, const char *dir) { vlog("audio: %s %s", cards, dir); }

static source_state from;
source_state source_report(void) { return from; }
static core_times camera_used = { 1000000, 2000000 }, player_used = { 500000, 100000 };
static bool told = true;
int camera_tid(void) { return 7; }
int core_tid(void) { return 8; }
bool core_used(int tid, core_times *t) {
    *t = tid == 7 ? camera_used : player_used;
    return told;
}
core_state core_how(void) { return CORE_REAL_TIME; }

static tilt_counts_t flight;
tilt_counts_t tilt_counts(void) { return flight; }

static void file(const char *path, const char *text) {
    FILE *f = fopen(path, "w");
    assert(f);
    fputs(text, f);
    fclose(f);
}

static void test_battery(void) {
    int t = -1;
    assert(!report_battery("nothing.log", &t));
    file("box.log", "no battery here, temperature:999\n");
    assert(!report_battery("box.log", &t) && t == -1);
    file("box.log", "x: 1,10,real_soc:97,bat_on_charge:1,cur:3,temperature:250,\n"
                    "x: 1,10,real_soc:96,bat_on_charge:0,cur:3,temperature:312,\nother temperature:7\n");
    assert(report_battery("box.log", &t) && t == 312); /* the last entry */
    file("box.log", "real_soc:97,temperature:none\n");
    assert(!report_battery("box.log", &t));
    /* only the end of a long log is looked at */
    FILE *f = fopen("box.log", "w");
    fputs("real_soc:97,temperature:111,\n", f);
    for (int i = 0; i < 100000; i++) fputc('.', f);
    fclose(f);
    assert(!report_battery("box.log", &t));
    f = fopen("box.log", "a");
    fputs("real_soc:97,temperature:-55,\n", f);
    fclose(f);
    assert(report_battery("box.log", &t) && t == -55);
}

static void test_shown(void) {
    unsigned long n = 7;
    assert(!report_shown("nothing", &n));
    file("planes",
         "VOP 0 - vop_lcdc0:\n\tplane 4 - video:\n\t\t frame cnt: 5, in queue: 0\n\t\t total repeat: 6\n"
         "\tplane 5 - gfx0:\n\t\t frame cnt: 90, in queue: 0, out queue: 1\n"
         "\t\t frame total drop: 0, repeat: 4, total repeat: 70937\n\tplane 6 - gfx1:\n\t\t frame cnt: 2\n");
    assert(report_shown("planes", &n) && n == 90 + 70937);
    file("planes", "\tplane 5 - gfx0:\n\t\t no input frame\n\tplane 6 - gfx1:\n\t\t frame cnt: 2, \n\t\t "
                   "total repeat: 3\n");
    assert(!report_shown("planes", &n));
}

static void test_events(void) {
    game g;
    game_init(&g, 1);
    snapshot was = report_look(&g);
    report_events(&was, &g, 1440, 1080);
    assert(!*logged); /* nothing happened */
    g.stepped = 5000000;
    g.a[0] = (g_monster){ .size = 200, .born = 5000000, .hp = 3, .kind = 1, .used = true };
    g.spawned = 1;
    g.health = 80;
    report_events(&was, &g, 1440, 1080);
    assert(
        strstr(logged, "spawn: SHOTGUN ZOMBIE (1), size 200 px on a 1440x1080 card, hp 3, weapon SHOTGUN"));
    assert(strstr(logged, "hurt: health 100 -> 80") && !strstr(logged, "kill:"));
    *logged = 0;
    was = report_look(&g);
    g.stepped = g.a[0].died = 7000000;
    g.a[0].blown = true;
    g.kills = 1;
    g.weapon = 1;
    g.ammo = 2;
    g.over_at = 7000000;
    g.score = 100;
    g.spawned = G_KINDS + 1;
    g.played = 187900000u;
    g.took_at = 7000000;
    report_events(&was, &g, 1440, 1080);
    assert(strstr(logged, "kill: SHOTGUN ZOMBIE, burst, size 200 px, 2000 ms after it appeared"));
    assert(strstr(logged, "weapon: SHOTGUN -> DOUBLE SHOTGUN (2 of 13), magazine 2"));
    assert(strstr(logged, "pick-up: ammunition") &&
           strstr(logged, "game over: kills 1, score 100, best 0; round 2, dodged 0, 187 s\n"));
    *logged = 0;
    was = report_look(&g);
    g.over_at = 0, g.dodged = 1;
    report_events(&was, &g, 1440, 1080);
    assert(strstr(logged, "dodged: a bullet") && strstr(logged, "new game: difficulty 1") &&
           !strstr(logged, "game over"));
}

/* the block holds the means and starts the counters afresh; no word in it looks like trouble */
static void test_block(void) {
    game g;
    game_init(&g, 1);
    settings set;
    settings_read(&set, NULL);
    const sighting v = { .fw = 720, .fh = 540, .light = 60, .places = 2 };
    tally t = { .first = 1000000,
                .beat = 1000000,
                .frames = 300,
                .tracked = 280,
                .since = 100,
                .age_us = 1250000,
                .follow_us = 500000,
                .draw_us = 900000,
                .send_us = 400000,
                .worst_us = 31000,
                .worst_part = { 0, 0, 31000 },
                .biggest = 222 };
    file("box.log", "real_soc:97,temperature:253,\n");
    setenv("FPV_BLACKBOX", "box.log", 1);
    setenv("FPV_DISPLAY", "planes", 1);
    file("planes", "plane 5 - gfx0:\n frame cnt: 40, \n total repeat: 1300\n");
    t.shown = 1000; /* 340 more in 3.4 s */
    record_when(set.record);
    *logged = 0;
    static follower f;
    trigger finger = { .pulls = 5, .swaps = 2 };
    f.level.now = (horizon){ 134, 0 };
    report_block(&t, 4400000, &g, &v, 42000, &set, &f, &finger);
    assert(strstr(logged, "tilt: used 0, OSD messages 0, readings 0, pitch 0, roll 0, heading 0 in the OSD"));
    assert(strstr(logged, "horizon: from the drone 0, 134 px below the crosshair, lean 0 degrees"));
    assert(!strstr(logged, "horizon: pitch"));
    assert(strstr(logged,
                  "source: automatic, pictures from the service, 12.5 ms on the screen when taken over; "
                  "the service has them not measured (0 found on both), changed 0 times\n"));
    assert(!strstr(logged, "core: ")); /* only from the second time on: it is a difference */
    assert(strstr(logged,
                  "trigger: by a switch 0, in the OSD 0, weapon by a switch 0; pulled 5 times, weapon "
                  "changed 2; notes thrown away 0"));
    assert(!finger.pulls && !finger.swaps);
    assert(strstr(
        logged, "ground: used 1, looked for 0 times, found 0, patches taken 0, moved the monster by 0.0 px"));
    assert(strstr(logged, "light: used 1, blue 0, green 0, red 0 of 16; walking 0"));
    f.under.looked = 90, f.under.found = 80, f.under.taken = 7, f.under.moved = 120;
    assert(strstr(logged, "Frames 300, tracked 280") && strstr(logged, "34 ms per frame"));
    assert(strstr(logged, "track 5 ms, draw 9 ms, send 4 ms; delay 42 ms; views 2"));
    assert(strstr(logged,
                  "worst frame: draw and send 31 ms (draw 0, plane 0, card 31); largest monster 222 px"));
    assert(strstr(logged, "screen: 100.0 pictures a second, the goggles' UI at place"));
    assert(strstr(logged,
                  "recording: with the DVR, SD card 0; newest video none, 0 kB, growing 0; sound files 0, "
                  "now none, 0 s, sounds left out 0"));
    assert(strstr(logged, "anchor: here") && strstr(logged, "battery 25.3 C"));
    static const char *const MARKED[] = {
        "error", "fail", "refus", "cannot", "warn", "weak", "stale", "retry"
    };
    for (size_t i = 0; i < sizeof MARKED / sizeof *MARKED; i++) assert(!strstr(logged, MARKED[i]));
    assert(t.frames == 300 && t.first == 1000000 && t.beat == 4400000 && !t.since && !t.draw_us &&
           !t.worst_us);
    setenv("FPV_BLACKBOX", "nothing.log", 1);
    *logged = 0;
    flight = (tilt_counts_t){ .on = true,
                              .notes = 55,
                              .messages = 900,
                              .has = TILT_PITCH | TILT_ROLL | TILT_TRIGGER | TILT_GUNS,
                              .refused = 3 };
    set.trigger = 1;
    from = (source_state){ .display = true, .measured = true, .late_us = 8300, .pairs = 40, .switches = 1 };
    camera_used = (core_times){ 1600000, 2900000 };
    player_used = (core_times){ 700000, 150000 };
    f.level = (horizon_state){ .now = { -20, .35f },
                               .real = true,
                               .last = { .pitch = -.2618f, .roll = .3491f },
                               .delay = 3,
                               .gain = 1.21f,
                               .turn_seen = 1.32f };
    /* no picture since: nothing is divided by 0 */
    report_block(&t, 9400000, &g, &v, 42000, &set, &f, &finger);
    assert(strstr(logged, "0 ms per frame") && strstr(logged, "battery temperature unknown"));
    assert(
        strstr(logged, "tilt: used 1, OSD messages 900, readings 55, pitch 1, roll 1, heading 0 in the OSD"));
    assert(strstr(logged,
                  "pictures from the display, 0.0 ms on the screen when taken over; the service has them "
                  "8.3 ms after the display (40 found on both), changed 1 times"));
    assert(strstr(logged, "trigger: by a switch 1, in the OSD 1, weapon by a switch 1;") &&
           strstr(logged, "notes thrown away 3"));
    assert(!strstr(logged, "core: ")); /* no picture since the last time */
    assert(strstr(logged, "horizon: from the drone 1, -20 px below the crosshair, lean 20 degrees"));
    assert(strstr(logged,
                  "horizon: pitch -15.0, roll 20.0; readings 60 ms late; the tracker sees 1.21 of a tilt, "
                  "1.32 of a turn, 0.00 of a roll"));
    assert(strstr(logged,
                  "looked for 90 times, found 80, patches taken 7, moved the monster by 1.5 px a picture"));
    assert(!f.under.looked && !f.under.found && f.under.moved == 0); /* counted afresh */
    for (size_t i = 0; i < sizeof MARKED / sizeof *MARKED; i++) assert(!strstr(logged, MARKED[i]));
    /* 100 pictures later: what the threads worked and waited for each */
    *logged = 0;
    camera_used = (core_times){ 2200000, 3800000 };
    player_used = (core_times){ 1000000, 250000 };
    t.since = 100;
    snprintf(from.trouble, sizeof from.trouble, "why");
    report_block(&t, 14400000, &g, &v, 42000, &set, &f, &finger);
    assert(strstr(logged,
                  "core: real time; per picture: following worked 6.0 ms and waited 9.0, drawing worked "
                  "3.0 and waited 1.0"));
    assert(strstr(logged, "changed 1 times; no display: why"));
    *logged = 0;
    told = false;
    report_block(&t, 19400000, &g, &v, 42000, &set, &f, &finger);
    assert(strstr(logged, "core: real time; work and waiting are not told by the kernel"));
}

int main(void) {
    test_battery();
    test_shown();
    test_events();
    test_block();
    puts("report: battery, events and the regular lines ok");
    return 0;
}
