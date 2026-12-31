// SPDX-License-Identifier: GPL-2.0-or-later AND BSD-3-Clause AND MIT AND CC0-1.0
/* Written by tools/pack_assets.py, do not edit. Sources and licences: THIRD_PARTY.md.
 * Freedoom material: Copyright (c) 2001-2027 Contributors to the Freedoom project, BSD-3-Clause
 * (full text in THIRD_PARTY.md). fr0gzero-Goggle: Copyright (c) 2022 The HDZero Goggle Project, MIT (THIRD_PARTY.md).
 * Xonotic material: Copyright (c) the Xonotic contributors, GPL-2.0-or-later. */
#ifndef FPV_INVADERS_PACK_H
#define FPV_INVADERS_PACK_H
#include <stdint.h>

/* a picture: size, offset, where its colours and its run length coded pixels start */
typedef struct { uint16_t w, h; int16_t x, y; uint32_t pal, rle; } pk_image;
typedef struct { uint32_t at, len, rate; } pk_clip;      /* 8 bit mono samples */
extern const pk_image PK_IMAGES[];
extern const uint32_t PK_PALETTE[];
extern const uint8_t PK_RLE[], PK_PCM[];
extern const pk_clip PK_CLIPS[];

#define PK_GRID 48              /* cubes across the widest monster */
#define PK_KINDS 18
#define PK_VIEWS 5
#define PK_FRAMES 8             /* walk 0-3, hurt 4, attack 5-7 */
#define PK_GUNS 13
#define PK_MONSTER 0
#define PK_TFOG 792
#define PK_TFOG_N 8
#define PK_FIREBALL 800
#define PK_FIREBALL_N 2
#define PK_PLASMABALL 802
#define PK_PLASMABALL_N 2
#define PK_BOOM 804
#define PK_BOOM_N 3
#define PK_PUFF 807
#define PK_PUFF_N 4
#define PK_SKAGBURST 811
#define PK_SKAGBURST_N 6
#define PK_AMMO_SHELL 817
#define PK_AMMO_SHELL_N 1
#define PK_AMMO_BULLET 818
#define PK_AMMO_BULLET_N 1
#define PK_AMMO_ROCKET 819
#define PK_AMMO_ROCKET_N 1
#define PK_AMMO_CELL 820
#define PK_AMMO_CELL_N 1
#define PK_HEALTH 821
#define PK_HEALTH_N 1
#define PK_IMAGE_N 822
/* per gun and group (idle, fire, flash, pump): first picture and number of pictures */
typedef struct { uint16_t first[4]; uint8_t n[4]; } pk_gun;
extern const pk_gun PK_GUN[PK_GUNS];
enum {
    PK_S_SHOTGUN,
    PK_S_DOUBLE,
    PK_S_GUN,
    PK_S_MISSILE,
    PK_S_POLARIC,
    PK_S_LIGHTNING,
    PK_S_RAIL,
    PK_S_SKAG,
    PK_S_SAW_UP,
    PK_S_SAW_IDLE,
    PK_S_SAW_CUT,
    PK_S_PUMP,
    PK_S_BREAK_OPEN,
    PK_S_BREAK_LOAD,
    PK_S_BREAK_SHUT,
    PK_S_WEAPON_UP,
    PK_S_EMPTY,
    PK_S_BOOM,
    PK_S_BLAST,
    PK_S_GIBS,
    PK_S_FIREBALL,
    PK_S_FIREBALL_HIT,
    PK_S_FLAME,
    PK_S_FLAME_HIT,
    PK_S_TELEPORT,
    PK_S_ITEM,
    PK_S_BEST,
    PK_S_HURT,
    PK_S_DEAD,
    PK_S_DEAD_LOUD,
    PK_S_BITE,
    PK_S_SEE_HUMAN_1,
    PK_S_SEE_HUMAN_2,
    PK_S_SEE_HUMAN_3,
    PK_S_SEE_SERPENTIPEDE_1,
    PK_S_SEE_SERPENTIPEDE_2,
    PK_S_SEE_WORM,
    PK_S_SEE_TRILOBITE,
    PK_S_SEE_BRINGER,
    PK_S_SEE_MATRIBITE,
    PK_S_SEE_OCTAMINATOR,
    PK_S_SEE_TECHNOSPIDER,
    PK_S_SEE_LORD,
    PK_S_SEE_SLUG,
    PK_S_SEE_NECROMANCER,
    PK_S_SEE_TRIPOD,
    PK_S_SEE_DREADNOUGHT,
    PK_S_ACT_HATCHLING,
    PK_S_ACT_WORM,
    PK_S_ACT_OCTAMINATOR,
    PK_S_ACT_SLUG,
    PK_S_ACT_NECROMANCER,
    PK_S_PAIN_HUMAN,
    PK_S_PAIN_BEAST,
    PK_S_PAIN_MATRIBITE,
    PK_S_PAIN_SLUG,
    PK_S_PAIN_NECROMANCER,
    PK_S_DIE_HUMAN_1,
    PK_S_DIE_HUMAN_2,
    PK_S_DIE_HUMAN_3,
    PK_S_DIE_SERPENTIPEDE_1,
    PK_S_DIE_SERPENTIPEDE_2,
    PK_S_DIE_HATCHLING,
    PK_S_DIE_WORM,
    PK_S_DIE_TRILOBITE,
    PK_S_DIE_BRINGER,
    PK_S_DIE_MATRIBITE,
    PK_S_DIE_OCTAMINATOR,
    PK_S_DIE_TECHNOSPIDER,
    PK_S_DIE_LORD,
    PK_S_DIE_SLUG,
    PK_S_DIE_NECROMANCER,
    PK_S_DIE_TRIPOD,
    PK_S_DIE_DREADNOUGHT,
    PK_SOUNDS
};
#endif
