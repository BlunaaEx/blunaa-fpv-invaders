// SPDX-License-Identifier: AGPL-3.0-or-later
/* See horizon.h. */
#include "horizon.h"
#include <math.h>
#include <string.h>

#define PI 3.14159265f

#define SETTLE_S     .08f     /* the horizon goes to where it is said to be within this time */
#define BLIND_FOR_US 300000u  /* so long after the tracker was blind the readings may still be of before */
#define STALE_US     1500000u /* a reading older than this counts for nothing */
#define GAIN         1.2f     /* `gain` before anything has been learned */

/* -pi .. pi */
static float wrap(float a) { return a - 2 * PI * floorf((a + PI) / (2 * PI)); }

/* the horizon with the camera looking up by `up`; almost straight up or down it is far away, but not without end */
static horizon at_angle(float up, float lean, float focal) {
    return (horizon){ focal * tanf(fmaxf(-1.47f, fminf(1.47f, up))), wrap(lean) };
}

horizon horizon_of(float pitch, float roll, float camera, float focal) {
    /* the pull of gravity seen from the camera: forward, right, down */
    const float level = cosf(roll) * cosf(pitch);
    const float ahead = -sinf(pitch) * cosf(camera) - level * sinf(camera);
    const float right = sinf(roll) * cosf(pitch), down = level * cosf(camera) - sinf(pitch) * sinf(camera);
    return at_angle(atan2f(-ahead, hypotf(right, down)), atan2f(right, down), focal);
}

float horizon_below(horizon z, float x, float y) { return x * sinf(z.lean) + y * cosf(z.lean) - z.drop; }

float horizon_slope(horizon z, float focal, float x, float y) {
    const float up = atanf(z.drop / focal), along = x * cosf(z.lean) - y * sinf(z.lean);
    const float below = horizon_below(z, x, y);
    return below * cosf(up) / hypotf(focal * cosf(up) + (z.drop + below) * sinf(up), along);
}

void horizon_put(horizon z, float focal, float slope, float *x, float *y) {
    const float up = atanf(z.drop / focal), along = *x * cosf(z.lean) - *y * sinf(z.lean);
    /* horizon_slope solved for `below`, a quadratic equation: below = t * hypot(ahead + below * sin up, along) */
    const float t = slope / cosf(up), s = sinf(up), ahead = focal * cosf(up) + z.drop * s;
    const float p = 1 - t * t * s * s;
    float below = copysignf(3 * focal, slope); /* more than a right angle from where the camera looks */
    if (p > 1e-3f)
        below = (t * t * s * ahead +
                 t * sqrtf(t * t * s * s * ahead * ahead + p * (ahead * ahead + along * along))) /
                p;
    const float down = z.drop + fmaxf(-3 * focal, fminf(3 * focal, below));
    *x = along * cosf(z.lean) + down * sinf(z.lean);
    *y = down * cosf(z.lean) - along * sinf(z.lean);
}

/* what had been seen at `when` */
static tilt_sum seen_at(const horizon_state *s, uint64_t when) {
    const unsigned kept = s->n < HORIZON_PAST ? s->n : HORIZON_PAST;
    unsigned i = s->n - 1;
    while (s->n - i < kept && s->past[i % HORIZON_PAST].at > when) i--;
    return s->past[i % HORIZON_PAST].sum;
}

/* when the drone was as a reading says */
static uint64_t made_at(const horizon_state *s, uint64_t read_at) {
    return read_at - (uint64_t)s->delay * HORIZON_DELAY_US;
}

static float up_of(horizon z, float focal) { return atanf(z.drop / focal); }

/* The picture is 4 by 3: what a flat picture adds towards its edges grows with the square of the distance.
 * Not measured against the heading, because flying sideways looks the same as turning. */
static float wide_for(float gain) { return 1 + (gain - 1) * 16 / 9; }

/* Two readings and what the tracker saw between them: how late are they, and how much too much does it see? */
static void learn(horizon_state *s, float up, float lean) {
    if (hypotf(up, lean) < .006f) return; /* a third of a degree: nothing to learn from */
    int best = 0;
    for (int d = 0; d < HORIZON_DELAYS; d++) {
        const tilt_sum a = seen_at(s, s->before.at - (uint64_t)d * HORIZON_DELAY_US),
                       b = seen_at(s, s->last.at - (uint64_t)d * HORIZON_DELAY_US);
        const float off = hypotf((b.up - a.up) / s->gain - up, wrap(b.lean - a.lean) - lean);
        s->miss[d] = s->miss[d] * .97f + off;
        if (s->miss[d] < s->miss[best]) best = d;
        if (d == s->delay) {
            s->both = s->both * .99f + (b.up - a.up) * up;
            s->own = s->own * .99f + up * up;
            s->fit[0] = s->fit[0] * .99f + wrap(b.lean - a.lean) * lean;
            s->fit[1] = s->fit[1] * .99f + lean * lean;
        }
    }
    if (s->miss[best] < s->miss[s->delay] * .9f) s->delay = best;
    /* a few degrees of tilting have to be there before the first guess is given up */
    s->gain = fmaxf(1, fminf(1.5f, (s->both + GAIN * .02f) / (s->own + .02f)));
    s->wide = wide_for(s->gain);
}

/* a new reading */
static void take(horizon_state *s, const attitude *a, float camera, float focal) {
    s->before = s->last;
    s->last = *a;
    s->last.heading = s->before.heading + wrap(a->heading - s->before.heading);
    const horizon was = horizon_of(s->before.pitch, s->before.roll, camera, focal),
                  is = horizon_of(a->pitch, a->roll, camera, focal);
    const float up = up_of(is, focal) - up_of(was, focal), lean = wrap(is.lean - was.lean);
    const float took = (float)(s->last.at - s->before.at) / 1e6f;
    s->speed = (tilt_sum){ 0, 0, 0 };
    if (took > .4f) return;
    s->speed =
        (tilt_sum){ up / took * s->gain,
                    a->turned ? (s->last.heading - s->before.heading) / took * s->wide : 0, lean / took };
    if (!s->blind) learn(s, up, lean);
}

/* the heading at a time between the last two readings */
static float heading_at(const horizon_state *s, uint64_t when) {
    const float all = (float)(s->last.at - s->before.at),
                part = (float)(int64_t)(made_at(s, s->last.at) - when);
    if (all <= 0 || part <= 0) return s->last.heading;
    return s->last.heading - (s->last.heading - s->before.heading) * fminf(1, part / all);
}

/* How far the drone has turned without the tracker seeing it, from the heading. */
static float missed_turn(horizon_state *s) {
    const uint64_t made = made_at(s, s->last.at);
    if (!s->last.turned || !s->before.turned || made < s->sure_at) return 0;
    if (!s->has_heading) {
        s->sure_heading = heading_at(s, s->sure_at);
        s->has_heading = true;
    }
    const float turned = s->last.heading - s->sure_heading, so_far = seen_at(s, made).turn - s->sure_turn;
    if (s->blind) return turned * s->wide - so_far;
    if (fabsf(turned) > .17f) s->turn_seen = so_far / turned; /* ten degrees: enough to compare whole ones */
    return 0;
}

motion horizon_update(horizon_state *s, motion step, bool known, bool recognised, const attitude *a,
                      float camera, float focal, uint64_t now) {
    if (!a || !a->valid || now >= a->at + STALE_US) { /* no flight data: the drone is taken to hover */
        s->real = s->blind = false;
        s->now = horizon_of(0, 0, camera, focal);
        return motion_still();
    }
    const horizon said = horizon_of(a->pitch, a->roll, camera, focal);
    if (!s->real) {
        memset(s, 0, sizeof *s);
        s->real = true;
        s->now = said;
        s->last = *a;
        s->gain = GAIN;
        s->wide = wide_for(GAIN);
        s->delay = 2;
        s->past[0].at = s->sure_at = now;
        s->n = 1;
    }
    const float dt = fminf((float)(now - s->past[(s->n - 1) % HORIZON_PAST].at) / 1e6f, .1f);
    horizon moved = s->now; /* by what the tracker saw */
    float along = 0;
    if (known) {
        moved.lean = wrap(moved.lean - atan2f(step.b, step.a));
        moved.drop += step.tx * sinf(moved.lean) + step.ty * cosf(moved.lean);
        s->sum.up += (step.tx * sinf(moved.lean) + step.ty * cosf(moved.lean)) / focal;
        s->sum.turn -= (step.tx * cosf(moved.lean) - step.ty * sinf(moved.lean)) / focal;
        s->sum.lean -= atan2f(step.b, step.a);
    } else {
        s->blind_at = now;
        if (now - a->at < 250000u) { /* the speed between the last readings stands in for it */
            s->sum.up += s->speed.up * dt;
            s->sum.turn += s->speed.turn * dt;
            s->sum.lean += s->speed.lean * dt;
            along = s->speed.turn * dt;
        }
    }
    if (recognised) s->blind_at = 0;
    s->blind = s->blind_at && now - s->blind_at < BLIND_FOR_US;
    s->past[s->n % HORIZON_PAST].at = now;
    s->past[s->n % HORIZON_PAST].sum = s->sum;
    s->n++;
    if (a->at != s->last.at) {
        take(s, a, camera, focal);
        const float missed = missed_turn(s);
        s->sum.turn += missed;
        for (int i = 0; i < HORIZON_PAST; i++) s->past[i].sum.turn += missed;
        along += missed;
    }
    /* counted from here once the tracker goes blind; while it sees, for ten degrees or two seconds */
    if (recognised || (!s->blind && (now - s->sure_at > 2000000u ||
                                     (s->has_heading && fabsf(s->last.heading - s->sure_heading) > .17f)))) {
        s->sure_at = now;
        s->sure_turn = s->sum.turn;
        s->has_heading = false;
    }
    /* the last reading, and what has been seen since it was made */
    const tilt_sum then = seen_at(s, made_at(s, a->at)), before = s->past[(s->n - 2) % HORIZON_PAST].sum;
    const float up = up_of(said, focal) + (s->sum.up - then.up) / s->gain,
                tilt = said.lean + s->sum.lean - then.lean;
    /* a new reading always corrects a little: not in one jump */
    const float up_so = up_of(s->now, focal) + (s->sum.up - before.up) / s->gain,
                tilt_so = s->now.lean + s->sum.lean - before.lean;
    const float share = s->blind ? 1 : 1 - expf(-dt / SETTLE_S);
    s->now = at_angle(up_so + (up - up_so) * share, tilt_so + wrap(tilt - tilt_so) * share, focal);
    if (!s->blind) return motion_still();
    const float lean = wrap(s->now.lean - moved.lean), drop = s->now.drop - moved.drop;
    return (motion){ cosf(lean), -sinf(lean), drop * sinf(s->now.lean) - along * focal * cosf(s->now.lean),
                     drop * cosf(s->now.lean) + along * focal * sinf(s->now.lean) };
}
