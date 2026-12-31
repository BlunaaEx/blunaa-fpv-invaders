// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host test: flights through a made-up garden, seen by the real tracker and played by the real game.
 * Where a monster belongs is known exactly, so it can be measured how far off it is: with the
 * tracker alone, and with the drone's pitch and roll as they come out of the flight controller's OSD
 * (12 times a second, in tenths of a degree, 45 ms late; the heading in whole degrees).
 *
 * A flat, undistorted lens is assumed; the real one is not measured. So the numbers say whether the
 * readings help and by how much, not how large the errors are on the goggles.
 */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "frame.h"
#include "record.h"
#include "sound.h"

void sound_play(int which, int side) {
    (void)which;
    (void)side;
}
void record_play(int which, int side, uint64_t now) {
    (void)which;
    (void)side;
    (void)now;
}

#define PI     3.14159265f
#define PW     240 /* the reduced picture */
#define PH     180
#define K      6.0f /* card px per px of it */
#define W      1440
#define H      1080
#define FOCAL  (HORIZON_FOCAL * W / K)
#define CAMERA .35f /* the camera points up by 20 degrees */
#define FPS    30

/* ---- the garden ------------------------------------------------------------------------------ */

static float spot(int x, int y, int s) {
    unsigned n = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2246822519u;
    n = (n ^ n >> 13) * 1274126177u;
    return (float)((n ^ n >> 16) & 0xffff) / 65535.0f;
}
static float smooth(float x, float y, int s) {
    const int ix = (int)floorf(x), iy = (int)floorf(y);
    float u = x - (float)ix, v = y - (float)iy;
    u = u * u * (3 - 2 * u);
    v = v * v * (3 - 2 * v);
    return (spot(ix, iy, s) * (1 - u) + spot(ix + 1, iy, s) * u) * (1 - v) +
           (spot(ix, iy + 1, s) * (1 - u) + spot(ix + 1, iy + 1, s) * u) * v;
}
static float rough(float x, float y, int s) {
    return .6f * smooth(x, y, s) + .4f * smooth(x * 2.7f, y * 2.7f, s + 1);
}

/* metres; x to the right of the start, y ahead, z up; angles in rad, yaw to the right */
typedef struct {
    float x, y, z, yaw, pitch, roll;
} pose;
typedef struct {
    float ahead[3], right[3], down[3];
} camera_axes;

static camera_axes looks(pose p) {
    const float cy = cosf(p.yaw), sy = sinf(p.yaw), cp = cosf(p.pitch), sp = sinf(p.pitch);
    const float cr = cosf(p.roll), sr = sinf(p.roll), cc = cosf(CAMERA), sc = sinf(CAMERA);
    const float ahead[3] = { sy * cp, cy * cp, sp }, right[3] = { cy, -sy, 0 },
                up[3] = { -sy * sp, -cy * sp, cp };
    camera_axes a;
    for (int i = 0; i < 3; i++) {
        const float r = right[i] * cr - up[i] * sr, u = up[i] * cr + right[i] * sr;
        a.ahead[i] = ahead[i] * cc + u * sc;
        a.right[i] = r;
        a.down[i] = ahead[i] * sc - u * cc;
    }
    return a;
}

/* walls, a shed, posts: middle x, y, half width, height, direction */
static const float WALL[][5] = {
    { 0, 14, 5, 3, 0 },         { -9, 9, 3, 2.2f, 1.1f }, { 10, 8, 2.5f, 2.6f, -.9f },
    { -4, 6, .35f, 2.4f, .2f }, { 5, 5.5f, .3f, 2, .1f }, { 12, -4, 5, 3, 1.5f },
    { -12, -5, 5, 3, 1.5f },    { 15, 14, 2, 6, .7f },    { -14, 15, 2, 7, -.7f },
};

static float shade(const float o[3], const float d[3]) {
    float near = 1e9f, grey;
    if (d[2] < -1e-4f) { /* grass */
        near = -o[2] / d[2];
        const float far = fminf(near, 60);
        grey =
            (60 + 140 * rough((o[0] + d[0] * near) * 1.3f, (o[1] + d[1] * near) * 1.3f, 1)) * (1 - far / 80) +
            1.5f * far;
    } else { /* hills and sky */
        const float az = atan2f(d[0], d[1]), el = atanf(d[2] / hypotf(d[0], d[1]));
        grey = el < .05f + .09f * smooth(az * 4, 0, 40) ? 70 + 60 * rough(az * 20, el * 20, 41)
                                                        : 190 + 40 * smooth(az * 3, el * 5, 42);
    }
    for (int i = 0; i < (int)(sizeof WALL / sizeof *WALL); i++) {
        const float *w = WALL[i], c = cosf(w[4]), s = sinf(w[4]), across = d[0] * s + d[1] * c;
        if (fabsf(across) < 1e-5f) continue;
        const float t = ((w[0] - o[0]) * s + (w[1] - o[1]) * c) / across;
        if (t <= .1f || t >= near) continue;
        const float along = (o[0] + d[0] * t - w[0]) * c - (o[1] + d[1] * t - w[1]) * s, z = o[2] + d[2] * t;
        if (fabsf(along) > w[2] || z > w[3] || z < 0) continue;
        near = t;
        grey = 40 + 170 * rough(along * 2.2f + (float)i * 17, z * 2.2f, 50 + i);
    }
    return grey;
}

static void film(pose p, float light, uint8_t *out) {
    const camera_axes a = looks(p);
    const float o[3] = { p.x, p.y, p.z };
    for (int y = 0; y < PH; y++)
        for (int x = 0; x < PW; x++) {
            const float u = ((float)x + .5f - PW / 2.0f) / FOCAL, v = ((float)y + .5f - PH / 2.0f) / FOCAL;
            float d[3];
            for (int i = 0; i < 3; i++) d[i] = a.ahead[i] + u * a.right[i] + v * a.down[i];
            const float grey = shade(o, d) * light + 6 * spot(x, y, rand()) - 3;
            out[y * PW + x] = (uint8_t)fmaxf(0, fminf(255, grey));
        }
}

/* where a place in the garden is on the card. false: behind the camera */
static bool on_card(pose p, const float q[3], float *x, float *y) {
    const camera_axes a = looks(p);
    const float d[3] = { q[0] - p.x, q[1] - p.y, q[2] - p.z };
    float ahead = 0, right = 0, down = 0;
    for (int i = 0; i < 3; i++) {
        ahead += d[i] * a.ahead[i];
        right += d[i] * a.right[i];
        down += d[i] * a.down[i];
    }
    if (ahead < .05f) return false;
    *x = W / 2.0f + K * FOCAL * right / ahead;
    *y = H / 2.0f + K * FOCAL * down / ahead;
    return true;
}

/* ---- the flights ----------------------------------------------------------------------------- */

static float ease(float t) { return .5f - .5f * cosf(PI * fmaxf(0, fminf(1, t))); }

enum { CURVES, NODS, COVERED, SWINGS, AWAY, ROUND, FORWARD, CLIMB, FLIGHTS };
static const struct {
    const char *name;
    float seconds;
} FLIGHT[FLIGHTS] = { [CURVES] = { "curves with roll", 5 },      [NODS] = { "nodding", 4 },
                      [COVERED] = { "lens covered, turned", 5 }, [SWINGS] = { "fast swings", 6 },
                      [AWAY] = { "a flick away and back", 6 },   [ROUND] = { "looking around", 10 },
                      [FORWARD] = { "5 m forward", 7 },          [CLIMB] = { "up 1.6 m and down", 9 } };

static pose flown(int which, float t) {
    pose p = { 0, 0, 1.6f, 0, 0, 0 };
    switch (which) {
    case CURVES:
        p.roll = .5f * sinf(t * 1.7f);
        p.pitch = .15f * sinf(t * 1.1f);
        p.yaw = .25f * sinf(t * .6f);
        break;
    case NODS: p.pitch = t < 3.5f ? .4f * sinf(t * 1.8f) : 0; break;
    case COVERED:
        p.yaw = .45f * ease((t - 1) / .8f);
        p.pitch = -.25f * ease((t - 1) / .8f);
        p.roll = .2f * ease((t - 1) / .8f);
        break;
    case SWINGS: p.yaw = t < 5 ? 1.1f * sinf(t * 3.6f) : 1.1f * sinf(18); break;
    case AWAY:
        p.yaw = 2 * ease((t - 1) / .35f) - 2 * ease((t - 4) / .35f);
        p.roll = t > 1 && t < 1.35f ? .4f * sinf(PI * (t - 1) / .35f) : 0;
        break;
    case ROUND: p.yaw = .8f * sinf(t * .9f); break;
    case FORWARD:
        p.y = 5 * ease(t / 6);
        p.pitch = t < 6 ? -.25f * sinf(PI * t / 6) : 0;
        break;
    default: p.z = 1.6f + 1.6f * ease((t - 1) / 2) - 1.6f * ease((t - 6) / 2); break;
    }
    return p;
}

/* how far off, px: across, up and down, on average (rms) and at the end; the lean in degrees */
typedef struct {
    float x, y, end_x, end_y, lean, line;
} error;

enum { ALONE, WITH_TILT, WITH_HEADING, WAYS };

static void fly(int which, error e[WAYS]) {
    static tracker t;
    static game g[WAYS];
    follower f[WAYS] = { 0 };
    memset(&t, 0, sizeof t);
    track_reset(&t);
    srand(1);
    const float at[3] = { 1.0f, which == FORWARD ? 9.0f : 5.0f, .9f };
    float x, y;
    assert(on_card(flown(which, 0), at, &x, &y));
    double sum[WAYS][4] = { { 0 } };
    int n = 0;
    attitude a = { 0 };
    uint64_t next = 0;
    memset(e, 0, WAYS * sizeof *e);
    for (int i = 0; i < (int)(FLIGHT[which].seconds * FPS); i++) {
        const uint64_t now = 1000000 + (uint64_t)i * 1000000 / FPS;
        const float sec = (float)i / FPS;
        const pose p = flown(which, sec);
        static uint8_t picture[PW * PH];
        film(p, which == COVERED && sec > .8f && sec < 2 ? .02f : 1, picture);
        sighting v = { .kind = 1, .fw = 720, .fh = 540, .shrink = 3 };
        v.known = track_step(&t, picture, PW, PH, &v.step);
        v.place = t.place;
        v.serial = t.serial;
        v.from = t.key_to_prev;
        v.returned = t.returned;
        if (now >= next) { /* a reading of 45 ms ago */
            const pose was = flown(which, fmaxf(0, sec - .045f));
            float north = floorf(was.yaw * 180 / PI);
            while (north < 0) north += 360;
            a = (attitude){ .valid = true,
                            .pitch = roundf(was.pitch * 1800 / PI) * PI / 1800,
                            .roll = roundf(was.roll * 1800 / PI) * PI / 1800,
                            .heading = north * PI / 180,
                            .at = now };
            next = now + 81000;
        }
        const bool seen = on_card(p, at, &x, &y) && x > 0 && x < W && y > 0 && y < H;
        const horizon truth = horizon_of(p.pitch, p.roll, CAMERA, K * FOCAL);
        n += seen;
        for (int k = 0; k < WAYS; k++) {
            if (!i) {
                game_init(&g[k], 1);
                g[k].next_spawn = UINT64_MAX;
                g[k].a[0] = (g_monster){ .x = x,
                                         .y = y,
                                         .size = 200,
                                         .hp = 99,
                                         .max_hp = 99,
                                         .used = true,
                                         .next_attack = UINT64_MAX };
                f[k].camera = CAMERA;
            }
            a.turned = k == WITH_HEADING;
            frame_update(&g[k], &f[k], &v, now, 33333, 0, K, W, H, k == ALONE ? NULL : &a);
            assert(g[k].a[0].used && g[k].tilted == (k != ALONE));
            const float ex = g[k].a[0].x - x, ey = g[k].a[0].y - y;
            const float lean = game_seen(&g[k], &g[k].a[0], W, H).lean - truth.lean;
            const float line = g[k].skyline.drop - truth.drop;
            if (seen) {
                sum[k][0] += ex * ex;
                sum[k][1] += ey * ey;
                sum[k][2] += lean * lean;
                sum[k][3] += line * line;
                e[k].end_x = ex;
                e[k].end_y = ey;
            }
        }
    }
    for (int k = 0; k < WAYS; k++) {
        e[k].x = (float)sqrt(sum[k][0] / n);
        e[k].y = (float)sqrt(sum[k][1] / n);
        e[k].lean = (float)sqrt(sum[k][2] / n) * 180 / PI;
        e[k].line = (float)sqrt(sum[k][3] / n);
    }
}

/* the plain geometry, against the picture taken by hand */
static void test_angles(void) {
    const float focal = K * FOCAL;
    /* hovering, the camera 15 degrees up: the horizon is below the middle by its tangent */
    horizon z = horizon_of(0, 0, 15 * PI / 180, focal);
    assert(fabsf(z.drop - .26795f * focal) < .1f && fabsf(z.lean) < 1e-5f);
    z = horizon_of(-15 * PI / 180, 0, 15 * PI / 180, focal); /* nose down by as much: in the middle */
    assert(fabsf(z.drop) < .1f);
    assert(horizon_of(.1f, 0, 0, focal).drop > 0 && horizon_of(-.1f, 0, 0, focal).drop < 0);
    z = horizon_of(0, .5f, 0, focal); /* right side down: down in the picture is to the right */
    assert(fabsf(z.lean - .5f) < 1e-5f && fabsf(z.drop) < .1f && horizon_below(z, 100, 0) > 40);
    /* standing on its nose, on its tail, on its back: a number all the same */
    static const float ODD[][2] = { { PI / 2, 0 }, { -PI / 2, 0 }, { 0, PI }, { PI, PI }, { 1.57f, -3 } };
    for (size_t i = 0; i < sizeof ODD / sizeof *ODD; i++) {
        z = horizon_of(ODD[i][0], ODD[i][1], CAMERA, focal);
        assert(fabsf(z.drop) < 11 * focal && fabsf(z.lean) <= PI + 1e-4f);
    }
    /* a point keeps its slope while the drone tilts and rolls on the spot, and comes back */
    for (int i = 0; i < 400; i++) {
        const float pitch = .5f * sinf((float)i * .37f), roll = .7f * sinf((float)i * .23f);
        const horizon a = horizon_of(0, 0, CAMERA, focal), b = horizon_of(pitch, roll, CAMERA, focal);
        const float x = -500 + 1000 * (float)(i % 21) / 20, y = -300 + 700 * (float)(i % 17) / 16;
        const float slope = horizon_slope(a, focal, x, y);
        float u = x, v = y;
        horizon_put(a, focal, slope, &u, &v); /* it is there already */
        assert(fabsf(u - x) < .5f && fabsf(v - y) < .5f);
        horizon_put(b, focal, slope, &u, &v);
        assert(isfinite(u) && isfinite(v) && fabsf(horizon_slope(b, focal, u, v) - slope) < 1e-3f);
    }
}

/* readings that stop, are too old or never come: the drone is taken to hover */
static void test_no_readings(void) {
    horizon_state s = { 0 };
    const float focal = K * FOCAL;
    const horizon level = horizon_of(0, 0, CAMERA, focal);
    const motion step = { 1, 0, 9, 9 };
    attitude a = { 0 };
    motion m = horizon_update(&s, step, true, false, NULL, CAMERA, focal, 1000000);
    assert(!s.real && s.now.drop == level.drop && m.a == 1 && !m.tx && !m.ty);
    m = horizon_update(&s, step, false, false, &a, CAMERA, focal, 1033000);
    assert(!s.real && !m.tx);
    a = (attitude){ .valid = true, .pitch = .2f, .roll = .1f, .at = 1060000 };
    m = horizon_update(&s, step, true, false, &a, CAMERA, focal, 1066000);
    assert(s.real && fabsf(s.now.lean - horizon_of(.2f, .1f, CAMERA, focal).lean) < 1e-4f && !m.tx && !m.ty);
    uint64_t now = 1066000;
    while (now < 1060000 + 1500000u) { /* the same old one for a while */
        assert(s.real);
        horizon_update(&s, motion_still(), true, false, &a, CAMERA, focal, now += 33000);
    }
    assert(!s.real && s.now.drop == level.drop && s.now.lean == 0);
    a.at = now; /* and here they are again */
    horizon_update(&s, motion_still(), true, false, &a, CAMERA, focal, now += 33000);
    assert(s.real);
}

int main(int argc, char **argv) {
    test_angles();
    test_no_readings();
    const int flights = argc > 1 ? atoi(argv[1]) : FLIGHTS; /* fewer: it takes a while */
    puts(
        "flight, px off            tracker alone | with pitch and roll | and heading | horizon px, lean deg");
    error e[FLIGHTS][WAYS];
    for (int i = 0; i < flights; i++) {
        fly(i, e[i]);
        printf("  %-22s", FLIGHT[i].name);
        for (int k = 0; k < WAYS; k++) printf(" %4.0f %4.0f  |", (double)e[i][k].x, (double)e[i][k].y);
        printf(" %3.0f %4.1f\n", (double)e[i][WITH_TILT].line, (double)e[i][WITH_TILT].lean);
    }
    for (int i = 0; i < flights; i++) { /* the horizon itself, and with it how the monsters stand */
        assert(e[i][WITH_TILT].lean < 4 && e[i][WITH_TILT].line < 25);
    }
    /* up and down it is better with the readings, and the heading helps where the tracker is blind */
    assert(e[CURVES][ALONE].lean > 10);
    assert(e[CURVES][WITH_TILT].y < .8f * e[CURVES][ALONE].y);
    assert(e[NODS][WITH_TILT].y < e[NODS][ALONE].y + 5);
    assert(e[COVERED][WITH_TILT].y < .7f * e[COVERED][ALONE].y);
    assert(e[COVERED][WITH_HEADING].x < .4f * e[COVERED][ALONE].x && e[COVERED][WITH_HEADING].y < 30);
    puts("flight: horizon, lean and height held by pitch and roll, turns by the heading ok");
    return 0;
}
