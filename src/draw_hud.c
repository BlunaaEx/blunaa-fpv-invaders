// SPDX-License-Identifier: AGPL-3.0-or-later
/* The readouts: tracking state, score, health, weapon and ammunition, banners, game over. */
#include "check.h"
#include "draw.h"
#include <math.h>
#include <string.h>

/* decimal digits of v; out needs 11 bytes. Returns how many. */
static int number(char *out, unsigned v) {
    char d[12];
    int n = 0;
    do d[n++] = (char)('0' + v % 10), v /= 10;
    while (v);
    for (int i = 0; i < n; i++) out[i] = d[n - 1 - i];
    out[n] = 0;
    return n;
}

/* glass panel with cut corners */
static void panel_draw(surface s, float x, float y, float w, float h) {
    const float k = 18; /* size of the cut */
    const pt v[] = { { x + k, y },         { x + w, y }, { x + w, y + h - k },
                     { x + w - k, y + h }, { x, y + h }, { x, y + k } };
    gfx_poly(s, v, 6, COL_PANEL, COL_PANEL);
    for (int i = 0, j = 5; i < 6; j = i++) draw_line(s, v[j].x, v[j].y, v[i].x, v[i].y, 1, COL_DIM);
    draw_line(s, x + k, y, x + k + w * .3f, y, 2.5f, COL_CYAN);
    draw_line(s, x, y + k, x + k, y, 2.5f, COL_CYAN);
}

#define PANELS 5
/* Panels never change: each size is drawn once and then copied. PANELS sizes at most, none larger
 * than 420x164 (plus a 2 px margin). */
static void panel(surface s, float x, float y, int w, int h) {
    static uint32_t store[PANELS][424 * 168];
    static int size[PANELS][2];
    int i = 0;
    while (i < PANELS - 1 && size[i][0] && (size[i][0] != w || size[i][1] != h)) i++;
    const surface p = { store[i], w + 4, h + 4, NULL };
    if (size[i][0] != w || size[i][1] != h) {
        memset(store[i], 0, sizeof store[i]);
        panel_draw(p, 2, 2, (float)w, (float)h);
        size[i][0] = w;
        size[i][1] = h;
    }
    gfx_sprite(s, p, x - 2, y - 2, (float)p.w, (float)p.h, 0);
}

static void box(surface s, float x, float y, float w, float h, uint32_t c) {
    const pt v[] = { { x, y }, { x + w, y }, { x + w, y + h }, { x, y + h } };
    gfx_poly(s, v, 4, c, c);
}

static void middle(surface s, float cx, float y, float size, const char *t, uint32_t c) {
    gfx_text(s, cx - gfx_text_width(t, size) / 2, y, size, t, c);
}

/* the sign of an ammunition pool: shells, bullets, a rocket, a cell */
static void ammo_sign(surface s, float x, float y, int pool) {
    if (pool == G_SHELLS)
        for (int i = 0; i < 3; i++) {
            box(s, x + (float)i * 18, y, 13, 32, COL_RED);
            box(s, x + (float)i * 18, y + 32, 13, 12, COL_AMBER);
        }
    else if (pool == G_BULLETS)
        for (int i = 0; i < 3; i++) {
            const float u = x + (float)i * 18;
            const pt tip[] = { { u, y + 14 }, { u + 6, y }, { u + 12, y + 14 } };
            gfx_poly(s, tip, 3, 0xFFC08050u, 0xFFC08050u);
            box(s, u, y + 14, 12, 30, COL_AMBER);
        }
    else if (pool == G_MISSILES) {
        const pt tip[] = { { x + 14, y + 16 }, { x + 26, y - 2 }, { x + 38, y + 16 } };
        gfx_poly(s, tip, 3, COL_RED, COL_RED);
        box(s, x + 14, y + 16, 24, 22, 0xFFB8C2CCu);
        box(s, x + 6, y + 30, 8, 14, COL_RED);
        box(s, x + 38, y + 30, 8, 14, COL_RED);
    } else {
        box(s, x + 18, y - 2, 16, 6, 0xFFB8C2CCu);
        box(s, x + 6, y + 4, 40, 40, 0xFF2E6FD0u);
        box(s, x + 14, y + 14, 24, 8, 0xFF9CD4FFu);
        box(s, x + 14, y + 28, 24, 8, 0xFF9CD4FFu);
    }
}

/* top left: is the picture being followed */
static void field_track(surface s, const game *g) {
    panel(s, 36, 36, 250, 58);
    gfx_glow(s, 64, 64, 24, g->tracking ? 0x903DFFA2u : 0x90FF3B5Cu);
    gfx_ellipse(s, 64, 64, 11, 11, g->tracking ? COL_GREEN : COL_RED, g->tracking ? COL_GREEN : COL_RED);
    gfx_text(s, 92, 53, 24, g->tracking ? "TRACK" : "LOST", COL_WHITE);
}

/* top middle: score */
static void field_score(surface s, const game *g) {
    const float fw = (float)s.w;
    char n[12];
    panel(s, fw / 2 - 150, 36, 300, 58);
    gfx_text(s, fw / 2 - 126, 54, 22, "SCORE", COL_WHITE);
    number(n, g->score);
    /* the more digits the smaller, so that they stay clear of the word: 139 px are free */
    const float size = fminf(34, 139 / gfx_text_width(n, 1));
    gfx_text(s, fw / 2 + 126 - gfx_text_width(n, size), 65 - size / 2, size, n, COL_AMBER);
    if (game_times(g) > 1) { /* beside it: what a kill counts now */
        const char times[] = { 'X', (char)('0' + game_times(g)), 0 };
        gfx_text(s, fw / 2 + 168, 48, 34, times, COL_GREEN);
    }
}

/* one line of the list: what it is and whether it is there; needed: the game does without it badly */
static float item(surface s, float x, float y, const char *what, bool there, bool needed) {
    gfx_text(s, x, y, 17, what, COL_WHITE);
    const char *const word = there ? "OK" : "MISSING";
    gfx_text(s, x + 372 - gfx_text_width(word, 17), y, 17, word,
             there    ? COL_GREEN
             : needed ? COL_RED
                      : COL_AMBER);
    return y + 24;
}

/* what the flight controller's OSD tells the game (check.h) */
static void flight_data(surface s, unsigned check) {
    const float mid = (float)s.w / 2, x = mid - 186;
    panel(s, mid - 210, 110, 420, 136);
    middle(s, mid, 122, 20, "FLIGHT DATA", COL_WHITE);
    float y = 150;
    if (!(check & CHECK_OSD)) {
        middle(s, mid, y + 8, 20, "NO OSD FROM THE DRONE", COL_RED);
        y += 48;
    } else {
        if (check & CHECK_ASK_TILT) {
            y = item(s, x, y, "PITCH AND ROLL", check & CHECK_TILT, true);
            y = item(s, x, y, "HEADING", check & CHECK_HEADING, false);
        }
        if (check & CHECK_ASK_SWITCHES) y = item(s, x, y, "RC CHANNELS", check & CHECK_SWITCHES, true);
    }
    if (!check_good(check)) middle(s, mid, y, 17, "SEE BETAFLIGHT: OSD", COL_AMBER);
}

static void field_health(surface s, const game *g) {
    const float fh = (float)s.h;
    char n[12];
    /* bottom left: health */
    panel(s, 36, fh - 200, 360, 164);
    const uint32_t life = g->health > 30 ? COL_GREEN : COL_RED;
    box(s, 62, fh - 164, 60, 60, 0xFFE8EEF4u); /* the first aid sign */
    box(s, 84, fh - 156, 16, 44, COL_RED);
    box(s, 70, fh - 142, 44, 16, COL_RED);
    gfx_text(s, 144, fh - 185, 18, "HEALTH", COL_DIM | 0xFF000000u);
    number(n, (unsigned)g->health);
    gfx_text(s, 144, fh - 156, 56, n, life);
    box(s, 60, fh - 84, 312, 24, COL_EMPTY);
    if (g->health > 0) box(s, 60, fh - 84, 3.12f * (float)g->health, 24, life);
}

static void field_weapon(surface s, const game *g, int bar) {
    const float fw = (float)s.w, fh = (float)s.h;
    const g_weapon *arm = &G_ARMS[g->weapon];
    char n[12];
    /* bottom right: weapon and ammunition */
    const float right = fw - 396;
    panel(s, right, fh - 200, 360, 164);
    /* as wide as the field at most: "MISSILE LAUNCHER" is written a little smaller */
    const float size = fminf(22, 312 / gfx_text_width(arm->name, 1));
    gfx_text(s, right + 24, fh - 186 + (22 - size) / 2, size, arm->name, arm->colour);
    if (!arm->mag) {
        gfx_text(s, right + 24, fh - 130, 44, "MELEE", COL_WHITE);
    } else {
        const uint32_t col = g->ammo > arm->mag / 5 ? COL_WHITE : COL_RED; /* red: nearly empty */
        ammo_sign(s, right + 24, fh - 150, arm->pool);
        number(n, (unsigned)g->ammo);
        gfx_text(s, right + 104, fh - 154, 56, n, col);
        number(n, (unsigned)g->pool[arm->pool]);
        gfx_text(s, right + 336 - gfx_text_width(n, 32), fh - 134, 32, n, COL_AMBER);
        box(s, right + 24, fh - 84, 312, 24, COL_EMPTY);
        if (g->reload_at) {
            if (bar > 0) box(s, right + 24, fh - 84, (float)bar, 24, COL_AMBER);
            middle(s, right + 180, fh - 81, 18, "RELOAD", COL_WHITE);
        } else if (g->ammo > 0)
            box(s, right + 24, fh - 84, 312.0f * (float)g->ammo / (float)arm->mag, 24, arm->colour);
    }
}

/* a word on the left of a column of the panel at x, its value at the column's right end */
static void result(surface s, float x, float y, const char *word, const char *value) {
    gfx_text(s, x, y, 18, word, COL_WHITE);
    gfx_text(s, x + 168 - gfx_text_width(value, 18), y, 18, value, COL_AMBER);
}

/* what was achieved, below the score */
static void results(surface s, const game *g, float top) {
    const float left = (float)s.w / 2 - 210;
    char n[24];
    panel(s, left, top, 420, 96);
    number(n, g->kills);
    result(s, left + 20, top + 20, "KILLS", n);
    number(n, (unsigned)game_round(g) + 1);
    result(s, left + 232, top + 20, "ROUND", n);
    number(n, g->dodged);
    result(s, left + 20, top + 58, "DODGED", n);
    const unsigned seconds = (unsigned)(g->played / 1000000u);
    char *p = n + number(n, seconds / 60);
    *p++ = ':';
    if (seconds % 60 < 10) *p++ = '0';
    number(p, seconds % 60);
    result(s, left + 232, top + 58, "TIME", n);
}

/* game over, the new weapon's name, what was picked up */
static void field_centre(surface s, const game *g, bool banner, int note) {
    const float fw = (float)s.w, fh = (float)s.h;
    const g_weapon *arm = &G_ARMS[g->weapon];
    char n[12];
    if (g->over_at) {
        const float top = fh / 2 - 336; /* both panels end above the crosshair */
        panel(s, fw / 2 - 210, top, 420, 136);
        middle(s, fw / 2, top + 14, 40, "GAME OVER", COL_RED);
        number(n, g->score);
        middle(s, fw / 2, top + 66, 22, n, COL_AMBER);
        char best[16] = "BEST ";
        number(best + 5, g->best[g->easiest]);
        middle(s, fw / 2, top + 100, 20, g->beaten ? "NEW BEST" : best, g->beaten ? COL_GREEN : COL_WHITE);
        results(s, g, top + 150);
    } else if (banner) {
        panel(s, fw / 2 - 210, 140, 420, 96);
        middle(s, fw / 2, 154, 26, "NEW WEAPON", COL_WHITE);
        middle(s, fw / 2, 192, 26, arm->name, arm->colour);
    } else if (g->check)
        flight_data(s, g->check);
    static const char *const NOTE[] = { "", "AMMO", "HEALTH", "DODGED", "SOUND REC", "", "" };
    if (note == NOTE_ROUND) {
        char round[20] = "ROUND ";
        number(round + 6, (unsigned)game_round(g) + 1);
        middle(s, fw / 2, fh / 2 + 110, 36, round, COL_AMBER);
    } else if (note == NOTE_ROW) {
        const char times[] = { 'K', 'I', 'L', 'L', 'S', ' ', 'C',
                               'O', 'U', 'N', 'T', ' ', 'X', (char)('0' + game_times(g)),
                               0 };
        middle(s, fw / 2, fh / 2 + 110, 28, times, COL_GREEN);
    } else if (note)
        middle(s, fw / 2, fh / 2 + 110, 28, NOTE[note], COL_GREEN);
}

void draw_hud_field(surface s, const game *g, int field, int bar, bool banner, int note) {
    switch (field) {
    case HUD_TRACK: field_track(s, g); break;
    case HUD_SCORE: field_score(s, g); break;
    case HUD_HEALTH: field_health(s, g); break;
    case HUD_WEAPON: field_weapon(s, g, bar); break;
    default: field_centre(s, g, banner, note); break;
    }
}
