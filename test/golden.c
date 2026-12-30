// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Behaviour fingerprint: plays one fixed, scripted game and prints checksums of the world state,
 * of every drawn picture, of the overlay card written from it and of the pre-drawn art.
 * Not a test on its own: tools/compare_golden.sh builds it against two versions of src/ and the
 * outputs must be identical. Used to show that a restructuring changed no pixel and no rule.
 * No checksums are stored, because floating point results differ between machines and compilers.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "art.h"
#include "card_write.h"
#include "game.h"
#if !__has_include("clock.h") /* before 3.1.0 some names were others */
#define g_monster  g_alien
#define G_MONSTERS G_ALIENS
#define ART_SIDE   ART_ALIEN
#endif
#if __has_include("render.h")
#include "render.h"
#endif

#define W      1440
#define H      1080
#define STEP   33000u
#define FRAMES 2600

static uint32_t rng = 12345;
static float roll(void) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (float)(rng >> 8) / 16777216.0f;
}

static uint64_t hash(uint64_t h, const void *p, size_t n) {
    const uint32_t *w = p;
    for (size_t i = 0; i < n / 4; i++) h = (h ^ w[i]) * 1099511628211u;
    const uint8_t *b = (const uint8_t *)p + (n & ~(size_t)3);
    for (size_t i = 0; i < (n & 3); i++) h = (h ^ b[i]) * 1099511628211u;
    return h;
}
#define ADD(h, field) (h) = hash((h), &(field), sizeof(field))

/* field by field: struct padding must not count */
static uint64_t hash_world(uint64_t h, const game *g) {
    for (int i = 0; i < G_MONSTERS; i++) {
        const g_monster *a = &g->a[i];
        ADD(h, a->used);
        if (!a->used) continue;
        ADD(h, a->x);
        ADD(h, a->y);
        ADD(h, a->size);
        ADD(h, a->born);
        ADD(h, a->hit_at);
        ADD(h, a->died);
        ADD(h, a->away);
        ADD(h, a->hp);
        ADD(h, a->max_hp);
        ADD(h, a->kind);
    }
    ADD(h, g->target);
    ADD(h, g->aim_since);
    ADD(h, g->shot_at);
    ADD(h, g->reload_at);
    ADD(h, g->next_spawn);
    ADD(h, g->ammo);
    ADD(h, g->weapon);
    ADD(h, g->unlocked_at);
    ADD(h, g->kills);
    ADD(h, g->score);
    ADD(h, g->shots);
    ADD(h, g->hits);
    ADD(h, g->spawned);
    ADD(h, g->rng);
    ADD(h, g->view);
    ADD(h, g->speed);
    ADD(h, g->shifted);
    ADD(h, g->occupied);
    return h;
}

int main(void) {
    static uint32_t px[1920 * 1080];
    static union {
        tg_popup_hdr hdr;
        uint8_t bytes[sizeof(tg_popup_hdr) + 1920 * 1080 * 4];
    } card;
    const uint64_t start = 14695981039346656037u;
    uint64_t world = start, picture = start, tiles = start, out = start, art = start;

    game_draw_testcard(px, 640, 360);
    picture = hash(picture, px, 640 * 360 * 4);
    art_prepare();
    for (int k = 0; k < ART_KINDS; k++)
        for (int f = 0; f < ART_FRAMES; f++)
            for (int v = 0; v < 3; v++)
                art = hash(art, art_view(k, v, f).px, (size_t)ART_SIDE * ART_SIDE * 4);
    for (int i = 0; i < PK_GUNS; i++) {
        int x, y;
        const surface g = art_gun(i, ART_IDLE, 0, &x, &y);
        art = hash(art, g.px, (size_t)g.w * (size_t)g.h * 4);
    }

    game g;
    game_init(&g, 99);
    int w = W;
    card.hdr = (tg_popup_hdr){ .magic = TG_POPUP_MAGIC, .w = w, .h = H };
    game_canvas_reset();
    uint64_t now = 1000000;
    unsigned seen_kinds = 0, seen_views = 0, arrows = 0, banners = 0, reloads = 0;
    unsigned serial = 1;
    for (int n = 0; n < FRAMES; n++, now += STEP) {
        if (n == 1900) { /* another video size: a new canvas */
            w = 1920;
            memset(&card, 0, sizeof card);
            card.hdr = (tg_popup_hdr){ .magic = TG_POPUP_MAGIC, .w = w, .h = H };
            game_canvas_reset();
        }
        const int phase = (n / 200) % 6;
        g.k1 = n >= 1600 && n < 2000 ? 0.05f : 0;
        g.small_gun = n >= 1200 && n < 1500;
        g.turning = n >= 2200 ? -1 : 1;
        g.tracking = n % 90 < 80;
        motion m = motion_still();
        if (phase == 1 || phase == 3)
            m.tx = phase == 1 ? 1.6f : -1.6f; /* sideways: turned views */
        else if (phase == 5 && n % 200 < 40)
            m.tx = 9.0f; /* leaves the picture */
        else
            m = (motion){ 1 + (roll() - .5f) * .02f, (roll() - .5f) * .02f, (roll() - .5f) * 3,
                          (roll() - .5f) * 3 };
        game_move(&g, m, 6.0f, w, H);
        if (n % 137 == 0) serial++;
        if (n % 9 == 0) {
            const bool returned = n % 411 == 0;
            const motion from = { 1, 0, (roll() - .5f) * 6, (roll() - .5f) * 6 };
            game_place(&g, (int)(serial % T_PLACES), returned ? serial - 3 : serial, from, returned, 6.0f, w,
                       H);
        }
        g.led = n >= 700 && n < 1100;
        g.lead = (motion){ 1.01f, .01f, 12, -7 };
        if (n % 60 == 0 && g.next_spawn != G_NEVER && g.next_spawn > now + 1000000u)
            g.next_spawn = now + 200000u;
        if (phase != 5 && n % 45 < 30) /* hold one under the crosshair */
            for (int i = 0; i < G_MONSTERS; i++)
                if (g.a[i].used && !g.a[i].died) {
                    g.a[i].x = (float)w / 2;
                    g.a[i].y = (float)H / 2;
                }
        const bool reloading = g.reload_at != 0;
        game_step(&g, now, w, H);
        reloads += !reloading && g.reload_at;
        for (int i = 0; i < G_MONSTERS; i++)
            if (g.a[i].used) {
                seen_kinds |= 1u << g.a[i].kind;
                float x, y;
                game_shown(&g, &g.a[i], w, H, &x, &y);
                arrows += x < 0 || y < 0 || x >= (float)w || y >= (float)H;
            }
        seen_views |= 1u << g.view;
        banners += g.unlocked_at && now - g.unlocked_at < G_BANNER_US;
        game_draw(&g, now, px, w, H);
        card_write_tiles(&card.hdr, px, game_changed());
        world = hash_world(world, &g);
        picture = hash(picture, px, (size_t)w * H * 4);
        tiles = hash(tiles, game_changed(), GFX_TILES);
        out = hash(out, card.bytes + sizeof(tg_popup_hdr), (size_t)w * H * 4);
        ADD(out, card.hdr.seq);
        ADD(out, card.hdr.dx0);
        ADD(out, card.hdr.dy0);
        ADD(out, card.hdr.dx1);
        ADD(out, card.hdr.dy1);
        if (n % 200 == 199)
            printf("frame %4d world %016llx picture %016llx tiles %016llx card %016llx\n", n + 1,
                   (unsigned long long)world, (unsigned long long)picture, (unsigned long long)tiles,
                   (unsigned long long)out);
    }
    printf("art %016llx\n", (unsigned long long)art);
    printf("covered: spawned %u kills %u shots %u weapon %d kinds %#x views %#x offscreen %u banner %u "
           "reloads %u\n",
           g.spawned, g.kills, g.shots, g.weapon, seen_kinds, seen_views, arrows, banners, reloads);
    return 0;
}
