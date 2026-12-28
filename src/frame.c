// SPDX-License-Identifier: AGPL-3.0-or-later
/* See frame.h. */
#include "frame.h"
#include "sound.h"

void frame_update(game *g, follower *f, const sighting *v, uint64_t now, uint64_t dt_us, uint64_t latency_us,
                  float k, int w, int h) {
    g->tracking = v->known;
    game_move(g, v->step, k, w, h);
    if (v->known || v->returned || v->serial != f->last_serial)
        game_place(g, v->place, v->serial, v->from, v->returned, k, w, h);
    f->last_serial = v->serial;
    const motion step = { v->step.a, v->step.b, v->step.tx * k, v->step.ty * k };
    g->lead = predict(&f->pre, step, v->known, dt_us, latency_us, w);
    if (g->soft) g->lead = predict_steady(&f->pre, g->lead, step, v->known, dt_us, w);
    else f->pre.steady = false;

    /* sounds follow from what changed during the step */
    const unsigned shots = g->shots;
    const bool reloading = g->reload_at != 0;
    const int weapon = g->weapon;                  /* before a kill brings the next one */
    game_step(g, now, w, h);
    if (g->shots != shots) sound_play(weapon);
    if (!reloading && g->reload_at) sound_play(SOUND_RELOAD);
    if (reloading && !g->reload_at) sound_play(SOUND_READY);
}
