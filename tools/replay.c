// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Plays a flight again on a PC: the movement a report holds (src/motion.h) goes through the game itself, its
 * own rules, look-ahead and drawing. For replay_flight.py, which builds and starts it.
 *
 *   replay LOG TABLE SEED CAMERA AIM FPS [MS ...]
 *
 * TABLE: written, one line for each picture and one for each event. CAMERA, AIM: the settings, -1 as in the flight.
 * To standard output go pictures of 720x540 px, 3 bytes each: FPS of them a second, or with FPS 0 those
 * at the given times. Each is put together as the goggles do it: the drone's picture that is on the screen at
 * that moment, and over it the newest card that has arrived there. So a monster is off its place here
 * as it was there.
 *
 * What is not in the log is made up: the drone's picture (spots that move as the picture did), which monsters
 * come (SEED), and the light.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "frame.h"
#include "motion.h"
#include "record.h"
#include "render.h"
#include "sound.h"

#define ROWS  (MOTION_ROWS + 10)
#define SPOTS 220
#define OUT_W 720
#define OUT_H 540

void sound_play(int which, int side) { (void)which, (void)side; }
void record_play(int which, int side, uint64_t now) { (void)which, (void)side, (void)now; }

/* One picture of the flight. */
typedef struct {
    uint64_t at;   /* when it was taken over, us from the first */
    motion step;   /* tracker px */
    attitude tilt; /* not valid: none */
    int flags, age, track, late;
    float dx, dy;      /* what the ground added, tracker px */
    horizon level;     /* where the horizon was */
    uint64_t on, card; /* when it came on the screen, and when what was drawn for it did */
} row;

static row rows[ROWS];
static int count;
static motion_with with = { 1440, 1080, 6, 15, 10, G_NORMAL, 1, 1, 1, 0 };
static float (*spots)[SPOTS][2]; /* for each picture where the spots are, px from the card's middle */

static bool read_log(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    char line[400];
    attitude last = { 0 };
    while (fgets(line, sizeof line, f) && count < ROWS) {
        motion_with *s = &with;
        if (sscanf(
                line,
                "with card %d %d scale %f camera %d display %d difficulty %d aim %d predict %d soft %d lens "
                "%d",
                &s->w, &s->h, &s->k, &s->camera, &s->display, &s->level, &s->aim, &s->predict, &s->soft,
                &s->lens) == 10)
            continue;
        unsigned ms;
        int tx, ty, turn, zoom, flags, age, track, late, dx, dy, pitch, roll, heading;
        const int n = sscanf(line, "%u %d %d %d %d %d %d %d %d %d %d %d %d %d", &ms, &tx, &ty, &turn, &zoom,
                             &flags, &age, &track, &late, &dx, &dy, &pitch, &roll, &heading);
        if (n < 11) continue;
        const float angle = (float)turn / 1e4f, size = 1 + (float)zoom / 1e4f;
        row *r = &rows[count];
        *r = (row){ .at = (uint64_t)ms * 1000,
                    .step = { size * cosf(angle), size * sinf(angle), (float)tx / 8, (float)ty / 8 },
                    .flags = flags,
                    .age = age * 1000,
                    .track = track * 1000,
                    .late = late * 1000,
                    .dx = (float)dx / 8,
                    .dy = (float)dy / 8 };
        if (count && r->at <= rows[count - 1].at) continue;
        if (n >= 13) {
            attitude a = { .valid = true,
                           .turned = n >= 14,
                           .pitch = (float)pitch / 572.9578f,
                           .roll = (float)roll / 572.9578f,
                           .heading = n >= 14 ? (float)heading / 57.29578f : 0 };
            /* when it was read is not known: when it was first different, then */
            a.at = last.valid && a.pitch == last.pitch && a.roll == last.roll && a.heading == last.heading
                       ? last.at
                       : r->at + 1;
            r->tilt = last = a;
        }
        count++;
    }
    fclose(f);
    return count > 1 && with.w > 0 && with.w <= 1920 && with.h > 0 && with.h <= 1080 && with.k > 0;
}

static float made_up(unsigned *state) {
    *state ^= *state << 13, *state ^= *state >> 17, *state ^= *state << 5;
    return (float)(*state >> 8) / 16777216.0f;
}

/* The spots and the horizon for every picture, and when each was to be seen. */
static bool look_over(void) {
    spots = calloc((size_t)count, sizeof *spots);
    if (!spots) return false;
    unsigned state = 77;
    const float w = (float)with.w, h = (float)with.h;
    horizon_state level = { 0 };
    for (int i = 0; i < count; i++) {
        row *r = &rows[i];
        const motion m = { r->step.a, r->step.b, r->step.tx * with.k, r->step.ty * with.k };
        for (int s = 0; s < SPOTS; s++) {
            float *p = spots[i][s];
            if (i) {
                const float *q = spots[i - 1][s];
                p[0] = m.a * q[0] - m.b * q[1] + m.tx;
                p[1] = m.b * q[0] + m.a * q[1] + m.ty;
            }
            if (!i || fabsf(p[0]) > w * .6f || fabsf(p[1]) > h * .6f) {
                p[0] = (made_up(&state) - .5f) * 1.15f * w;
                p[1] = (made_up(&state) - .5f) * 1.15f * h;
            }
        }
        horizon_update(&level, m, r->flags & MOTION_KNOWN, false, &r->tilt, (float)with.camera * .0174532925f,
                       HORIZON_FOCAL * w, r->at);
        r->level = level.now;
        const int64_t on = (int64_t)r->at - r->age, card = (int64_t)r->at + r->late + with.display * 1000;
        r->on = on > 0 ? (uint64_t)on : 0;
        r->card = card > 0 ? (uint64_t)card : 0;
        if (i && r->on < rows[i - 1].on) r->on = rows[i - 1].on;
        if (i && r->card < rows[i - 1].card) r->card = rows[i - 1].card;
    }
    return true;
}

static game g;
static follower follow;
static uint64_t latency;
static uint32_t *card, *shown; /* as last drawn; as it is on the screen: of the picture before */
static int done;               /* pictures that went through the game */

/* One picture through the game, as main.c does it. */
static void play(FILE *table, bool drawing) {
    const row *r = &rows[done];
    const int w = with.w, h = with.h;
    const uint64_t now = r->at + (uint64_t)r->track + 1000000u; /* the game's clock does not begin at 0 */
    const int64_t until = (int64_t)with.display * 1000 + r->age;
    const sighting v = { .kind = 1, .step = r->step, .known = r->flags & MOTION_KNOWN, .at = r->at };
    const unsigned kills = g.kills, dodged = g.dodged;
    const uint64_t hurt = g.hurt_at, over = g.over_at;
    follow.under.dx = r->dx;
    follow.under.dy = r->dy;
    frame_update(&g, &follow, &v, now, done ? r->at - rows[done - 1].at : 0,
                 latency + (until > 0 ? (uint64_t)until : 0), with.k, w, h, &r->tilt, NULL);
    latency = latency ? (latency * 7 + (uint64_t)r->late) / 8 : (uint64_t)r->late;
    const double ms = (double)r->at / 1000;
    for (int i = 0; i < G_MONSTERS; i++) {
        g_monster *a = &g.a[i];
        if (!a->used || a->died) continue;
        if (r->flags & MOTION_GROUND) game_stand(&g, a, r->dx * with.k, r->dy * with.k, 1, false, -1, w, h);
        const g_monster seen = game_seen(&g, a, w, h);
        fprintf(table, "at %.0f %llu %d %.1f %.1f %.1f %.1f %.1f %.0f %d %d\n", ms,
                (unsigned long long)a->born, a->kind, (double)a->x, (double)a->y, (double)seen.x,
                (double)seen.y, (double)seen.size, (double)r->card / 1000, v.known, g.target == i);
    }
    if (g.kills > kills) fprintf(table, "kill %.0f %u %u %d\n", ms, g.kills, g.score, game_times(&g));
    if (g.dodged > dodged) fprintf(table, "dodged %.0f\n", ms);
    if (g.hurt_at != hurt && g.hurt_at) fprintf(table, "hurt %.0f %d\n", ms, g.health);
    if (g.over_at && !over) fprintf(table, "over %.0f %u\n", ms, g.score);
    if (drawing) game_draw(&g, now, card, w, h);
    done++;
}

/* The drone's picture i: sky, ground and the spots, half the card's size. */
static void landscape(uint8_t *out, int i) {
    const horizon z = rows[i].level;
    const float s = sinf(z.lean), c = cosf(z.lean), by = (float)with.h / OUT_H;
    for (int y = 0; y < OUT_H; y++)
        for (int x = 0; x < OUT_W; x++) {
            const float u = ((float)x - OUT_W / 2.0f) * by, v = ((float)y - OUT_H / 2.0f) * by;
            const float below = u * s + v * c - z.drop;
            uint8_t *p = out + ((size_t)y * OUT_W + (size_t)x) * 3;
            p[0] = below > 0 ? 74 : 128;
            p[1] = below > 0 ? 92 : 146;
            p[2] = below > 0 ? 58 : 168;
        }
    for (int n = 0; n < SPOTS; n++) {
        const int cx = (int)(spots[i][n][0] / by) + OUT_W / 2, cy = (int)(spots[i][n][1] / by) + OUT_H / 2;
        for (int y = cy - 2; y <= cy + 2; y++)
            for (int x = cx - 2; x <= cx + 2; x++)
                if (x >= 0 && y >= 0 && x < OUT_W && y < OUT_H) {
                    uint8_t *p = out + ((size_t)y * OUT_W + (size_t)x) * 3;
                    for (int k = 0; k < 3; k++) p[k] = (uint8_t)(p[k] * 5 / 8);
                }
    }
}

/* The card over it, every pixel the mean of those it stands for (two by two with a card of 1080 lines). */
static void over_it(uint8_t *out, const uint32_t *px) {
    const int by = with.h / OUT_H ? with.h / OUT_H : 1, w = with.w / by, h = with.h / by;
    for (int y = 0; y < h && y < OUT_H; y++)
        for (int x = 0; x < w; x++) {
            const int to = x + (OUT_W - w) / 2;
            if (to < 0 || to >= OUT_W) continue;
            unsigned sum[3] = { 0, 0, 0 }, alpha = 0;
            for (int i = 0; i < by * by; i++) {
                const uint32_t c = px[(size_t)(y * by + i / by) * (size_t)with.w + (size_t)(x * by + i % by)];
                const unsigned a = c >> 24;
                alpha += a;
                for (int k = 0; k < 3; k++) sum[k] += (c >> (16 - 8 * k) & 255) * a;
            }
            uint8_t *p = out + ((size_t)y * OUT_W + (size_t)to) * 3;
            const unsigned all = 255u * (unsigned)(by * by);
            for (int k = 0; k < 3; k++) p[k] = (uint8_t)((sum[k] + p[k] * (all - alpha)) / all);
        }
}

/* What is on the screen at `t`, to standard output. Times have to come in order. */
static bool screen_at(uint64_t t, FILE *table) {
    static uint8_t out[OUT_W * OUT_H * 3];
    static int seen;
    while (seen + 1 < count && rows[seen + 1].on <= t) seen++;
    while (done < count && rows[done].card <= t) {
        play(table, true);
        memcpy(shown, card, (size_t)with.w * (size_t)with.h * 4);
    }
    landscape(out, seen);
    over_it(out, shown);
    return fwrite(out, sizeof out, 1, stdout) == 1;
}

int main(int argc, char **argv) {
    if (argc < 7 || !read_log(argv[1])) {
        fprintf(stderr, "replay: not a motion log: %s\n", argc > 1 ? argv[1] : "");
        return 2;
    }
    FILE *table = fopen(argv[2], "w");
    if (!table) return 2;
    if (atoi(argv[4]) >= 0) with.camera = atoi(argv[4]);
    if (atoi(argv[5]) >= 0) with.aim = atoi(argv[5]);
    const int fps = atoi(argv[6]);
    const size_t size = (size_t)with.w * (size_t)with.h * 4;
    card = calloc(1, size);
    shown = calloc(1, size);
    if (!card || !shown || !look_over()) return 2;
    game_init(&g, (uint32_t)strtoul(argv[3], NULL, 10));
    g.turn_only = with.aim;
    g.led = with.predict;
    g.soft = with.soft;
    g.level = with.level >= 0 && with.level < G_LEVELS ? with.level : G_NORMAL;
    g.k1 = (float)with.lens / 100;
    g.walking = true;
    g.max_share = .5f;
    follow.camera = (float)with.camera * .0174532925f;
    bool ok = true;
    const uint64_t end = rows[count - 1].at;
    if (fps > 0)
        for (uint64_t i = 0; ok && i * 1000000 / (uint64_t)fps <= end; i++)
            ok = screen_at(i * 1000000 / (uint64_t)fps, table);
    else
        for (int i = 7; ok && i < argc; i++) ok = screen_at(strtoull(argv[i], NULL, 10) * 1000, table);
    while (done < count) play(table, false);
    fprintf(table, "end %.0f kills %u shots %u hits %u dodged %u spawned %u\n", (double)end / 1000, g.kills,
            g.shots, g.hits, g.dodged, g.spawned);
    return fclose(table) == 0 && ok ? 0 : 1;
}
