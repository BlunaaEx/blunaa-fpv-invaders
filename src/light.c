// SPDX-License-Identifier: AGPL-3.0-or-later
/* See light.h. */
#include "light.h"
#include <math.h>

#define MIDDLE    105.f /* a surrounding of this brightness leaves the monster as painted */
#define DARKEST   .6f
#define BRIGHTEST 1.15f
#define TINT      .35f /* the share of the surrounding's colour it takes on, */
#define MOST      .16f /* ... at most this much of a channel */
#define SLOW_S    .5f

static float within(float v, float low, float high) { return fmaxf(low, fminf(high, v)); }

void light_step(lighting *l, const light_map *m, float x, float y, float size, uint64_t dt_us) {
    /* the fields around the monster and under it */
    const float reach_x = fmaxf(size * .6f, 1.2f / LIGHT_W), reach_y = fmaxf(size * .8f, 1.2f / LIGHT_H);
    float sum[3] = { 0 }, n = 0;
    for (int j = 0; j < LIGHT_H; j++)
        for (int i = 0; i < LIGHT_W; i++) {
            if (fabsf(((float)i + .5f) / LIGHT_W - x) > reach_x ||
                fabsf(((float)j + .5f) / LIGHT_H - y) > reach_y)
                continue;
            sum[0] += m->y[j][i];
            sum[1] += (float)m->u[j][i] - 128;
            sum[2] += (float)m->v[j][i] - 128;
            n++;
        }
    if (n > 0) {
        const float grey = sum[0] / n, u = sum[1] / n, v = sum[2] / n, base = fmaxf(grey, 40);
        /* the eye takes half the light for more than half as bright: the root does the same */
        const float gain = within(sqrtf(grey / MIDDLE), DARKEST, BRIGHTEST);
        const float colour[3] = { 1.772f * u / base, (-.344f * u - .714f * v) / base, 1.402f * v / base };
        const float share = !l->set ? 1 : 1 - expf(-(float)dt_us / 1e6f / SLOW_S);
        for (int k = 0; k < 3; k++) {
            const float want = gain * (1 + within(TINT * colour[k], -MOST, MOST));
            l->now[k] = l->set ? l->now[k] + (want - l->now[k]) * share : want;
        }
    } else if (!l->set)
        l->now[0] = l->now[1] = l->now[2] = 1;
    for (int k = 0; k < 3; k++) /* a whole step off before it changes, so that it does not go to and fro */
        if (!l->set || fabsf(l->now[k] * 16 - (float)l->shade[k]) > .8f)
            l->shade[k] = (uint8_t)lroundf(l->now[k] * 16);
    l->set = true;
}
