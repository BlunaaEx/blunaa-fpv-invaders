#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Writes the pictures in docs/images: the game, drawn by its own renderer, over a landscape made here.
They are not photographs of the goggles and say so where they are shown.

Usage: make_pictures.py <tinkerglass checkout>. Needs a C compiler and Python 3 with Pillow and numpy."""

import math
import pathlib
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image, ImageFilter

REPO = pathlib.Path(__file__).resolve().parent.parent
W, H = 1440, 1080
NAMES = ["aim", "fireball", "hit", "game_over"]
SOURCES = ["game", "horizon", "render", "draw_world", "draw_hud", "check", "gfx", "art", "pack_data"]


def noise(rng: np.random.Generator, w: int, h: int, cell: int) -> np.ndarray:
    """Smooth noise 0..1 with spots of about `cell` pixels, finer ones on top."""
    out, share, total = np.zeros((h, w)), 1.0, 0.0
    while cell >= 2:
        small = rng.random((h // cell + 2, w // cell + 2)) * 255
        layer = Image.fromarray(small.astype(np.uint8)).resize((w, h), Image.Resampling.BICUBIC)
        out += share * np.asarray(layer) / 255
        total += share
        share, cell = share / 2, cell // 2
    return out / total


def landscape(seed: int, drop: float, lean: float) -> Image.Image:
    """A meadow with hills and clouds, as a drone sees it from a few metres up: the horizon `drop` px
    below the middle of the picture, turned by `lean`."""
    rng = np.random.default_rng(seed)
    wide, high = (2016, 1536) if lean else (W, H)  # room to turn it
    picture = meadow(rng, wide, high, high / 2 + drop)
    if not lean:
        return picture
    left, top = (wide - W) // 2, (high - H) // 2
    turned = picture.rotate(math.degrees(lean), Image.Resampling.BICUBIC)
    return turned.crop((left, top, left + W, top + H))


def meadow(rng: np.random.Generator, wide: int, high: int, horizon: float) -> Image.Image:
    y, _ = np.mgrid[0:high, 0:wide]
    share = np.clip(y / horizon, 0, 1)[..., None]
    px = (1 - share) * np.array([86, 130, 184]) + share * np.array([196, 212, 222])
    clouds = np.clip((noise(rng, wide, high, 256) - 0.5) * 4, 0, 1)[..., None]
    px = px * (1 - 0.7 * clouds) + 0.7 * clouds * np.array([236, 238, 240])
    for back, (height, colour) in enumerate([(130, (120, 142, 156)), (75, (84, 110, 96)), (30, (52, 76, 48))]):
        line = horizon - height * (0.3 + noise(rng, wide, 2, 240 >> back)[0])
        inside = (y > line)[..., None]
        grain = 0.85 + 0.3 * noise(rng, wide, high, 16)[..., None]
        px = np.where(inside, np.array(colour) * grain, px)
    ground = (y > horizon)[..., None]
    near = np.clip((y - horizon) / (high - horizon), 0, 1)[..., None]
    grass = (1 - near) * np.array([92, 112, 62]) + near * np.array([70, 92, 40])
    spots = noise(rng, wide, high, 64)[..., None]
    blades = rng.random((high, wide, 1))
    px = np.where(ground, grass * (0.62 + 0.5 * spots + 0.28 * blades * (0.3 + 0.7 * near)), px)
    return Image.fromarray(np.clip(px, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2))


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    sdk = pathlib.Path(sys.argv[1]) / "device/sdk"
    images = REPO / "docs/images"
    images.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        sources = [REPO / f"src/{s}.c" for s in SOURCES]
        flags = ["-std=gnu11", "-O2", f"-I{REPO / 'src'}", f"-I{sdk}"]
        program = pathlib.Path(d) / "pictures"
        subprocess.run(["cc", *flags, REPO / "tools/pictures.c", *sources, "-lm", "-o", program], check=True)
        levels = subprocess.run([program, d], check=True, capture_output=True, text=True).stdout.splitlines()
        for i, name in enumerate(NAMES, 1):
            raw = (pathlib.Path(d) / f"{i}.raw").read_bytes()
            card = Image.frombytes("RGBA", (W, H), raw, "raw", "BGRA")
            drop, lean = map(float, levels[i - 1].split())
            picture = landscape(i, drop, lean).convert("RGBA")
            picture.alpha_composite(card)
            small = picture.convert("RGB").resize((960, 720), Image.Resampling.LANCZOS)
            small.save(images / f"{name}.jpg", quality=82, optimize=True, progressive=True)


if __name__ == "__main__":
    main()
