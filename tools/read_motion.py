#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Reads how the picture moved in a flight (src/motion.h) and says how well the look-ahead would have fitted.

Usage: read_motion.py <report.json or motion.log> [--screen MS]

The game draws a monster where it will be when the picture is on the screen. How far that is off depends on
how the drone really moves, so the rules are compared here on what it did: for every picture, the movement
that a rule expects is held against the one that came. --screen: from handing a picture over until it is
shown (the line "on the screen ... ms after it was handed over" in the log), 10 without it.

A report belongs to whoever sent it: do not put one into the repository."""

import argparse
import bisect
import json
import math
import pathlib
import re
import statistics
import sys
from typing import NamedTuple

NAMES = ("blunaa_fpv_invaders/motion.prev.log", "blunaa_fpv_invaders/motion.log")  # oldest first
KNOWN, ROUGH, RETURNED, DISPLAY, GROUND = 1, 2, 4, 8, 16
CARD = 6.0  # px on the card for one of the reduced picture (camera picture 720 x 540), where the file does not say


class Row(NamedTuple):
    ms: int
    x: float  # since the picture before, px of the reduced picture
    y: float
    turn: float  # rad
    zoom: float
    flags: int
    age: int  # ms: on the screen for so long when it was taken over
    track: int
    late: int  # ms: until what was drawn for it was handed over


def scale_of(text: str) -> float:
    """The same as the file has it (since 4.1.0)."""
    found = re.search(r"^with .*\bscale ([\d.]+)", text, re.MULTILINE)
    return float(found[1]) if found else CARD


def parse(text: str) -> list[Row]:
    lines = text.splitlines()
    if not lines or not lines[0].startswith(("motion 1,", "motion 2,")):
        sys.exit("read_motion: not a file of this kind")
    rows = []
    for line in lines[1:]:
        if line.startswith("with "):  # the settings (since 4.1.0), for replay_flight.py
            continue
        n = [int(v) for v in line.split()]
        if len(n) >= 9:
            rows.append(Row(n[0], n[1] / 8, n[2] / 8, n[3] / 1e4, n[4] / 1e4, n[5], n[6], n[7], n[8]))
    return rows


def pieces(rows: list[Row]) -> list[list[Row]]:
    """Without the pictures that were not followed: what is left hangs together."""
    out: list[list[Row]] = [[]]
    for a, b in zip([None, *rows], rows, strict=False):
        if not b.flags & KNOWN or (a and b.ms - a.ms > 200):
            out.append([])
        if b.flags & KNOWN:
            out[-1].append(b)
    return [p for p in out if len(p) > 12]


def careful(speeds: list[float]) -> float:
    """The rule of the mod (src/predict.h): the smaller of the last two, four fifths of it."""
    now, before = speeds[-1], speeds[-2]
    return 0 if now * before <= 0 else 0.8 * min(now, before, key=abs)


def trend(speeds: list[float], lead: float, apart: float) -> float:
    """A line through the last five speeds, in the middle of the time to look ahead."""
    n = len(speeds)
    middle, mean = (n - 1) / 2, sum(speeds) / n
    slope = sum((i - middle) * (v - mean) for i, v in enumerate(speeds)) / sum((i - middle) ** 2 for i in range(n))
    return mean + slope * (middle + lead / 2 / apart)


RULES = {
    "no look-ahead": lambda s, lead, apart: 0,
    "as the mod does": lambda s, lead, apart: careful(s),
    "the last speed": lambda s, lead, apart: s[-1],
    "mean of the last three": lambda s, lead, apart: sum(s[-3:]) / 3,
    "trend of the last five": lambda s, lead, apart: trend(s, lead, apart),
}


def errors(rows: list[Row], screen: float, scale: float) -> dict[str, tuple[float, float]]:
    """For each rule: how far it is off, root of the mean square and the worst twentieth, px on the card."""
    off: dict[str, list[float]] = {name: [] for name in RULES}
    for piece in pieces(rows):
        times = [r.ms for r in piece]
        where = []
        x = y = 0.0
        for r in piece:
            x, y = x + r.x, y + r.y
            where.append((x, y))
        speed = [(r.x / max(1, r.ms - a.ms), r.y / max(1, r.ms - a.ms)) for a, r in zip(piece, piece[1:], strict=False)]
        for i in range(5, len(piece)):
            lead = piece[i].late + piece[i].age + screen
            k = bisect.bisect_left(times, times[i] + lead)
            if lead <= 0 or k >= len(piece):
                continue
            part = (times[i] + lead - times[k - 1]) / (times[k] - times[k - 1])
            came = [where[k - 1][c] + part * (where[k][c] - where[k - 1][c]) - where[i][c] for c in (0, 1)]
            apart = (times[i] - times[i - 5]) / 5
            for name, rule in RULES.items():
                is_ = [rule([s[c] for s in speed[i - 5 : i]], lead, apart) * lead for c in (0, 1)]
                off[name].append(scale * math.hypot(is_[0] - came[0], is_[1] - came[1]))
    out = {}
    for name, values in off.items():
        if values:
            values.sort()
            root = math.sqrt(sum(v * v for v in values) / len(values))
            out[name] = (root, values[min(len(values) - 1, len(values) * 19 // 20)])
    return out


def describe(text: str, screen: float) -> list[str]:
    rows, scale = parse(text), scale_of(text)
    if len(rows) < 30:
        return ["  too short"]
    share = lambda flag: 100 * sum(bool(r.flags & flag) for r in rows) // len(rows)  # noqa: E731
    middle = lambda values: statistics.median(values)  # noqa: E731
    fastest = max(math.hypot(r.x, r.y) for r in rows) * scale
    age, track, late = middle([r.age for r in rows]), middle([r.track for r in rows]), middle([r.late for r in rows])
    out = [
        f"  {len(rows)} pictures in {(rows[-1].ms - rows[0].ms) / 1000:.0f} s, followed {share(KNOWN)} %, only "
        f"roughly {share(ROUGH)} %, from the display {share(DISPLAY)} %, ground found {share(GROUND)} %",
        f"  mostly {age:.0f} ms on the screen when taken over, {track:.0f} ms to follow, "
        f"{late:.0f} ms until handed over; fastest {fastest:.0f} px a picture",
    ]
    found = errors(rows, screen, scale)
    if not found:
        return [*out, "  no stretch long enough to compare the look-ahead"]
    out.append("  look-ahead: off by so many px on the card (all; the worst twentieth from)")
    best = min(found, key=lambda name: found[name][0])
    out += [f"    {n:24s} {r:6.1f} {w:6.1f}{'   <- best here' if n == best else ''}" for n, (r, w) in found.items()]
    return out


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("file", type=pathlib.Path)
    parser.add_argument("--screen", type=float, default=10)
    args = parser.parse_args()
    try:
        text = args.file.read_text(encoding="utf-8")
    except (OSError, ValueError) as e:
        sys.exit(f"read_motion: {args.file}: {e}")
    if not text.lstrip().startswith("{"):
        print("\n".join([args.file.name, *describe(text, args.screen)]))
        return
    logs = json.loads(text).get("logs", {})
    there = [n for n in NAMES if logs.get(n)]
    if not there:
        sys.exit("read_motion: the report does not say how the picture moved (since 4.0.0; setting: Keep the movement)")
    for name in there:
        log = logs[name]
        print("\n".join([name, *describe("\n".join(log) if isinstance(log, list) else log, args.screen)]))


if __name__ == "__main__":
    main()
