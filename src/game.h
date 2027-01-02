// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * The game world: the monsters, the weapons, health, pick-ups and the rules. No drawing and no
 * device calls, so it runs unchanged in the host tests. Drawing is in render.h.
 *
 * Coordinates: everything here is in "card pixels", the pixels of the overlay picture, origin top
 * left. The crosshair is the centre of the card. Camera motion arrives in tracker pixels (the
 * reduced picture of track.h) together with the factor k that turns them into card pixels.
 *
 * Times are microseconds of the monotonic clock, passed in by the caller; the world has no clock.
 */
#ifndef FPV_INVADERS_GAME_H
#define FPV_INVADERS_GAME_H
#include <stdbool.h>
#include <stdint.h>
#include "pack.h"
#include "horizon.h"
#include "track.h"
#include "views.h"

#define G_MONSTERS     6          /* slots: the living one and those still bursting */
#define G_LIVE         1          /* one monster at a time */
#define G_PAUSE_MIN_US 3000000u   /* after one is gone, this long to the next, */
#define G_PAUSE_MAX_US 6000000u   /* ... up to this long */
#define G_NEVER        UINT64_MAX /* next_spawn: none will come (tests) */
#define G_GROW_US      400000u    /* a new monster grows this long and cannot be hit */
#define G_AIM_US       250000u    /* crosshair this long on an monster before the first shot */
#define G_DEATH_US     900000u    /* how long a killed monster bursts or burns */
#define G_SPAWN_US     2000000u   /* the first one comes after half of this */
#define G_AWAY_US      8000000u   /* out of sight this long: a new one may come in its place */
#define G_FORGET_US    60000000u  /* out of sight this long: gone */
#define G_POINTS       100        /* per monster of 3 hit points; stronger ones count more */
#define G_KINDS        PK_KINDS   /* easy to hard, they come in this order */
#define G_WEAPONS      PK_GUNS    /* after each kill the next one */
#define G_BANNER_US    2000000u   /* how long a new weapon's name is shown */
#define G_HEALTH       100
#define G_OVERKILL     (-10)     /* health that would be this low or lower: a louder death cry */
#define G_BREAKS       1         /* the weapon that is broken open to be loaded: the super shotgun */
#define G_OVER_US      6000000u  /* "GAME OVER" and what was achieved, then a new game */
#define G_BALLS        3         /* fireballs in the air at once */
#define G_BALL_US      2000000u  /* from the monster to you */
#define G_DROPS        3         /* pick-ups lying about */
#define G_DROP_US      12000000u /* then a pick-up is gone */
#define G_COLLECT_US   600000u   /* crosshair this long on a pick-up takes it */
#define G_EYE          .64f      /* the drone's height above the ground, in sizes of a zombie: about 1.6 m */
#define G_ATTACK_US    600000u   /* one attack, start to end; it hits in the middle */
#define G_BULLET_US    450000u /* a gun is raised this long before it goes off: the time to get out of the way */
#define G_NOTE_US      900000u /* how long "HEALTH", "AMMO", "DODGED" and "SOUND REC" are shown */
#define G_MARK_US      200000u /* how long the white square at the start of a sound recording is */
#define G_PAIN_US      900000u /* a monster cries out at most this often: guns fire up to 11 times a second */
#define G_FIND_US      1500000u  /* after the picture was lost: this long until a monster attacks again */
#define G_GAP_US       500000u   /* pictures missing for longer: the same */
#define G_CALM_US      500000u   /* "Fewer flashes": a hit is shown at most this often */
#define G_ROUND_US     2500000u  /* how long "ROUND 2" is shown */
#define G_ROUNDS       5         /* from this round on it gets no harder */
#define G_EVENTS       12        /* sounds of one step */
#define G_ROW          3         /* so many kills in a row without being hit count once more, */
#define G_ROW_MOST     5         /* ... up to so many times */
#define G_SLIDE_US     120000.0f /* the sight is at the monster's height, or back in the middle, after this */
#define G_QUIET        (-1)      /* in place of a PK_S_*: no sound */
/* the monsters turn while the drone flies sideways; speeds in card widths per second */
#define G_TURN_ON        .12f /* faster than this: show a turned view */
#define G_SIDE_ON        .38f /* ... and faster than this one from the side */
#define G_SIDE_OFF       .28f
#define G_TURN_US        90000u    /* from one view to the next it takes this long */
#define G_TURN_OFF       .05f      /* slower than this: front view again */
#define G_TURN_SMOOTH_US 250000.0f /* the speed is averaged over about this */
#define G_SETTLE_HALF_US 80000.0f  /* soft correction: after this long half of a jump is made up */

enum { G_SHELLS, G_BULLETS, G_MISSILES, G_CELLS, G_POOLS }; /* what the guns use up */
enum { G_BALL, G_BULLET_SHOT, G_BITE };                     /* how a monster attacks */

/* One weapon, in the order they are handed out. */
typedef struct {
    const char *name;            /* as shown in the HUD */
    int damage, mag;             /* hit points per shot; shots per magazine, 0: needs none */
    int pool, cost;              /* G_SHELLS..; taken from the pool per shot */
    uint64_t shot_us, reload_us; /* between two shots; for a reload */
    uint32_t colour;             /* HUD and muzzle glow, 0xAARRGGBB */
    int sound;                   /* PK_S_* of a shot */
    bool melee;                  /* only hurts what is close */
} g_weapon;
extern const g_weapon G_ARMS[G_WEAPONS];
extern const int G_POOL_FULL[G_POOLS];

/* How hard the monsters make it, the setting "Difficulty". */
enum { G_EASY, G_NORMAL, G_HARD, G_LEVELS };
typedef struct {
    int damage;    /* what a hit costs, in % of normal */
    float pause;   /* time between two attacks, times normal */
    int heal;      /* health for a kill */
    float dodge;   /* a bullet misses if you moved the picture this far while it was aimed, share of
                      * the card's height */
    uint32_t warn; /* a monster takes aim this long before it begins to attack, us: a ring closes on it */
} g_level;
extern const g_level G_LEVEL[G_LEVELS];

/* One kind of monster. The sounds are PK_S_* or G_QUIET; `see` and `die` are the first of `voices`
 * variants that follow one another. */
typedef struct {
    const char *name;
    int hp, attack; /* G_BALL.. */
    float scale;    /* size compared with a zombie */
    float feet; /* how far they are below its middle, as a share of its size (test_game.c compares the art) */
    bool flies; /* above the horizon; the others stand on the ground */
    int voices; /* how many variants of see and die there are, 1: no choice */
    int see, die;  /* it appears; it is killed */
    int pain;      /* it is hit and lives on */
    int act;       /* it begins to attack */
    int shot, hit; /* its gun goes off or its fireball leaves; its bite or fireball reaches you */
    int flinch;    /* of 256: how likely a shot of the shotgun puts it off an attack (as in Doom) */
} g_kind;
extern const g_kind G_KIND[G_KINDS];

/* One monster slot. */
typedef struct {
    float x, y, size; /* centre and width on the card, px */
    float slope;      /* its middle: how far below the horizon as a share of its distance (horizon.h) */
    float hover;      /* if it flies: how far below its middle the ground is, in sizes; see game_hover */
    float ox, oy, os; /* soft correction: still to be made up, added to x, y, size when shown */
    uint64_t born, hit_at, died, away; /* when it appeared, was last hit, was killed, left the card; 0: not */
    uint64_t aims_at; /* since when it takes aim, 0: it does not; stays until the attack has done its work */
    uint64_t attack_at, next_attack; /* when the running attack began, 0 none; when it next takes aim */
    uint64_t cried_at;               /* when it last cried out in pain, 0: not yet */
    uint64_t shown_hit;              /* the last hit that is shown by a flash and flying pieces, 0: none */
    uint64_t stop_us;                /* hit stop: this long after hit_at it stands still */
    float aim_x, aim_y;              /* where the monster was when it began to attack, px */
    bool struck;                     /* the running attack has done its work */
    bool blown;                      /* killed by an explosion: it bursts into pieces */
    int hp, max_hp, kind;            /* hit points left and full; kind 0..G_KINDS-1 */
    bool used;                       /* the slot holds a monster (living or dying) */
    float stride;                    /* it walks: sizes a second to the right, < 0 left, 0 it stands */
    uint64_t walk_until;             /* until when it walks or stands */
    float strayed, went;             /* walked in all, and since game_went; sizes, right > 0 */
    /* only in the copy to be drawn: */
    bool calm;          /* "Fewer flashes" */
    float lean, ground; /* the direction of down (horizon.h); how round its shadow is, 0: none */
    bool standing;      /* it does not move its feet */
    uint8_t shade[3];   /* the light it is in: blue, green, red in sixteenths; all 0: as painted */
    struct {
        unsigned serial;
        float x, y, size, slope;
    } home[T_PLACES]; /* where it was in each remembered view */
} g_monster;

/* A fireball: from where it was thrown to where you were then, both moving with the picture. Like
 * the monsters, fireballs and pick-ups are shown and hit with the look-ahead applied (game_ahead). */
typedef struct {
    float x0, y0, x1, y1;
    uint64_t born;
    bool used, blue;
    int hit; /* PK_S_*: it reaches you or is shot down */
} g_ball;
/* Something to collect. */
typedef struct {
    float x, y, size, first; /* place, width now and when it appeared, px */
    float slope;             /* as a monster's */
    uint64_t born, aimed;    /* aimed: crosshair on it since, 0 not */
    bool used, health;
    int pool; /* G_SHELLS.. when it is ammunition */
} g_drop;

/* The whole game. Set from outside: tracking and the fields under "settings and inputs". */
typedef struct {
    g_monster a[G_MONSTERS];
    int target;                                         /* monster under the crosshair, -1 none */
    uint64_t aim_since, shot_at, reload_at, next_spawn; /* reload_at 0: not reloading */
    int ammo, weapon;                                   /* shots left in the magazine; index into G_ARMS */
    bool loaded;                                        /* reloading: the shells are in */
    bool took_health;                                   /* the last pick-up was health */
    bool beaten;                                        /* the game that just ended set a new highest score */
    uint64_t unlocked_at;                               /* when the weapon last changed, 0: not yet */
    uint64_t round_at;                                  /* when the monsters last began anew, 0: not yet */
    uint64_t played;                                    /* how long this game has gone on, us */
    int pool[G_POOLS];                                  /* ammunition beside the magazine */
    int health;                                         /* 0..G_HEALTH */
    uint64_t hurt_at, over_at, took_at; /* last hit taken; game over since; last pick-up; 0: none */
    uint64_t dodged_at;                 /* a bullet has just missed, 0: not yet */
    unsigned row;                       /* kills since the last hit taken */
    uint64_t rose_at;                   /* when a kill last began to count more, 0: not yet */
    uint64_t marked_at;      /* when a sound recording began (record.h), set from outside; 0: never */
    unsigned dodged;         /* how many did */
    unsigned check;          /* CHECK_* (check.h): what is told about the flight data, set from outside */
    unsigned best[G_LEVELS]; /* highest scores, kept from round to round and set at the start */
    int easiest;             /* the easiest level of this round: that is where its score counts */
    g_ball ball[G_BALLS];
    g_drop drop[G_DROPS];
    uint8_t events[G_EVENTS]; /* PK_S_* that happened in the last step */
    int8_t sides[G_EVENTS];   /* where each is heard: -100 left .. 0 middle .. 100 right */
    int nevents;
    unsigned kills, score, shots, hits, spawned;
    uint32_t rng;  /* state of the random numbers */
    bool tracking; /* the tracker knows how the picture moved (HUD: TRACK/LOST). While it does not, the
                    * monsters do not attack: nobody could dodge */
    bool occupied; /* a monster is there; the pause starts when it goes */
    /* settings and inputs */
    float k1;        /* lens correction, as the tracker's */
    motion lead;     /* movement expected until the picture is shown, card px */
    bool led;        /* lead is in use */
    horizon skyline; /* where the horizon is, from game_horizon */
    bool tilted;     /* it comes from the drone's pitch and roll, not from the assumption that it hovers */
    bool show_level; /* draw it, to check the setting "Camera angle" */
    bool small_gun;
    bool calm;       /* "Fewer flashes": nothing large flashes several times a second */
    int level;       /* G_EASY.. */
    bool soft;       /* glide into a remembered place instead of jumping there */
    bool coarse;     /* large monsters are drawn from the nearest source pixel */
    bool on_plane;   /* the living monster is shown on a display plane of its own (anchor.h) */
    float max_share; /* largest size a monster is shown and aimed at, as a share of the
                                      * card's height; 0: no limit */
    bool walking;    /* setting: the monsters walk a few steps now and then */
    /* setting: only left and right count when aiming. Nose up or down is flying forward or back, and a camera
     * that points up has what stands on the ground below the crosshair: so the sight finds the height. */
    bool turn_only;
    float slid, sight; /* it has gone this share of the way, 0..1, to this far below the crosshair, px */
    /* the radio's switches (trigger.h) */
    bool by_hand;     /* the player shoots, when `pulled`; false: the game does by itself */
    bool pulled;      /* the trigger is held */
    bool own_weapon;  /* a kill does not bring the next weapon */
    bool swap;        /* the next weapon, please: done and taken back by the next step */
    uint8_t shade[3]; /* the light around the living monster, as its own; all 0: not used */
    int turning;      /* setting: 1 faces the way the drone flies, -1 away from it, 0 never */
    /* turned views */
    int view;             /* ART_FRONT, ART_LEFT .. (views.h) */
    int want;             /* the view the flight asks for: -2 from the left side .. 0 front .. 2 */
    uint64_t viewed;      /* when the view last changed */
    float shifted, speed; /* sideways scene movement: since the last step in card px; averaged, widths/s */
    uint64_t stepped;     /* time of the last step */
} game;

/* An empty world with the first weapon. The same seed gives the same game. */
void game_init(game *g, uint32_t seed);

/* Which round of all the kinds this is, 0 the first. Each is harder than the one before. */
int game_round(const game *g);

/* How many times a kill counts now: once, and once more after every G_ROW kills in a row without a hit taken. */
int game_times(const game *g);

/* How far a monster's attack has come, 0 it takes aim .. 1 it happens; < 0: it does not attack. */
float game_threat(const game *g, const g_monster *a, uint64_t now);

/* Whether something of this size, shown at x, y, is aimed at. */
bool game_aimed(const game *g, float x, float y, float size, int card_w, int card_h);
/* Where the sight is: on the crosshair, or with turn_only at the height of the monster that is aimed at. */
void game_sight(const game *g, int card_w, int card_h, float *x, float *y);

/* The time by which the monster is drawn: that of the last hit while it stands still after it. */
uint64_t game_still(const g_monster *a, uint64_t now);

/* Notes the score of this round if it is the highest yet; true: it is. Done by itself at a game over;
 * call it when a game is broken off. */
bool game_note_best(game *g);

/* The camera moved by m (track.h, in tracker px); k: card px per tracker px. Moves the monsters
 * with the picture, so that they seem to stay where they were in the room. */
void game_move(game *g, motion m, float k, int card_w, int card_h);

/* The tracker's reference view is `place`/`serial` and the camera moved by `from` since it: note
 * where the monsters are in it, or, when it was recognised again (returned), put them back where they
 * were. This removes the error that builds up while following. */
void game_place(game *g, int place, unsigned serial, motion from, bool returned, float k, int card_w,
                int card_h);

/* The movement m about the card's centre (card px), which the tracker has missed: everything goes with it.
 * place: the current reference view, in which the monsters are noted anew. */
void game_carry(game *g, motion m, int place, int card_w, int card_h);

/* The horizon of this picture. real: from the drone's pitch and roll; what stands on the ground or hangs
 * in the air then keeps its height against it. Otherwise it only says where new monsters appear. */
void game_horizon(game *g, horizon z, bool real, int card_w, int card_h);

/* How far the monster has walked over the ground since this was last asked, sizes to the right. */
static inline float game_went(g_monster *a) {
    const float went = a->went;
    a->went = 0;
    return went;
}
/* The shadow of a flying monster: its middle on the card and its half axes. false: none. */
bool game_shadow(const game *g, const g_monster *a, int card_w, int card_h, float *x, float *y, float *rx,
                 float *ry);

/* How far below the monster's middle the ground is, in sizes. */
static inline float game_hover(const g_monster *a) {
    return G_KIND[a->kind].flies ? a->hover : G_KIND[a->kind].feet;
}
/* The place on the ground under the monster, card px: its feet, or where its shadow is. */
void game_ground(const game *g, const g_monster *a, float *x, float *y);
/* That place is seen dx, dy px beside where the game has it: the monster is moved there and stays at this
 * height against the horizon from now on. larger: so many times as large as the game has it. glide:
 * it gets there softly (soft correction). place: the current reference view, in which it is noted anew. */
void game_stand(game *g, g_monster *a, float dx, float dy, float larger, bool glide, int place, int card_w,
                int card_h);

/* The monster counts as there: on the card, or out of sight only a short while. false: the slot is
 * empty, or the monster was left behind and is only remembered. */
bool game_present(const g_monster *a, uint64_t now);

/* Where the card point x, y will be when the picture is shown: the look-ahead, if it is in use. */
void game_ahead(const game *g, int card_w, int card_h, float *x, float *y);

/* Where an monster is shown: its place plus what soft correction has still to make up, plus the lead. */
void game_shown(const game *g, const g_monster *a, int card_w, int card_h, float *x, float *y);

/* A copy of the monster as it is drawn and aimed at: shown position and size. */
g_monster game_seen(const game *g, const g_monster *a, int card_w, int card_h);

/* Late correction: how far the shown monster a has to be moved once newer pictures are there.
 * newer: their movement in card px; remain: the part of the look-ahead those pictures do not cover,
 * 1 all of it, 0 none. At most a tenth of the card's width each way. */
void game_late(const game *g, const g_monster *a, motion newer, float remain, int card_w, int card_h,
               float *dx, float *dy);

/* Where a fireball is shown at `now` and how wide, px; false: not in the air. */
bool game_ball(const game *g, const g_ball *b, uint64_t now, int card_w, int card_h, float *x, float *y,
               float *size);

/* One step of the rules at time `now`: turn, forget, spawn, attacks, pick-ups, reload, aim and shoot.
 * Shooting is automatic unless by_hand is set. */
void game_step(game *g, uint64_t now, int card_w, int card_h);
#endif
