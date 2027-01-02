// SPDX-License-Identifier: AGPL-3.0-or-later
/* See report.h. */
#include "report.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "anchor.h"
#include "art.h"
#include "bridge.h"
#include "host.h"
#include "layers.h"
#include "render.h"
#include "record.h"
#include "sound.h"
#include "source.h"
#include "tilt.h"
#include "tilt_note.h"
#include "tg_contract.h"

snapshot report_look(const game *g) {
    return (snapshot){ g->spawned, g->kills, g->weapon, g->health, g->dodged, g->took_at, g->over_at };
}

void report_events(const snapshot *was, const game *g, int card_w, int card_h) {
    for (int i = 0; i < G_MONSTERS; i++) {
        const g_monster *a = &g->a[i];
        if (!a->used) continue;
        if (g->spawned > was->spawned && !a->died && a->born == g->stepped)
            vlog("spawn: %s (%d), size %d px on a %dx%d card, hp %d, weapon %s", G_KIND[a->kind].name,
                 a->kind, (int)a->size, card_w, card_h, a->hp, G_ARMS[g->weapon].name);
        if (g->kills > was->kills && a->died == g->stepped)
            vlog("kill: %s, %s, size %d px, %u ms after it appeared, shots so far %u", G_KIND[a->kind].name,
                 a->blown ? "burst" : "burnt", (int)a->size, (unsigned)((a->died - a->born) / 1000u),
                 g->shots);
    }
    if (g->weapon != was->weapon)
        vlog("weapon: %s -> %s (%d of %d), magazine %d", G_ARMS[was->weapon].name, G_ARMS[g->weapon].name,
             g->weapon + 1, G_WEAPONS, g->ammo);
    if (g->took_at != was->took_at && g->took_at)
        vlog("pick-up: %s, health %d", g->took_health ? "health" : "ammunition", g->health);
    if (g->health < was->health) vlog("hurt: health %d -> %d", was->health, g->health);
    if (g->dodged > was->dodged) vlog("dodged: a bullet, health %d", g->health);
    if (g->over_at && !was->over_at)
        vlog("game over: kills %u, score %u, best %u%s; round %d, dodged %u, %u s", g->kills, g->score,
             g->best[g->easiest], g->beaten ? " (new)" : "", game_round(g) + 1, g->dodged,
             (unsigned)(g->played / 1000000u));
    else if (!g->over_at && was->over_at)
        vlog("new game: difficulty %d", g->level);
}

/* memory held by this program, kB */
static unsigned long memory_kb(void) {
    char line[128];
    unsigned long kb = 0;
    FILE *f = fopen("/proc/self/status", "r");
    while (f && fgets(line, sizeof line, f))
        if (!strncmp(line, "VmRSS:", 6)) kb = strtoul(line + 6, NULL, 10);
    if (f) fclose(f);
    return kb;
}

/* The pack's controller reports about every two seconds: "...,real_soc:97,...,temperature:250,...".
 * tinkerglass reads its battery display from the same place (device/runtime/tgd/tgd.c). */
bool report_battery(const char *path, int *tenths) {
    static char tail[65536 + 1];
    FILE *f = fopen(path, "r");
    if (!f) return false;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    const long size = ftell(f), from = size > (long)sizeof tail - 1 ? size - ((long)sizeof tail - 1) : 0;
    const size_t got = fseek(f, from, SEEK_SET) == 0 ? fread(tail, 1, sizeof tail - 1, f) : 0;
    fclose(f);
    tail[got] = 0;
    static const char WORD[] = "temperature:";
    const char *entry = NULL;
    for (const char *p = strstr(tail, "real_soc:"); p; p = strstr(p + 1, "real_soc:")) entry = p;
    const char *value = entry ? strstr(entry, WORD) : NULL;
    if (!value) return false;
    char *end;
    const long t = strtol(value + sizeof WORD - 1, &end, 10);
    if (end == value + sizeof WORD - 1) return false;
    *tenths = (int)t;
    return true;
}

bool report_shown(const char *path, unsigned long *pictures) {
    static const char NEW[] = "frame cnt:", AGAIN[] = "total repeat:";
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[200];
    unsigned long fresh = 0, repeated = 0;
    int found = 0; /* 1: inside the first gfx0, 2 and 3: with its numbers */
    while (found < 3 && fgets(line, sizeof line, f)) {
        const char *p;
        if (strstr(line, "plane ")) {
            if (found) break; /* the next plane */
            found = strstr(line, "gfx0") != NULL;
        } else if (found == 1 && (p = strstr(line, NEW))) {
            fresh = strtoul(p + sizeof NEW - 1, NULL, 10);
            found = 2;
        } else if (found == 2 && (p = strstr(line, AGAIN))) {
            repeated = strtoul(p + sizeof AGAIN - 1, NULL, 10);
            found = 3;
        }
    }
    fclose(f);
    *pictures = fresh + repeated;
    return found == 3;
}

/* how many pictures a second the screen shows */
static void report_screen(tally *t, uint64_t now) {
    unsigned long shown;
    if (!report_shown(env_or("FPV_DISPLAY", "/proc/display/plane"), &shown)) return;
    if (t->shown && shown > t->shown && now > t->beat)
        vlog("screen: %.1f pictures a second, the goggles' UI at place %d",
             (double)(shown - t->shown) * 1e6 / (double)(now - t->beat), layers_ui());
    t->shown = shown;
}

static void report_machine(uint64_t running_us) {
    int tenths;
    const unsigned seconds = (unsigned)(running_us / 1000000u);
    if (report_battery(env_or("FPV_BLACKBOX", TG_PATH_BLACKBOX_LOG), &tenths))
        vlog("machine: memory %lu kB, battery %.1f C, %u s of video", memory_kb(), tenths / 10.0, seconds);
    else
        vlog("machine: memory %lu kB, battery temperature unknown, %u s of video", memory_kb(), seconds);
}

/* Which source the pictures come from, and how old they are. */
static void report_source(const tally *t, const settings *set) {
    static const char *const FROM[] = { "automatic", "display", "service" };
    const source_state s = source_report();
    char late[60] = "not measured";
    if (s.measured) snprintf(late, sizeof late, "%.1f ms after the display", s.late_us / 1000.0);
    vlog("source: %s, pictures from the %s, %.1f ms on the screen when taken over; the service has them %s "
         "(%u found on both), changed %u times%s%s",
         FROM[set->from], s.display ? "display" : "service",
         t->since ? (double)t->age_us / (double)t->since / 1000 : 0, late, s.pairs, s.switches,
         *s.trouble ? "; no display: " : "", s.trouble);
}

/* For each picture: how long the two threads worked, and how long they had work but no core. */
static void report_core(tally *t) {
    static const char *const HOW[] = { "ordinary", "earlier turn", "real time", "real time given up" };
    core_times camera = { 0 }, player = { 0 };
    const int tid = camera_tid();
    const bool two = tid && core_used(tid, &camera), told = core_used(core_tid(), &player);
    if (!told) {
        vlog("core: %s; work and waiting are not told by the kernel", HOW[core_how()]);
        return;
    }
    if (t->player.worked_us && t->since) {
        const double n = (double)t->since * 1000;
        vlog(
            "core: %s; per picture: following worked %.1f ms and waited %.1f, drawing worked %.1f and waited "
            "%.1f",
            HOW[core_how()], two ? (double)(camera.worked_us - t->follower.worked_us) / n : 0,
            two ? (double)(camera.waited_us - t->follower.waited_us) / n : 0,
            (double)(player.worked_us - t->player.worked_us) / n,
            (double)(player.waited_us - t->player.waited_us) / n);
    }
    t->follower = camera;
    t->player = player;
}

static void report_world(const game *g) {
    int balls = 0, drops = 0;
    for (int i = 0; i < G_BALLS; i++) balls += g->ball[i].used;
    for (int i = 0; i < G_DROPS; i++) drops += g->drop[i].used;
    vlog("game: weapon %s, health %d, score %u, fireballs %d, pick-ups %d, difficulty %d; %u kills in a row, "
         "each counts %d times; dodged %u",
         G_ARMS[g->weapon].name, g->health, g->score, balls, drops, g->level, g->row, game_times(g),
         g->dodged);
}

static void report_sound(void) {
    const sound_stats s = sound_report();
    vlog("sound: card %d, %d Hz, %d channels; effects %u (%u cut off), opened %u, gaps %u, %s %u; music %d, "
         "loops %u",
         s.card, s.rate, s.channels, s.played, s.stolen, s.opens, s.underruns, s.errors ? "errors" : "faults",
         s.errors, s.music, s.loops);
}

/* what the recorder sees of the card, so that a video without a sound file can be explained */
static void report_recording(void) {
    const record_state s = record_report();
    if (s.when == RECORD_OFF) { /* nobody looks at the card then */
        vlog("recording: off");
        return;
    }
    static const char *const WHEN[] = { "off", "with the DVR", "whole game" };
    vlog("recording: %s, SD card %d; newest video %s, %lld kB, growing %d; sound files %u, now %s, %.0f s, "
         "sounds left out %u",
         WHEN[s.when], s.card, *s.video ? s.video : "none", (long long)(s.video_size / 1024), s.filming,
         s.files, *s.file ? s.file : "none", (double)s.seconds, s.dropped);
}

/* per picture, in units of `unit` us */
static unsigned long mean(uint64_t us, unsigned long pictures, unsigned long unit) {
    return pictures ? (unsigned long)(us / (pictures * unit)) : 0;
}

/* Whether the drone's pitch and roll arrive, and what the game has learned from comparing them with the
 * tracker: how late they are, and how much more than it is the tracker takes a tilt or turn for. The two
 * factors say something about the lens. */
static void report_tilt(const horizon_state *z, const settings *set, trigger *finger) {
    const tilt_counts_t c = tilt_counts();
    vlog("tilt: used %d, OSD messages %u, readings %u, pitch %d, roll %d, heading %d in the OSD",
         c.on && set->tilt, c.messages, c.notes, (c.has & TILT_PITCH) != 0, (c.has & TILT_ROLL) != 0,
         (c.has & TILT_HEADING) != 0);
    vlog("trigger: by a switch %d, in the OSD %d, weapon by a switch %d; pulled %u times, weapon changed %u; "
         "notes thrown away %u",
         set->trigger, (c.has & TILT_TRIGGER) != 0, (c.has & TILT_GUNS) != 0, finger->pulls, finger->swaps,
         c.refused);
    finger->pulls = finger->swaps = 0;
    const float degree = 57.29578f;
    vlog("horizon: from the drone %d, %d px below the crosshair, lean %d degrees", z->real, (int)z->now.drop,
         (int)(z->now.lean * degree));
    if (!z->real) return;
    vlog("horizon: pitch %.1f, roll %.1f; readings %d ms late; the tracker sees %.2f of a tilt, %.2f of a "
         "turn, "
         "%.2f of a roll",
         (double)(z->last.pitch * degree), (double)(z->last.roll * degree),
         z->delay * (int)(HORIZON_DELAY_US / 1000), (double)z->gain, (double)z->turn_seen,
         z->fit[1] > 0 ? (double)(z->fit[0] / z->fit[1]) : 0);
}

/* How often the ground under the monster was found again, and what that added to the tracker's movement; and
 * the light it is in. */
static void report_ground(follower *f, const game *g) {
    ground *u = &f->under;
    vlog("ground: used %d, looked for %u times, found %u, patches taken %u, moved the monster by %.1f px a "
         "picture",
         !f->no_ground, u->looked, u->found, u->taken, u->found ? (double)(u->moved / (float)u->found) : 0);
    vlog("light: used %d, blue %d, green %d, red %d of 16; walking %d", !f->no_light, g->shade[0],
         g->shade[1], g->shade[2], g->walking);
    u->looked = u->found = u->taken = 0;
    u->moved = 0;
}

void report_block(tally *t, uint64_t now, const game *g, const sighting *v, uint64_t latency_us,
                  const settings *set, follower *f, trigger *finger) {
    const unsigned long n = t->since;
    vlog("Frames %lu, tracked %lu, monsters %u, shots %u, kills %u, picture %dx%d, brightness %u, %lu ms per "
         "frame",
         t->frames, t->tracked, g->spawned, g->shots, g->kills, v->fw, v->fh, v->light,
         mean(now - t->beat, n, 1000));
    vlog("time per frame: track %lu ms, draw %lu ms, send %lu ms; delay %lu ms; views %d, recognised %lu",
         mean(t->follow_us, n, 1000), mean(t->draw_us, n, 1000), mean(t->send_us, n, 1000),
         (unsigned long)(latency_us / 1000u), v->places, t->returns);
    vlog("worst frame: draw and send %lu ms (draw %lu, plane %lu, card %lu); largest monster %d px; pictures "
         "folded %lu",
         (unsigned long)(t->worst_us / 1000u), (unsigned long)(t->worst_part[0] / 1000u),
         (unsigned long)(t->worst_part[1] / 1000u), (unsigned long)(t->worst_part[2] / 1000u),
         (int)t->biggest, t->folded);
    vlog("follow: %lu of %lu pictures only by their shift as a whole, fastest %d px a picture (of %d)",
         t->rough, n, (int)t->fastest, v->shrink ? v->fw / v->shrink : 0);
    vlog("settings: predict %d, display delay %d ms, soft correction %d, coarse large monsters %d, aim by "
         "turning only %d",
         set->predict, set->display_delay, set->soft, set->coarse, set->aim);
    uint64_t part[3];
    game_draw_times(part);
    vlog("drawing per frame: monsters %lu us, gun %lu us, readouts %lu us; monster pictures built %u, worst "
         "%u us",
         mean(part[0], n, 1), mean(part[1], n, 1), mean(part[2], n, 1), art_builds(), art_worst_us());
    report_source(t, set);
    report_core(t);
    anchor_report();
    report_tilt(&f->level, set, finger);
    report_ground(f, g);
    report_world(g);
    report_sound();
    report_recording();
    report_screen(t, now);
    report_machine(now - t->first);
    probe_audio(env_or("FPV_SND_CARDS", "/proc/asound/cards"), env_or("FPV_SND_DIR", "/dev/snd"));
    *t = (tally){ .first = t->first,
                  .beat = now,
                  .frames = t->frames,
                  .tracked = t->tracked,
                  .returns = t->returns,
                  .follower = t->follower,
                  .player = t->player,
                  .shown = t->shown };
}
