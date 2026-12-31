// SPDX-License-Identifier: AGPL-3.0-or-later
/* See frame.h. */
#include "frame.h"
#include "record.h"
#include "sound.h"

/* to the headphones and into the recording */
static void play(int which, int side, uint64_t now) {
    sound_play(which, side);
    record_play(which, side, now);
}

void frame_update(game *g, follower *f, const sighting *v, uint64_t now, uint64_t dt_us, uint64_t latency_us,
                  float k, int w, int h, const attitude *flight) {
    /* the readout: a short gap, as in a quick pan, does not turn it to LOST */
    if (v->known) {
        f->losing = false;
        g->tracking = true;
    } else {
        if (!f->losing) {
            f->losing = true;
            f->lost_at = now;
        }
        if (now - f->lost_at >= FRAME_LOST_US) g->tracking = false;
    }
    const motion step = { v->step.a, v->step.b, v->step.tx * k, v->step.ty * k };
    const motion missed = horizon_update(&f->level, step, v->known, v->returned, flight, f->camera,
                                         HORIZON_FOCAL * (float)w, now);
    game_move(g, v->step, k, w, h);
    game_carry(g, missed, v->place, w, h);
    if (v->known || v->returned || v->serial != f->last_serial)
        game_place(g, v->place, v->serial, v->from, v->returned, k, w, h);
    game_horizon(g, f->level.now, f->level.real, w, h); /* after the places: up and down it knows better */
    f->last_serial = v->serial;
    g->lead = predict(&f->pre, step, v->known, dt_us, latency_us, w);
    if (g->soft)
        g->lead = predict_steady(&f->pre, g->lead, step, v->known, dt_us, w);
    else
        f->pre.steady = false;

    game_step(g, now, w, h);
    for (int i = 0; i < g->nevents; i++) play(g->events[i], g->sides[i], now);
    /* a saw that is not cutting idles */
    if (G_ARMS[g->weapon].melee && !g->over_at && now - f->idle_at >= 400000u &&
        now - g->shot_at >= 400000u) {
        play(PK_S_SAW_IDLE, 0, now);
        f->idle_at = now;
    }
}
