#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Writes src/pack_data.c and src/pack.h: the pictures and sounds as C arrays.

usage: pack_assets.py <freedoom checkout> <fr0gzero-Goggle checkout> <repo>

Sources and licences: see THIRD_PARTY.md. Freedoom 78d68a1 (BSD-3-Clause), fr0gzero-Goggle 794e892,
branch fr0g-ar (MIT; its gun pictures come from Freedoom, Xonotic (GPL-2.0-or-later) and CC0 art).
The other checkout is only read, never executed. Needs Python 3 with Pillow.
"""

import pathlib
import re
import struct
import sys
import wave

from PIL import Image

if len(sys.argv) != 4:
    sys.exit(__doc__)
FREE, FR0G, REPO = map(pathlib.Path, sys.argv[1:])
AR = FR0G / "src/ar"

# ---- reading -------------------------------------------------------------------------------------
OFFSET = {}
for line in (FREE / "buildcfg.txt").read_text(errors="ignore").splitlines():
    m = re.match(r"^([A-Z0-9_\[\]\\]{6,8})\s+(-?\d+)\s+(-?\d+)", line)
    if m:
        OFFSET.setdefault(m[1].lower(), (int(m[2]), int(m[3])))


def png(name):
    """A Freedoom picture as (w, h, pixels) with pixels 0 (clear) or 0xFFRRGGBB, and its offsets."""
    im = Image.open(FREE / "sprites" / f"{name}.png").convert("RGBA")
    px = [0xFF000000 | r << 16 | g << 8 | b if a > 127 else 0 for r, g, b, a in im.getdata()]
    return im.width, im.height, px, OFFSET.get(name, (im.width // 2, im.height))


def rotation(who, frame, rot):
    """The picture of monster `who`, animation frame `frame`, seen from Doom direction `rot`."""
    who, frame = who.lower(), frame.lower()
    for p in sorted((FREE / "sprites").glob(f"{who}*.png")):
        tail = p.stem[4:]
        for k in range(0, len(tail), 2):
            if tail[k] == frame and tail[k + 1] in ("0", str(rot)):
                w, h, px, (ox, oy) = png(p.stem)
                if k:  # the second name of a file is the mirror image
                    px = [px[y * w + (w - 1 - x)] for y in range(h) for x in range(w)]
                    ox = w - ox
                return w, h, px, (ox, oy)
    raise SystemExit(f"no picture for {who} {frame} {rot}")


def c_ints(text):
    return [int(v, 0) for v in re.findall(r"0x[0-9a-fA-F]+|-?\d+", text)]


def c_array(src, name):
    m = re.search(rf"\b{name}\s*\[[^\]]*\]\s*=\s*\{{(.*?)\}};", src, re.S)
    if not m:
        raise SystemExit(f"{name} not found")
    return c_ints(m[1])


# ---- the store -----------------------------------------------------------------------------------
IMAGES, PALETTE, RLE, NAMES = [], [], bytearray(), {}


def add(w, h, px, ox=0, oy=0):
    """Appends a picture (palette of its own, at most 255 colours, run length coded); its number."""
    colours = sorted({c for c in px if c})
    if len(colours) > 255:
        im = Image.new("RGB", (w, h))
        im.putdata([(c >> 16 & 255, c >> 8 & 255, c & 255) for c in px])
        q = im.quantize(255, dither=Image.Dither.NONE).convert("RGB")
        px = [0xFF000000 | r << 16 | g << 8 | b if c else 0 for c, (r, g, b) in zip(px, q.getdata(), strict=True)]
        colours = sorted({c for c in px if c})
    index = {0: 0, **{c: i + 1 for i, c in enumerate(colours)}}
    start, pal = len(RLE), len(PALETTE)
    PALETTE.extend(colours)
    i = 0
    while i < len(px):
        n = 1
        while n < 255 and i + n < len(px) and px[i + n] == px[i]:
            n += 1
        RLE.extend((n, index[px[i]]))
        i += n
    IMAGES.append((w, h, ox, oy, pal, start))
    return len(IMAGES) - 1


def bounds(w, h, px):
    xs = [i % w for i, c in enumerate(px) if c]
    ys = [i // w for i, c in enumerate(px) if c]
    return (min(xs), min(ys), max(xs) + 1, max(ys) + 1) if xs else (0, 0, 1, 1)


def mark(name, value):
    NAMES[name] = value


# ---- monsters: easy to hard; frames: walk 0-3, hurt 4, attack 5-7 (fr0g's ar_doom.inc) -----------
MONSTERS = [  # name, sprite, frames, opacity
    ("ZOMBIE", "POSS", "ABCDGEFE"),
    ("SHOTGUN ZOMBIE", "SPOS", "ABCDGEFE"),
    ("SAILOR", "SSWV", "ABCDHEFG"),
    ("MINIGUN ZOMBIE", "CPOS", "ABCDGEFE"),
    ("SERPENTIPEDE", "TROO", "ABCDHEFG"),
    ("HATCHLING", "SKUL", "ABABECDC"),
    ("FLESH WORM", "SARG", "ABCDHEFG"),
    ("STEALTH WORM", "SARG", "ABCDHEFG"),
    ("TRILOBITE", "HEAD", "AAAAEBCD"),
    ("PAIN BRINGER", "BOS2", "ABCDHEFG"),
    ("MATRIBITE", "PAIN", "ABCAGDEF"),
    ("OCTAMINATOR", "SKEL", "ABCDLGHI"),
    ("TECHNOSPIDER", "BSPI", "ABCDIAGH"),
    ("PAIN LORD", "BOSS", "ABCDHEFG"),
    ("COMBAT SLUG", "FATT", "ABCDJGHI"),
    ("NECROMANCER", "VILE", "ABCDQGHO"),
    ("ASSAULT TRIPOD", "CYBR", "ABCDGEFE"),
    ("DREADNOUGHT", "SPID", "ABCDIAGH"),
]
ROTATIONS = (1, 2, 8, 3, 7)  # front, 45 degrees to either side, from the sides (views.h)
GRID = 48  # a monster is at most this many cubes wide and tall


def monsters():
    mark("PK_MONSTER", len(IMAGES))
    for _name, who, frames in MONSTERS:
        pics = [rotation(who, f, r) for r in ROTATIONS for f in frames]
        # from the side most are longer to one end: those views are moved to their own middle, or all pictures of
        # the monster would have to be smaller
        for r in range(3, len(ROTATIONS)):
            of_view = range(r * len(frames), (r + 1) * len(frames))
            sides = [(b[0] - pics[i][3][0], b[2] - pics[i][3][0]) for i in of_view for b in [bounds(*pics[i][:3])]]
            aside = round((min(s[0] for s in sides) + max(s[1] for s in sides)) / 2)
            for i in of_view:
                w, h, px, (ox, oy) = pics[i]
                pics[i] = (w, h, px, (ox + aside, oy))
        # one scale and one anchor for all pictures of a monster, so that it does not jump
        boxes = [
            (b[0] - o[0], b[1] - o[1], b[2] - o[0], b[3] - o[1]) for w, h, px, o in pics for b in [bounds(w, h, px)]
        ]
        x0, y0 = min(b[0] for b in boxes), min(b[1] for b in boxes)
        x1, y1 = max(b[2] for b in boxes), max(b[3] for b in boxes)
        half = max(-x0, x1)
        scale = min(1.0, GRID / (2 * half), GRID / (y1 - y0))
        for w, h, px, (ox, oy) in pics:
            cells = []
            for gy in range(GRID):
                sy = int((gy + 0.5 - (GRID - (y1 - y0) * scale) / 2) / scale + y0 + oy)
                for gx in range(GRID):
                    sx = int((gx + 0.5 - GRID / 2) / scale + ox)
                    cells.append(px[sy * w + sx] if 0 <= sx < w and 0 <= sy < h else 0)
            bx0, by0, bx1, by1 = bounds(GRID, GRID, cells)
            add(bx1 - bx0, by1 - by0, [cells[y * GRID + x] for y in range(by0, by1) for x in range(bx0, bx1)], bx0, by0)


# ---- guns: x, y in gun pixels from the middle of the card's bottom edge ---------------------------
def fr0g_guns():
    art3 = (AR / "art3.inc").read_text()
    art5 = (AR / "art5.inc").read_text()
    blob = (FR0G / "misc/fr0g/ar/art.bin").read_bytes()
    assert blob[:4] == b"FRA1"
    size = struct.unpack_from("<I", blob, 4)[0]
    art = blob[12 : 12 + size]
    rest = 12 + size
    rest_data = blob[rest + 8 : rest + 8 + struct.unpack_from("<I", blob, rest)[0]]
    # the arrays that pack_rest.py put at the end of art.bin, in the order of art_rest.inc
    sizes = {}
    for src in (
        art3,
        (AR / "art4.inc").read_text(),
        art5,
        (AR / "art6.inc").read_text(),
        (AR / "art_med.inc").read_text(),
    ):
        for kind, name, n in re.findall(r"(uint8_t|uint16_t|uint32_t)\s+(AR_\w+)\s*\[(\d+)\]\s*;", src):
            sizes[name] = (kind, int(n))
    where, at = {}, 0
    for name in re.findall(r"\{(AR_\w+), sizeof \1\}", (AR / "art_rest.inc").read_text()):
        kind, n = sizes[name]
        step = {"uint8_t": 1, "uint16_t": 2, "uint32_t": 4}[kind]
        where[name] = (at, n, step)
        at += n * step
    assert at == len(rest_data), "art_rest.inc and art.bin do not match"

    def loose(name):
        o, n, step = where[name]
        return [int.from_bytes(rest_data[o + i * step : o + (i + 1) * step], "little") for i in range(n)]

    def solid(pal, i):
        return 0xFF000000 | pal[i] & 0xFFFFFF if i else 0

    out = {}
    spal = c_array(art3, "AR_SPAL")
    table = re.search(r"AR_SHOTGUN\[19\] = \{(.*?)\};", art3, re.S)[1]
    for k, (n, w, h, x, y) in enumerate(re.findall(r"\{(AR_S\d+), (\d+), (\d+), (-?\d+), (-?\d+)\}", table)[:6]):
        out[f"sg{k}"] = (int(w), int(h), [solid(spal, i) for i in loose(n)], int(x), int(y))
    for key, name in (("gat_a", "AR_GAT_A"), ("gat_b", "AR_GAT_B"), ("gatf_a", "AR_GATF_A"), ("gatf_b", "AR_GATF_B")):
        m = re.search(rf"ar_pic {name} = \{{(\w+), (\d+), (\d+), (-?\d+), (-?\d+)\}}", art5)
        px = [c | 0xFF000000 if c else 0 for c in loose(m[1])]
        out[key] = (int(m[2]), int(m[3]), px, int(m[4]), int(m[5]))
    rpal = c_array(art5, "AR_RL_PAL")
    table = re.search(r"AR_RL\[RL_N\] = \{(.*?)\};", art5, re.S)[1]
    for k, (a, w, h, x, y) in enumerate(re.findall(r"\{(\d+), (\d+), (\d+), (-?\d+), (-?\d+)\}", table)[:6]):
        a, w, h = int(a), int(w), int(h)
        out[f"rl{k}"] = (w, h, [solid(rpal, i) for i in art[a : a + w * h]], int(x), int(y))
    # "FRG2": the newer guns, see misc/fr0g/art/guns.py
    at = blob.rfind(b"FRG2")
    count = struct.unpack_from("<I", blob, at + 4)[0]
    heads = [struct.unpack_from("<4h", blob, at + 8 + 8 * i) for i in range(count)]
    at += 8 + 8 * count
    total, check = struct.unpack_from("<II", blob, at)
    data = blob[at + 8 : at + 8 + total * 4]
    assert sum(data) & 0xFFFFFFFF == check, "art.bin: FRG2 damaged"
    at = 0
    for i, (w, h, x, y) in enumerate(heads[:20]):
        px = [c | 0xFF000000 if c >> 24 else 0 for c in struct.unpack_from(f"<{w * h}I", data, at)]
        out[f"new{i}"] = (w, h, px, x, y)
        at += 4 * w * h
    saw = (AR / "saw.inc").read_text()
    frames = re.search(r"sawframe\[4\]=\{(.*?)\};", saw, re.S)[1]
    for k, (w, h, x, y, n) in enumerate(re.findall(r"\{(\d+),(\d+),(-?\d+),(-?\d+),(\w+)\}", frames)):
        w, h = int(w), int(h)
        px = [c | 0xFF000000 if c >> 24 else 0 for c in c_array(saw, n)[: w * h]]
        out[f"saw{k}"] = (w, h, px, int(x), int(y))
    return out


def free_gun(name):
    w, h, px, (ox, oy) = png(name)
    return w, h, px, -ox - 160, -oy - 168


# per gun: idle pictures, pictures while firing (shown instead), muzzle flash (shown over it),
# pictures of the reload after a shot
GUNS = [
    # name, source, idle, fire, flash, pump
    ("SHOTGUN", "fr0g", ["sg0"], ["sg0"], ["sg4", "sg5"], ["sg1", "sg2", "sg3", "sg2", "sg1"]),
    ("DOUBLE SHOTGUN", "fr0g", ["new0"], ["new0"], ["new8", "new9"], [f"new{i}" for i in range(1, 8)]),
    ("MINIGUN", "fr0g", ["gat_a"], ["gat_a", "gat_b"], ["gatf_a", "gatf_b"], []),
    ("MISSILE LAUNCHER", "fr0g", ["rl0"], ["rl1"], ["rl2", "rl3", "rl4", "rl5"], []),
    ("POLARIC WEAPON", "fr0g", ["new10"], ["new10"], ["new12", "new13"], ["new11"]),
    ("LIGHTNING GUN", "fr0g", ["new18"], ["new18"], [], []),
    ("RAILGUN", "fr0g", ["new19"], ["new19"], [], []),
    ("SKAG 1337", "fr0g", ["new14"], ["new15"], ["new16", "new17"], []),
    ("CHAINSAW", "fr0g", ["saw0", "saw1"], ["saw2", "saw3"], [], []),
    (
        "FD SHOTGUN",
        "free",
        ["shtga0"],
        ["shtga0"],
        ["shtfa0", "shtfb0"],
        ["shtgb0", "shtgc0", "shtgd0", "shtgc0", "shtgb0"],
    ),
    ("FD MINIGUN", "free", ["chgga0"], ["chgga0", "chggb0"], ["chgfa0", "chgfb0"], []),
    ("FD MISSILE", "free", ["misga0"], ["misgb0"], ["misfa0", "misfb0", "misfc0", "misfd0"], []),
    ("FD RIPSAW", "free", ["sawgc0", "sawgd0"], ["sawga0", "sawgb0"], [], []),
]
GUN_TABLE = []


def guns():
    fr0g = fr0g_guns()
    for name, src, *groups in GUNS:
        get = fr0g.__getitem__ if src == "fr0g" else free_gun
        # the resting picture is centred and stands on the bottom edge; the others move with it
        w, h, px, x, y = get(groups[0][0])
        bx0, by0, bx1, by1 = bounds(w, h, px)
        dx, dy = -(x + (bx0 + bx1) // 2), -(y + by1)
        row = []
        for group in groups:
            first = len(IMAGES)
            for n in group:
                gw, gh, gpx, gx, gy = get(n)
                add(gw, gh, gpx, gx + dx, gy + dy)
            row.append((first, len(group)))
        GUN_TABLE.append((name, row))


# ---- effects, pick-ups ---------------------------------------------------------------------------
STRIPS = {
    "TFOG": [f"tfog{c}0" for c in "abcdefgh"],
    "FIREBALL": ["bal1a0", "bal1b0"],
    "PLASMABALL": ["bal2a0", "bal2b0"],
    "BOOM": ["mislb0", "mislc0", "misld0"],
    "PUFF": ["puffa0", "puffb0", "puffc0", "puffd0"],
    "SKAGBURST": [f"bfe1{c}0" for c in "abcdef"],
    "AMMO_SHELL": ["sboxa0"],
    "AMMO_BULLET": ["ammoa0"],
    "AMMO_ROCKET": ["broka0"],
    "AMMO_CELL": ["celpa0"],
    "HEALTH": ["media0"],
}


def strips():
    for key, names in STRIPS.items():
        mark("PK_" + key, len(IMAGES))
        mark("PK_" + key + "_N", len(names))
        for n in names:
            w, h, px, _ = png(n)
            add(w, h, px, -w // 2, -h // 2)


# ---- sounds: 8 bit mono, at most 1.6 s -----------------------------------------------------------
# name, file, and for some the loudness wanted (see evened). Voices named _1, _2, ... are variants of
# one another and have to stay together: the game picks one by counting on from the first.
SOUNDS = [
    ("SHOTGUN", "dsshotgn"),
    ("DOUBLE", "dsdshtgn"),
    ("GUN", "dspistol"),
    ("MISSILE", "dsrlaunc"),
    ("POLARIC", "dsplasma"),
    ("LIGHTNING", "dsfirsht"),
    ("RAIL", "dsbfg"),
    ("SKAG", "dsbfg"),
    ("SAW_UP", "dssawup"),
    ("SAW_IDLE", "dssawidl"),
    ("SAW_CUT", "dssawhit"),
    ("PUMP", "dssgcock"),
    ("BREAK_OPEN", "dsdbopn"),
    ("BREAK_LOAD", "dsdbload", 25),
    ("BREAK_SHUT", "dsdbcls"),
    ("WEAPON_UP", "dswpnup"),
    ("EMPTY", "dsnoway"),
    ("BOOM", "dsrxplod"),
    ("BLAST", "dsbarexp", 60),
    ("GIBS", "dsslop"),
    ("FIREBALL", "dsfirsht"),
    ("FIREBALL_HIT", "dsfirxpl"),
    ("FLAME", "dsflamst", 60),
    ("FLAME_HIT", "dsflame"),
    ("TELEPORT", "dstelept"),
    ("ITEM", "dsitemup"),
    ("BEST", "dsgetpow", 50),
    ("HURT", "dsplpain"),
    ("DEAD", "dspldeth"),
    ("DEAD_LOUD", "dspdiehi"),
    ("BITE", "dsclaw"),
    # monsters: seen, attacking, hurt, killed
    ("SEE_HUMAN_1", "dsposit1"),
    ("SEE_HUMAN_2", "dsposit2"),
    ("SEE_HUMAN_3", "dsposit3"),
    ("SEE_SERPENTIPEDE_1", "dsbgsit1"),
    ("SEE_SERPENTIPEDE_2", "dsbgsit2"),
    ("SEE_WORM", "dssgtsit"),
    ("SEE_TRILOBITE", "dscacsit"),
    ("SEE_BRINGER", "dskntsit"),
    ("SEE_MATRIBITE", "dspesit", 40),
    ("SEE_OCTAMINATOR", "dsskesit"),
    ("SEE_TECHNOSPIDER", "dsbspsit"),
    ("SEE_LORD", "dsbrssit"),
    ("SEE_SLUG", "dsmansit", 40),
    ("SEE_NECROMANCER", "dsvilsit"),
    ("SEE_TRIPOD", "dscybsit"),
    ("SEE_DREADNOUGHT", "dsspisit"),
    ("ACT_HATCHLING", "dssklatk"),
    ("ACT_WORM", "dssgtatk", 55),
    ("ACT_OCTAMINATOR", "dsskeatk", 60),
    ("ACT_SLUG", "dsmanatk", 40),
    ("ACT_NECROMANCER", "dsvilatk", 40),
    ("PAIN_HUMAN", "dspopain"),
    ("PAIN_BEAST", "dsdmpain", 50),
    ("PAIN_MATRIBITE", "dspepain", 35),
    ("PAIN_SLUG", "dsmnpain", 50),
    ("PAIN_NECROMANCER", "dsvipain", 40),
    ("DIE_HUMAN_1", "dspodth1"),
    ("DIE_HUMAN_2", "dspodth2"),
    ("DIE_HUMAN_3", "dspodth3"),
    ("DIE_SERPENTIPEDE_1", "dsbgdth1"),
    ("DIE_SERPENTIPEDE_2", "dsbgdth2"),
    ("DIE_HATCHLING", "dsskldth"),
    ("DIE_WORM", "dssgtdth"),
    ("DIE_TRILOBITE", "dscacdth"),
    ("DIE_BRINGER", "dskntdth"),
    ("DIE_MATRIBITE", "dspedth", 60),
    ("DIE_OCTAMINATOR", "dsskedth"),
    ("DIE_TECHNOSPIDER", "dsbspdth"),
    ("DIE_LORD", "dsbrsdth"),
    ("DIE_SLUG", "dsmandth", 40),
    ("DIE_NECROMANCER", "dsvildth"),
    ("DIE_TRIPOD", "dscybdth"),
    ("DIE_DREADNOUGHT", "dsspidth"),
]
LONGEST, FADE = 1.6, 0.15  # seconds
PCM, CLIPS = bytearray(), []


def loudest(x, rate):
    """The loudness of the loudest 50 ms, 0 to 128."""
    n = rate // 20
    return max((sum(v * v for v in x[i : i + n]) / n) ** 0.5 for i in range(0, len(x), n))


def evened(x, rate, wanted):
    """Louder or quieter until the loudest 50 ms are `wanted`; at most 1 sample in 200 is cut off."""
    peaks = sorted(map(abs, x))
    gain = min(wanted / loudest(x, rate), 127 / max(1, peaks[len(x) - 1 - len(x) // 200]))
    return [max(-128, min(127, round(v * gain))) for v in x]


def sounds():
    clips = {}  # a file used twice is kept once
    for name, file, *wanted in SOUNDS:
        if (file, *wanted) not in clips:
            with wave.open(str(FREE / "sounds" / f"{file}.wav")) as f:
                assert f.getnchannels() == 1 and f.getsampwidth() == 1, name
                rate, whole = f.getframerate(), f.getnframes()
                x = [v - 128 for v in f.readframes(min(whole, int(rate * LONGEST)))]
            if wanted:
                x = evened(x, rate, wanted[0])
            if len(x) < whole:  # cut short: fade out instead of breaking off
                n = int(rate * FADE)
                x[-n:] = [round(v * (n - i) / n) for i, v in enumerate(x[-n:])]
            clips[(file, *wanted)] = (len(PCM), len(x), rate)
            PCM.extend(v + 128 for v in x)
        CLIPS.append(clips[(file, *wanted)])


# ---- writing -------------------------------------------------------------------------------------
def rows(values, per, fmt):
    return "".join("    " + "".join(fmt % v for v in values[i : i + per]) + "\n" for i in range(0, len(values), per))


monsters(), guns(), strips(), sounds()
HEAD = """// SPDX-License-Identifier: GPL-2.0-or-later AND BSD-3-Clause AND MIT AND CC0-1.0
/* Written by tools/pack_assets.py, do not edit. Sources and licences: THIRD_PARTY.md.
 * Freedoom material: Copyright (c) 2001-2027 Contributors to the Freedoom project, BSD-3-Clause
 * (full text in THIRD_PARTY.md). fr0gzero-Goggle: Copyright (c) 2022 The HDZero Goggle Project, MIT (THIRD_PARTY.md).
 * Xonotic material: Copyright (c) the Xonotic contributors, GPL-2.0-or-later. */
"""
h = (
    HEAD
    + """#ifndef FPV_INVADERS_PACK_H
#define FPV_INVADERS_PACK_H
#include <stdint.h>

/* a picture: size, offset, where its colours and its run length coded pixels start */
typedef struct { uint16_t w, h; int16_t x, y; uint32_t pal, rle; } pk_image;
typedef struct { uint32_t at, len, rate; } pk_clip;      /* 8 bit mono samples */
extern const pk_image PK_IMAGES[];
extern const uint32_t PK_PALETTE[];
extern const uint8_t PK_RLE[], PK_PCM[];
extern const pk_clip PK_CLIPS[];

#define PK_GRID %d              /* cubes across the widest monster */
#define PK_KINDS %d
#define PK_VIEWS %d
#define PK_FRAMES 8             /* walk 0-3, hurt 4, attack 5-7 */
#define PK_GUNS %d
"""
    % (GRID, len(MONSTERS), len(ROTATIONS), len(GUNS))
)
for k, v in NAMES.items():
    h += f"#define {k} {v}\n"
h += f"#define PK_IMAGE_N {len(IMAGES)}\n"
h += "/* per gun and group (idle, fire, flash, pump): first picture and number of pictures */\n"
h += "typedef struct { uint16_t first[4]; uint8_t n[4]; } pk_gun;\nextern const pk_gun PK_GUN[PK_GUNS];\n"
h += "enum {\n" + "".join(f"    PK_S_{n},\n" for n, *_ in SOUNDS) + "    PK_SOUNDS\n};\n#endif\n"
c = HEAD + '#include "pack.h"\n\n'
c += "const pk_image PK_IMAGES[] = {\n" + rows(IMAGES, 4, "{%d,%d,%d,%d,%d,%d},") + "};\n"
c += "const uint32_t PK_PALETTE[] = {\n" + rows(PALETTE, 10, "0x%08X,") + "};\n"
c += "const uint8_t PK_RLE[] = {\n" + rows(list(RLE), 40, "%d,") + "};\n"
c += "const uint8_t PK_PCM[] = {\n" + rows(list(PCM), 40, "%d,") + "};\n"
c += "const pk_clip PK_CLIPS[] = {\n" + rows(CLIPS, 4, "{%d,%d,%d},") + "};\n"
c += "const pk_gun PK_GUN[PK_GUNS] = {\n"
for name, row in GUN_TABLE:
    c += "    {{%s},{%s}},   /* %s */\n" % (",".join(str(a) for a, _ in row), ",".join(str(n) for _, n in row), name)
c += "};\n"
(REPO / "src/pack.h").write_text(h)
(REPO / "src/pack_data.c").write_text(c)
print(f"{len(IMAGES)} pictures, {len(PALETTE)} colours, {len(RLE) // 1024} KiB pictures, {len(PCM) // 1024} KiB sound")
