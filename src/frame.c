// SPDX-License-Identifier: AGPL-3.0-or-later
/* See frame.h. */
#include "frame.h"
#include <stddef.h>
#include "record.h"
#include "sound.h"

/* to the headphones and into the recording */
static void play(int which, int side, uint64_t now) {
    sound_play(which, side);
    record_play(which, side, now);
}

static g_monster *living(game *g) {
    for (int i = 0; i < G_MONSTERS; i++)
        if (g->a[i].used && !g->a[i].died) return &g->a[i];
    return NULL;
}

/* The ground under the living monster, looked for in the picture. moved: by how much the monster has just been
 * moved with the picture, card px. true: found, the monster stands on it, and it is where it was at first. */
static bool stand(game *g, follower *f, const sighting *v, const picture *pic, float k, const float moved[2],
                  int w, int h) {
    g_monster *a = living(g);
    if (!a || a->born != f->whose) ground_forget(&f->under);
    f->whose = a ? a->born : 0;
    if (!a) return false;
    ground_walk(&f->under, game_went(a), 0);
    if (f->no_ground) ground_forget(&f->under);
    if (!pic || f->no_ground) return false;
    const ground_view view = { pic->px, pic->w, pic->h };
    float x, y;
    game_ground(g, a, &x, &y);
    ground_point at = { x / k, y / k, a->size / k, f->turned };
    const bool again = !f->under.held; /* a correction after a gap, not a movement */
    if (!ground_follow(&f->under, view, &at, moved[0] / k, moved[1] / k, v->known)) return false;
    const bool sure = !f->under.guessed;
    game_stand(g, a, at.x * k - x, at.y * k - y, at.size * k / a->size, again && g->soft,
               sure && v->known ? v->place : -1, w, h);
    return sure;
}

void frame_update(game *g, follower *f, const sighting *v, uint64_t now, uint64_t dt_us, uint64_t latency_us,
                  float k, int w, int h, const attitude *flight, const picture *pic) {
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
    const g_monster *a = living(g);
    const float was[2] = { a ? a->x : 0, a ? a->y : 0 };
    game_move(g, v->step, k, w, h);
    game_carry(g, missed, v->place, w, h);
    f->turned -= atan2f(step.b, step.a) + atan2f(missed.b, missed.a);
    game_horizon(g, f->level.now, f->level.real, w, h);
    const float moved[2] = { a ? a->x - was[0] : 0, a ? a->y - was[1] : 0 };
    const bool stands = stand(g, f, v, pic, k, moved, w, h);
    /* what the ground says is newer than what was noted in a view: then that is noted anew */
    if (v->known || v->returned || v->serial != f->last_serial)
        game_place(g, v->place, v->serial, v->from, v->returned && !stands, k, w, h);
    if (v->returned && !stands) {
        game_horizon(g, f->level.now, f->level.real, w, h); /* up and down it knows better than the view */
        if (f->under.guessed) ground_forget(&f->under);
        stand(g, f, v, pic, k, (float[2]){ 0, 0 }, w, h);
    }
    f->last_serial = v->serial;
    if (!a || !pic || f->no_light) {
        f->lit.set = false;
        g->shade[0] = g->shade[1] = g->shade[2] = 0;
    } else {
        light_step(&f->lit, &pic->light, a->x / (float)w, a->y / (float)h, a->size / (float)h, dt_us);
        for (int i = 0; i < 3; i++) g->shade[i] = f->lit.shade[i];
    }
    /* looked ahead is by the monster's own movement: what the ground under it adds to that of the picture */
    const motion own = { step.a, step.b, step.tx + f->under.dx * k, step.ty + f->under.dy * k };
    g->lead = predict(&f->pre, own, v->known, dt_us, latency_us, w);
    if (g->soft)
        g->lead = predict_steady(&f->pre, g->lead, own, v->known, dt_us, w);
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
