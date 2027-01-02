// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * fpv_invaders: started from the goggles' menu, and stopped by choosing it again.
 * Camera picture -> how it moved -> game -> overlay card and display plane over the live picture.
 *
 * This file only puts the parts together: start-up, the loop over the pictures and the shut-down.
 * Map of the parts: docs/ARCHITECTURE.md.
 *
 * Environment: TG_RUN_DIR (own files), TG_RUN_ROOT (tinkerglass run directory), TG_CONFIG_FILE
 * (settings), TG_DATA_DIR (music.wav; TG_RUN_DIR without it). For tests: FPV_TESTCARD_MS,
 * FPV_VIDEO_MS (how long to wait for the video), FPV_RAM (a directory in memory), FPV_SND_CARDS, FPV_SND_DIR, FPV_MUSIC (another music file), FPV_SDCARD (where the SD card is),
 * FPV_BLACKBOX (DJI's system log), FPV_DISPLAY (the display's list of planes), FPV_REGCFG, FPV_IOMEM,
 * FPV_MEM (panel.c).
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "anchor.h"
#include "best.h"
#include "bridge.h"
#include "camera.h"
#include "card_write.h"
#include "check.h"
#include "core.h"
#include "frame.h"
#include "game.h"
#include "host.h"
#include "layers.h"
#include "motion.h"
#include "overlay.h"
#include "record.h"
#include "render.h"
#include "report.h"
#include "settings.h"
#include "sound.h"
#include "source.h"
#include "tilt.h"
#include "tilt_note.h"
#include "trigger.h"
#include "tg_contract.h"
#include "tg_popup.h"
#include "version.h"

#define TEST_W       640 /* size of the test card shown first */
#define TEST_H       360
#define SETTINGS_US  1000000u /* how often the settings file is looked at */
#define SILENT_LIMIT 10       /* waits of 200 ms without a picture: the video is lost */
#define VIDEO_MS     "180000" /* how long to wait for the drone's first picture */
#define LOGS_KEPT    5        /* earlier runs whose logs stay */

/* everything the loop keeps between two pictures */
typedef struct {
    overlay card;
    settings set;
    const char *settings_file;
    game g;
    follower follow;
    trigger finger;  /* the radio's switches */
    checklist check; /* which flight data there are */
    tally t;
    uint64_t test_us;    /* how long the test card is shown */
    uint64_t read_at;    /* when the settings were last read */
    uint64_t last_at;    /* when the last picture was taken */
    uint64_t latency_us; /* camera picture to what shows the monster, averaged */
    char best_file[300];
    unsigned best[G_LEVELS];            /* what best_file holds */
    char status[300];                   /* the file for the menu and the Home page */
    char moved[300], moved_before[300]; /* the files of motion.h */
} program;

/* reads the settings and hands them to the parts that use them */
static void apply_settings(program *p, uint64_t now) {
    p->read_at = now;
    settings_read(&p->set, p->settings_file);
    const settings *set = &p->set;
    game *g = &p->g;
    camera_configure(set->lens, set->memory, set->from);
    core_want(set->first);
    if (!set->motion) motion_forget();
    g->k1 = (float)set->lens / 100.0f;
    g->small_gun = set->small_gun;
    g->calm = set->calm;
    g->show_level = set->show_level;
    p->follow.camera = (float)set->camera_angle * .0174532925f;
    tilt_listen(set->tilt || set->trigger);
    p->follow.no_ground = !set->ground;
    p->follow.no_light = !set->match_light;
    g->walking = set->walking;
    g->turn_only = set->aim;
    g->level = set->difficulty;
    g->turning = set->turning;
    g->max_share = set->monster_size < 100 ? (float)set->monster_size / 100.0f : 0;
    g->led = set->predict;
    g->soft = set->soft;
    g->coarse = set->coarse;
    sound_volume(set->volume);
    sound_music(set->music);
    record_music(set->music);
    record_when(set->record);
    anchor_apply(set);
}

/* writes the highest scores when one of them has changed */
static void keep_best(program *p) {
    if (!memcmp(p->best, p->g.best, sizeof p->best)) return;
    memcpy(p->best, p->g.best, sizeof p->best);
    if (!best_write(p->best_file, p->best)) vlog("best: %s cannot be written", p->best_file);
}

/* The card has the camera picture's shape at the screen's height; the test card is small.
 * false: no memory or no card file. */
static bool fit_card(program *p, const sighting *v, bool testing, int *w, int *h) {
    *w = TEST_W;
    *h = TEST_H;
    if (!testing) {
        *w = (int)((int64_t)v->fw * SCREEN_H / v->fh);
        *h = SCREEN_H;
        if (*w > SCREEN_W) *w = SCREEN_W;
    }
    if (*w == p->card.w) return true;
    if (!overlay_resize(&p->card, *w, *h)) return false;
    game_canvas_reset();
    vlog("frame %dx%d, %s %dx%d", v->fw, v->fh, testing ? "test card" : "card", *w, *h);
    return true;
}

/* what the player wants, from the radio's switches */
static void take_orders(program *p, uint64_t now) {
    switches s;
    tilt_switches(&s);
    const orders o = trigger_step(&p->finger, &s, p->set.trigger, now);
    p->g.by_hand = o.by_hand;
    p->g.pulled = o.pulled;
    p->g.own_weapon = o.own_weapon;
    p->g.swap = o.swap;
}

/* which of the numbers that the settings ask for are in the OSD */
static void look_over(program *p, uint64_t now) {
    unsigned has, there = 0;
    if (tilt_there(&has)) there |= CHECK_OSD;
    if ((has & (TILT_PITCH | TILT_ROLL)) == (TILT_PITCH | TILT_ROLL)) there |= CHECK_TILT;
    if (has & TILT_HEADING) there |= CHECK_HEADING;
    if (has & TILT_TRIGGER) there |= CHECK_SWITCHES;
    const unsigned asked = (p->set.tilt ? CHECK_ASK_TILT : 0u) | (p->set.trigger ? CHECK_ASK_SWITCHES : 0u);
    const unsigned was = p->g.check;
    p->g.check = check_step(&p->check, there, asked, now);
    if (p->g.check && !was)
        vlog("check: everything asked for %d; an OSD %d, pitch and roll %d, heading %d, switches %d",
             check_good(p->g.check), (p->g.check & CHECK_OSD) != 0, (p->g.check & CHECK_TILT) != 0,
             (p->g.check & CHECK_HEADING) != 0, (p->g.check & CHECK_SWITCHES) != 0);
}

/* for the report: how the picture moved, and what the game knew about it */
static void keep_motion(const program *p, const sighting *v, const attitude *flight, int late_us,
                        const motion_with *with) {
    const ground *u = &p->follow.under;
    const int flags = v->known * MOTION_KNOWN | v->rough * MOTION_ROUGH | v->returned * MOTION_RETURNED |
                      source_report().display * MOTION_DISPLAY | (u->held && !u->guessed) * MOTION_GROUND;
    motion_keep(&(motion_row){ .at = v->at,
                               .step = v->step,
                               .flags = flags,
                               .age_us = v->age_us,
                               .track_us = (int)v->track_us,
                               .late_us = late_us,
                               .tilt = flight,
                               .dx = u->dx,
                               .dy = u->dy },
                with);
}

/* The game for one picture: rules, drawing, output. Notes the times in the counters. */
static void play(program *p, const sighting *v, uint64_t now, int w, int h) {
    game *g = &p->g;
    const float k = (float)SCREEN_H / (float)v->fh * (float)v->shrink; /* card px per tracker px */
    /* the picture may have been on the screen for a while already, or not be there yet */
    const int64_t until = (int64_t)anchor_delay((uint64_t)p->set.display_delay * 1000u) + v->age_us;
    const uint64_t delay = until > 0 ? (uint64_t)until : 0, ahead = p->latency_us + delay;
    if (record_mark(now)) g->marked_at = now; /* a sound file begins with this picture */
    const snapshot was = report_look(g);
    host_doing("applying the rules");
    attitude flight;
    tilt_latest(&flight);
    if (!p->set.tilt) flight.valid = flight.turned = false;
    take_orders(p, now);
    look_over(p, now);
    static picture pic;
    frame_update(g, &p->follow, v, now, p->last_at ? v->at - p->last_at : 0, ahead, k, w, h, &flight,
                 camera_picture(v->at, &pic) ? &pic : NULL);
    report_events(&was, g, w, h);
    keep_best(p);

    anchor_before_draw(g, now, v->at, ahead, delay, k, w, h);
    host_doing("drawing");
    game_draw(g, now, p->card.px, w, h);
    const uint64_t drawn = now_us();
    host_doing("writing the plane");
    const bool on_plane = anchor_after_draw(g, now);
    const uint64_t placed = now_us();
    host_doing("writing the card");
    card_write_tiles(p->card.hdr, p->card.px, game_changed());
    const uint64_t done = now_us();

    const uint64_t late = (on_plane ? placed : done) - v->at; /* what the monster went out with */
    p->latency_us = p->latency_us ? (p->latency_us * 7 + late) / 8 : late;
    if (p->set.motion) {
        const settings *set = &p->set;
        keep_motion(p, v, &flight, (int)late,
                    &(motion_with){ w, h, k, set->camera_angle, (int)((until - v->age_us) / 1000),
                                    set->difficulty, set->aim, set->predict, set->soft, set->lens });
    }
    p->t.draw_us += drawn - now;
    p->t.send_us += done - drawn;
    if (done - now > p->t.worst_us) {
        p->t.worst_us = done - now;
        p->t.worst_part[0] = drawn - now;
        p->t.worst_part[1] = placed - drawn;
        p->t.worst_part[2] = done - placed;
    }
    for (int i = 0; i < G_MONSTERS; i++) {
        if (!g->a[i].used || g->a[i].died) continue;
        const float size = game_seen(g, &g->a[i], w, h).size;
        if (size > p->t.biggest) p->t.biggest = size;
    }
}

/* One picture from the camera. false: there is no card to draw on. */
static bool one_picture(program *p, const sighting *v) {
    const uint64_t now = now_us();
    if (!p->t.first) p->t.first = p->t.beat = now;
    if (now - p->read_at >= SETTINGS_US) apply_settings(p, now);
    p->t.frames++;
    p->t.since++;
    p->t.follow_us += v->track_us;
    p->t.age_us += v->age_us;
    p->t.tracked += v->known;
    p->t.returns += v->returned;
    p->t.folded += v->folded;
    p->t.rough += v->rough;
    p->t.fastest = fmaxf(p->t.fastest, hypotf(v->step.tx, v->step.ty) / (float)(v->folded + 1));

    int w, h;
    const bool testing = now - p->t.first < p->test_us;
    if (!fit_card(p, v, testing, &w, &h)) return false;
    if (testing) {
        game_draw_testcard(p->card.px, w, h);
        tg_popup_write_card(p->card.hdr, p->card.px, w, 0);
    } else
        play(p, v, now, w, h);
    p->last_at = v->at;

    if (now - p->t.beat >= (now - p->t.first < REPORT_CLOSE_US ? REPORT_US : REPORT_LATER_US)) {
        host_doing("writing the log");
        report_block(&p->t, now, &p->g, v, p->latency_us, &p->set, &p->follow, &p->finger);
        char detail[80];
        snprintf(detail, sizeof detail, "Kills %u, score %u", p->g.kills, p->g.score);
        write_status(p->status, "green", "Running", detail);
    }
    return true;
}

/* Takes picture after picture until the mod is switched off. NULL: it was; otherwise what went
 * wrong, with the details in why. */
static const char *loop(program *p, char *why, size_t n) {
    int silent = 0;
    while (!stopping()) {
        sighting v;
        host_doing("waiting for a picture");
        if (!camera_next(&v)) break;
        host_doing("working on a picture");
        if (v.kind < 0) {
            snprintf(why, n, "media service died");
            return "Stopped";
        }
        if (v.kind == 0) {
            if (++silent == SILENT_LIMIT && p->card.hdr) { /* take the picture down */
                overlay_take_down(&p->card);
                camera_forget();
                anchor_hide();
                (void)motion_write(p->moved, p->moved_before); /* landed, most likely */
                check_again(&p->check);
            }
            continue;
        }
        silent = 0;
        if (!one_picture(p, &v)) {
            snprintf(why, n, "no overlay memory");
            return "Start failed";
        }
        core_step();
    }
    return NULL;
}

/* Everything the game needs besides the camera and the card. */
static void begin(program *p, const char *run) {
    game_init(&p->g, (uint32_t)now_us() ^ (uint32_t)getpid());
    p->settings_file = getenv("TG_CONFIG_FILE");
    p->test_us = strtoull(env_or("FPV_TESTCARD_MS", "3000"), NULL, 10) * 1000u;
    apply_settings(p, now_us());
    write_status(p->status, "green", "Running", "Aim at a monster to shoot");
    vlog("assets: %d monsters, %d weapons, %d pictures, %d sounds", G_KINDS, G_WEAPONS, PK_IMAGE_N,
         PK_SOUNDS);
    /* what stays: the music uploaded in the web app (mod.json "data") and the highest scores. Those of the versions
     * before 4.1.0 are in best.txt, which is left alone: kills in a row did not count more then. */
    const char *data = env_or("TG_DATA_DIR", run);
    mkdir(data, 0755);
    snprintf(p->best_file, sizeof p->best_file, "%s/scores.txt", data);
    best_read(p->best_file, p->best);
    memcpy(p->g.best, p->best, sizeof p->best);
    vlog("best: easy %u, normal %u, hard %u", p->best[G_EASY], p->best[G_NORMAL], p->best[G_HARD]);
    char music[300];
    snprintf(music, sizeof music, "%s/music.wav", data);
    const char *music_file = env_or("FPV_MUSIC", music);
    sound_open(env_or("FPV_SND_CARDS", "/proc/asound/cards"), env_or("FPV_SND_DIR", "/dev/snd"), music_file);
    record_open(env_or("FPV_SDCARD", "/mnt/media_rw/sdcard0"), music_file);
    const bool threaded = p->set.threads && camera_start_thread();
    vlog("switches: predict %d, memory %d, threads %d, late %d, plane %d, small gun %d, fewer flashes %d, "
         "lens %d %%",
         p->set.predict, p->set.memory, threaded, p->set.late, p->set.plane, p->set.small_gun, p->set.calm,
         p->set.lens);
}

/* The name of a log: 0 this run's, 1 the one before, up to LOGS_KEPT. */
static void log_name(char *out, size_t n, const char *run, int back) {
    if (back == 0)
        snprintf(out, n, "%s/game.log", run);
    else if (back == 1)
        snprintf(out, n, "%s/game.prev.log", run);
    else
        snprintf(out, n, "%s/game.prev%d.log", run, back);
}

/* The log of this run. Those before are kept beside it for the report: a run that failed is often
 * followed by several short ones. false: it cannot be written. */
static bool open_log(const char *run) {
    char log[300], older[300];
    for (int i = LOGS_KEPT; i > 0; i--) {
        log_name(older, sizeof older, run, i);
        log_name(log, sizeof log, run, i - 1);
        rename(log, older);
    }
    if (!log_to(log)) return false;
    char when[40] = "";
    const time_t t = time(NULL);
    struct tm utc;
    if (gmtime_r(&t, &utc)) strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%SZ", &utc);
    vlog("FPV Invaders %s, started %s", VERSION, when); /* the time as in tinkerglass.log */
    return true;
}

/* Subscribes to the camera's pictures, half size and 30 a second. The drone may not be on yet or
 * still be linking, so it is tried again for a while, with a card on the screen that says so. NULL:
 * there they are; otherwise what went wrong, with the details in why. */
static const char *open_video(program *p, char *why, size_t n) {
    const uint64_t since = now_us(), limit = strtoull(env_or("FPV_VIDEO_MS", VIDEO_MS), NULL, 10) * 1000u;
    if (overlay_resize(&p->card, TEST_W, TEST_H)) {
        game_draw_waiting(p->card.px, TEST_W, TEST_H);
        tg_popup_write_card(p->card.hdr, p->card.px, TEST_W, 0);
    }
    const char *trouble = NULL;
    while (drone_open(SOURCE_SCALE, SOURCE_FPS, why, n) != 0) {
        /* anything else than a silent channel does not get better by waiting */
        const bool silent = strstr(why, "no video") != NULL;
        if (stopping() || !silent || now_us() - since >= limit) {
            trouble = "No video";
            break;
        }
        write_status(p->status, "amber", "Waiting for video", "Switch the drone on");
        for (int i = 0; i < 10 && !stopping(); i++) usleep(100000);
    }
    overlay_take_down(&p->card);
    return trouble;
}

int main(void) {
    static program p = { .card = OVERLAY_NONE };
    const char *run = env_or("TG_RUN_DIR", "."), *root = env_or("TG_RUN_ROOT", TG_PATH_RUN);
    char lock[300], card_path[300], card_lock[300], why[200] = "see game.log";
    snprintf(lock, sizeof lock, "%s/game.lock", run);
    snprintf(p.status, sizeof p.status, "%s/status", run);
    snprintf(p.moved, sizeof p.moved, "%s/motion.log", run);
    snprintf(p.moved_before, sizeof p.moved_before, "%s/motion.prev.log", run);
    snprintf(card_path, sizeof card_path, "%s/%s", root, TG_FILE_OVERLAY);
    snprintf(card_lock, sizeof card_lock, "%s/%s", root, TG_FILE_OVERLAY_LOCK);
    mkdir(run, 0755);
    if (!take_or_stop(lock)) return 0; /* the menu's switch-off */
    if (!open_log(run)) return 1;
    host_catch_signals();
    host_log_crashes();
    layers_start(root, env_or("FPV_DISPLAY", "/proc/display/plane"));
    anchor_start(run);

    const char *trouble = NULL; /* what went wrong, for the status */
    write_status(p.status, "amber", "Starting", "Waiting for the camera");
    if (!overlay_claim(&p.card, card_path, card_lock, why, sizeof why))
        trouble = "Start failed";
    else {
        vlog("card: kept %s",
             overlay_use_memory(&p.card, env_or("FPV_RAM", "/dev")) ? "in memory" : "on the flash");
        host_doing("looking for the video");
        trouble = open_video(&p, why, sizeof why);
    }
    if (!trouble) {
        host_doing("starting the game");
        begin(&p, run);
        trouble = loop(&p, why, sizeof why);
    }

    /* what is on the screen goes first: giving the rest back takes a moment */
    host_doing("ending");
    const bool failed = trouble && !stopping();
    core_leave();
    camera_stop();
    source_stop();
    anchor_hide();
    if (failed) {
        overlay_take_down(&p.card);
        vlog("%s: %s", trouble, why);
        write_status(p.status, "red", trouble, why);
    }
    anchor_stop();
    if (*p.best_file && game_note_best(&p.g)) keep_best(&p); /* a round broken off counts too */
    (void)motion_write(p.moved, p.moved_before);
    sound_close();
    if (failed) sleep(8); /* long enough to read it on Home */
    overlay_close(&p.card);
    drone_close();
    unlink(p.status);
    record_close(); /* last: the SD card may be slow, and the file on it is good so far anyway */
    return failed && !stopping() ? 1 : 0;
}
