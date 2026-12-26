// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The picture is analysed and drawn some time after the camera took it. From the last movements:
 * how far it will have moved on by then. Careful on purpose: of the last two speeds the smaller
 * counts, nothing when the direction turned, four fifths of it, and never more than a tenth of
 * the picture.
 */
#ifndef FPV_INVADERS_PREDICT_H
#define FPV_INVADERS_PREDICT_H
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include "track.h"

#define PREDICT_MAX_US 150000u

typedef struct { float v[4]; bool have; } predictor;     /* per us: x, y, roll, zoom */

/* one quantity: now and before are speeds per us, lead the time to look ahead, max the limit */
static inline float predict_part(float now, float before, float lead, float max) {
    if (now * before <= 0) return 0;
    float x = (fabsf(now) < fabsf(before) ? now : before) * lead * 0.8f;
    return x > max ? max : x < -max ? -max : x;
}

/* step: movement since the previous picture, dt_us ago, in card px; width: of the card */
static inline motion predict(predictor *p, motion step, bool known, uint64_t dt_us, uint64_t lead_us, int width) {
    if (!known || !dt_us || dt_us > 1000000u) { p->have = false; return motion_still(); }
    const float dt = (float)dt_us;
    const float v[4] = { step.tx / dt, step.ty / dt, atan2f(step.b, step.a) / dt, (hypotf(step.a, step.b) - 1) / dt };
    const float lead = (float)(lead_us < PREDICT_MAX_US ? lead_us : PREDICT_MAX_US);
    const float max[4] = { (float)width / 10, (float)width / 10, 0.05f, 0.05f };
    float out[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < 4; i++) {
        if (p->have) out[i] = predict_part(v[i], p->v[i], lead, max[i]);
        p->v[i] = v[i];
    }
    p->have = true;
    return (motion){ (1 + out[3]) * cosf(out[2]), (1 + out[3]) * sinf(out[2]), out[0], out[1] };
}
#endif
