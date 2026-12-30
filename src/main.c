// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * fpv_invaders: started from the goggles' menu, and stopped by choosing it again.
 * Camera picture -> how it moved -> game -> overlay card over the live picture.
 *
 * This file only puts the parts together: start-up, the loop over the pictures, the report every
 * five seconds and the shut-down. Map of the parts: docs/ARCHITECTURE.md.
 *
 * Environment: TG_RUN_DIR (own files), TG_RUN_ROOT (tinkerglass run directory), TG_CONFIG_FILE
 * (settings), TG_DATA_DIR (music.wav; TG_RUN_DIR without it). For tests: FPV_TESTCARD_MS,
 * FPV_SND_CARDS, FPV_SND_DIR, FPV_MUSIC (another music file).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "art.h"
#include "bridge.h"
#include "camera.h"
#include "card_write.h"
#include "frame.h"
#include "game.h"
#include "host.h"
#ifdef FPV_LAB                           /* the Lab variant, lab/mod.json */
#include "lab.h"
#endif
#include "overlay.h"
#include "render.h"
#include "settings.h"
#include "sound.h"
#include "tg_contract.h"
#include "tg_popup.h"

#define TEST_W 640                       /* size of the test card shown first */
#define TEST_H 360
#define REPORT_US 5000000u

/* hands the settings to the parts that use them */
static void apply_settings(const settings *set, game *g) {
    camera_configure(set->lens, set->memory);
    g->k1 = (float)set->lens / 100.0f;
    g->small_gun = set->small_gun;
    g->turning = set->turning;
    g->max_share = set->monster_size < 100 ? (float)set->monster_size / 100.0f : 0;
    g->led = set->predict;
    g->soft = set->soft;
    g->coarse = set->coarse;
    sound_volume(set->volume);
    sound_music(set->music);
#ifdef FPV_LAB
    lab_apply(set, g);
#endif
}

/* what the game had before a step, to tell the log what happened in it */
typedef struct { unsigned spawned, kills, shots; int weapon, health; uint64_t took_at, over_at; } before;

static before look(const game *g) {
    return (before){ g->spawned, g->kills, g->shots, g->weapon, g->health, g->took_at, g->over_at };
}

/* one line per event: everything needed to judge the pictures and the rules afterwards */
static void tell(const before *b, const game *g, int w, int h) {
    if (g->spawned > b->spawned)
        for (int i = 0; i < G_ALIENS; i++)
            if (g->a[i].used && !g->a[i].died && g->a[i].born == g->stepped) {
                const g_kind *k = &G_KIND[g->a[i].kind];
                vlog("spawn: %s (%d), size %d px on a %dx%d card, hp %d, weapon %s", k->name, g->a[i].kind,
                     (int)g->a[i].size, w, h, g->a[i].hp, G_ARMS[g->weapon].name);
            }
    if (g->kills > b->kills)
        for (int i = 0; i < G_ALIENS; i++)
            if (g->a[i].used && g->a[i].died == g->stepped)
                vlog("kill: %s, %s, size %d px, %u ms after it appeared, shots so far %u", G_KIND[g->a[i].kind].name,
                     g->a[i].blown ? "burst" : "burnt", (int)g->a[i].size,
                     (unsigned)((g->a[i].died - g->a[i].born) / 1000u), g->shots);
    if (g->weapon != b->weapon)
        vlog("weapon: %s -> %s (%d of %d), magazine %d", G_ARMS[b->weapon].name, G_ARMS[g->weapon].name, g->weapon + 1,
             G_WEAPONS, g->ammo);
    if (g->took_at != b->took_at && g->took_at)
        vlog("pick-up: %s, health %d", g->took_health ? "health" : "ammunition", g->health);
    if (g->health < b->health) vlog("hurt: health %d -> %d", b->health, g->health);
    if (g->over_at != b->over_at) vlog("%s: kills %u, score %u", g->over_at ? "game over" : "new game", g->kills, g->score);
}

/* memory held and the warmest sensor, as far as the system tells */
static void report_machine(void) {
    unsigned long rss = 0;
    char line[128];
    FILE *f = fopen("/proc/self/status", "r");
    while (f && fgets(line, sizeof line, f))
        if (sscanf(line, "VmRSS: %lu", &rss) == 1) break;
    if (f) fclose(f);
    long warmest = 0;
    int sensors = 0;
    for (int i = 0; i < 24; i++) {
        char path[80];
        long t = 0;
        snprintf(path, sizeof path, "/sys/class/thermal/thermal_zone%d/temp", i);
        if (!(f = fopen(path, "r"))) continue;
        if (fscanf(f, "%ld", &t) == 1) sensors++, warmest = t > warmest ? t : warmest;
        fclose(f);
    }
    vlog("machine: memory %lu kB, warmest sensor %ld (of %d, as the kernel counts)", rss, warmest, sensors);
}

/* counters for the report */
typedef struct {
    uint64_t first, beat;                /* time of the first picture and of the last report */
    uint64_t spent[3];                   /* since then: following, drawing, sending, us */
    unsigned long frames, tracked, returns, beat_frames;
    unsigned long folded;                /* since the last report: pictures folded into a newer one */
    uint64_t worst;                      /* since then: the longest drawing plus sending, us */
    float biggest;                       /* since then: the largest monster shown, px */
} tally;

/* Every five seconds: what the game does, to the log and the Home page. */
static void report(tally *t, uint64_t now, const game *g, const sighting *v, uint64_t latency, const settings *set,
                   const char *status) {
    char d[160];
    snprintf(d, sizeof d, "Frames %lu, tracked %lu, aliens %u, shots %u, kills %u", t->frames, t->tracked, g->spawned,
             g->shots, g->kills);
    const unsigned long n = t->frames - t->beat_frames;
    vlog("%s, picture %dx%d, brightness %u, %lu ms per frame", d, v->fw, v->fh, v->light,
         (unsigned long)((now - t->beat) / 1000u / n));
    vlog("time per frame: track %lu ms, draw %lu ms, send %lu ms; delay %lu ms; views %d, recognised %lu",
         (unsigned long)(t->spent[0] / (n * 1000u)), (unsigned long)(t->spent[1] / (n * 1000u)),
         (unsigned long)(t->spent[2] / (n * 1000u)), (unsigned long)(latency / 1000u), v->places, t->returns);
    vlog("worst frame: draw and send %lu ms; largest monster %d px; pictures folded %lu",
         (unsigned long)(t->worst / 1000u), (int)t->biggest, t->folded);
    vlog("settings: predict %d, display delay %d ms, soft correction %d, coarse large monsters %d",
         set->predict, set->display_delay, set->soft, set->coarse);
    uint64_t part[3];
    game_draw_times(part);
    vlog("drawing per frame: monsters %lu us, gun %lu us, readouts %lu us; monster pictures built %u, worst %u us",
         (unsigned long)(part[0] / n), (unsigned long)(part[1] / n), (unsigned long)(part[2] / n), art_builds(),
         art_worst_us());
    int balls = 0, drops = 0;
    for (int i = 0; i < G_BALLS; i++) balls += g->ball[i].used;
    for (int i = 0; i < G_DROPS; i++) drops += g->drop[i].used;
    vlog("game: weapon %s, health %d, score %u, fireballs %d, pick-ups %d", G_ARMS[g->weapon].name, g->health, g->score,
         balls, drops);
    const sound_stats s = sound_report();
    vlog("sound: card %d, %d Hz, %d channels; effects %u (%u cut off), opened %u, gaps %u, errors %u; music %d, loops %u",
         s.card, s.rate, s.channels, s.played, s.stolen, s.opens, s.underruns, s.errors, s.music, s.loops);
    report_machine();
    memset(t->spent, 0, sizeof t->spent);
    t->worst = 0, t->biggest = 0, t->folded = 0;
    write_status(status, "green", "Running", d);
    probe_audio(env_or("FPV_SND_CARDS", "/proc/asound/cards"), env_or("FPV_SND_DIR", "/dev/snd"));
    t->beat = now, t->beat_frames = t->frames;
}

int main(void) {
    const char *run = env_or("TG_RUN_DIR", "."), *root = env_or("TG_RUN_ROOT", TG_PATH_RUN);
    char log[300], lock[300], status[300], card_path[300], card_lock[300];
    snprintf(log, sizeof log, "%s/game.log", run);
    snprintf(lock, sizeof lock, "%s/game.lock", run);
    snprintf(status, sizeof status, "%s/status", run);
    snprintf(card_path, sizeof card_path, "%s/%s", root, TG_FILE_OVERLAY);
    snprintf(card_lock, sizeof card_lock, "%s/%s", root, TG_FILE_OVERLAY_LOCK);
    mkdir(run, 0755);
    if (!take_or_stop(lock)) return 0;                      /* the menu's switch-off */
    char previous[300];
    snprintf(previous, sizeof previous, "%s/game.prev.log", run);
    rename(log, previous);                                  /* keeps the last run's log for the report */
    if (!freopen(log, "w", stderr)) return 1;
    setvbuf(stderr, NULL, _IOLBF, 0);
    host_catch_signals();
#ifdef FPV_LAB
    lab_start(run);
#endif

    int rc = 1;
    overlay card = OVERLAY_NONE;
    settings set;
    const char *fail = "Start failed";
    char why[200] = "see game.log";

    write_status(status, "amber", "Starting", "Waiting for the camera");
    if (drone_open(2, 30, why, sizeof why) != 0) { fail = "No video"; goto out; }   /* half size, 30 per second */
    if (!overlay_claim(&card, card_path, card_lock, why, sizeof why)) goto out;

    game g;
    game_init(&g, (uint32_t)now_us() ^ (uint32_t)getpid());
    const char *conf = getenv("TG_CONFIG_FILE");
    settings_read(&set, conf);
    apply_settings(&set, &g);
    follower follow = { .pre = { .have = false } };
    uint64_t last_at = 0, latency = 0, read_at = 0;
    int silent = 0;
    const uint64_t test_us = strtoull(env_or("FPV_TESTCARD_MS", "3000"), NULL, 10) * 1000u;
    tally t = { 0 };
    write_status(status, "green", "Running", "Aim at an alien to shoot");
    char music[300];                   /* uploaded in the web app (mod.json "data"), else beside the log */
    snprintf(music, sizeof music, "%s/music.wav", env_or("TG_DATA_DIR", run));
    vlog("assets: %d monsters, %d weapons, %d pictures, %d sounds", G_KINDS, G_WEAPONS, PK_IMAGE_N, PK_SOUNDS);
    sound_open(env_or("FPV_SND_CARDS", "/proc/asound/cards"), env_or("FPV_SND_DIR", "/dev/snd"), env_or("FPV_MUSIC", music));
    const bool threaded = set.threads && camera_start_thread();
    vlog("switches: predict %d, memory %d, threads %d, small gun %d, lens %d %%", set.predict, set.memory, threaded, set.small_gun,
         set.lens);
    while (!stopping()) {
        sighting v;
        if (!camera_next(&v)) break;
        if (v.kind < 0) { fail = "Stopped"; snprintf(why, sizeof why, "media service died"); goto out; }
        if (v.kind == 0) {
            if (++silent == 10 && card.hdr) {              /* 2 s without video: take the picture down */
                overlay_take_down(&card);
                camera_forget();
#ifdef FPV_LAB
                lab_hide();
#endif
            }
            continue;
        }
        silent = 0;
        const uint64_t now = now_us();
        if (!t.first) t.first = t.beat = read_at = now;
        if (now - read_at >= 1000000u) settings_read(&set, conf), apply_settings(&set, &g), read_at = now;
        t.frames++;

        /* the card has the picture's shape at the screen's height; the test card comes first */
        const bool testing = now - t.first < test_us;
        int w = (int)((int64_t)v.fw * SCREEN_H / v.fh), h = SCREEN_H;
        if (w > SCREEN_W) w = SCREEN_W;
        if (testing) w = TEST_W, h = TEST_H;
        if (w != card.w) {
            if (!overlay_resize(&card, w, h)) { snprintf(why, sizeof why, "no overlay memory"); goto out; }
            game_canvas_reset();
            vlog("frame %dx%d, %s %dx%d", v.fw, v.fh, testing ? "test card" : "card", w, h);
        }

        t.tracked += v.known, t.returns += v.returned, t.folded += v.folded;
        uint64_t drawn_at = now, plane_at = 0;      /* plane_at: Lab, the monster went out then */
        if (testing) game_draw_testcard(card.px, w, h), tg_popup_write_card(card.hdr, card.px, w, 0);
        else {
            const float k = (float)SCREEN_H / (float)v.fh * (float)v.shrink;     /* card px per tracker px */
            const uint64_t ahead = latency + (uint64_t)set.display_delay * 1000u;
            const before was = look(&g);
            frame_update(&g, &follow, &v, now, last_at ? v.at - last_at : 0, ahead, k, w, h);
            tell(&was, &g, w, h);
#ifdef FPV_LAB
            lab_before_draw(&g, v.at, ahead, k, w, h);
#endif
            game_draw(&g, now, card.px, w, h);
            drawn_at = now_us();
#ifdef FPV_LAB
            if (lab_after_draw(&g, now)) plane_at = now_us();
#endif
            card_write_tiles(card.hdr, card.px, game_changed());
        }
        last_at = v.at;
        const uint64_t done = now_us(), late = (plane_at ? plane_at : done) - v.at;   /* camera picture to what shows the monster */
        latency = latency ? (latency * 7 + late) / 8 : late;
        t.spent[0] += v.track_us, t.spent[1] += drawn_at - now, t.spent[2] += done - drawn_at;
        if (done - now > t.worst) t.worst = done - now;
        for (int i = 0; !testing && i < G_ALIENS; i++)
            if (g.a[i].used && !g.a[i].died) {
                const float size = game_seen(&g, &g.a[i], w, h).size;
                if (size > t.biggest) t.biggest = size;
            }
        if (now - t.beat >= REPORT_US) {
            report(&t, now, &g, &v, latency, &set, status);
#ifdef FPV_LAB
            lab_report();
#endif
        }
    }
    rc = 0;
out:
    camera_stop();
#ifdef FPV_LAB
    lab_stop();
#endif
    sound_close();
    if (rc && !stopping()) {
        overlay_take_down(&card);                          /* no frozen picture over the video */
        vlog("%s: %s", fail, why);
        write_status(status, "red", fail, why);
        sleep(8);                                          /* long enough to read it on Home */
    }
    overlay_close(&card);
    drone_close();
    unlink(status);
    return stopping() ? 0 : rc;
}
