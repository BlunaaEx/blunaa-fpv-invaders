#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Plays a flight from a support report again on a PC, through the game itself (tools/replay.c).

Usage: replay_flight.py <report.json or motion.log> [options]

Says how the flight would go: how far the monsters were from their places on the screen, when that was worst,
hits, kills, score. With --at it writes pictures of those moments, with --video a film (needs ffmpeg). The drone's
picture is not in a report: spots that move as it did stand for it. Nor is which monsters came: another --seed
brings them to other places. --camera and --aim try other settings on the same flight.

Needs a C compiler and a tinkerglass checkout (--tg or TG). A report belongs to whoever sent it: do not put one into
the repository."""

import argparse
import bisect
import json
import os
import pathlib
import shutil
import statistics
import struct
import subprocess
import sys
import tempfile
import zlib
from typing import NamedTuple

REPO = pathlib.Path(__file__).resolve().parent.parent
LOGS = {"last": "blunaa_fpv_invaders/motion.log", "before": "blunaa_fpv_invaders/motion.prev.log"}
SOURCES = ["frame", "game", "horizon", "ground", "light", "check", "render", "draw_world", "draw_hud", "gfx", "art"]
W, H = 720, 540


class Seen(NamedTuple):
    ms: float
    born: int
    kind: int
    x: float  # its place when the picture was taken, px on the card
    y: float
    shown_x: float  # where it was drawn
    shown_y: float
    size: float
    card: float  # when that came on the screen, ms
    known: int
    aimed: int


def log_of(path: pathlib.Path, flight: str) -> str:
    try:
        text = path.read_text(encoding="utf-8")
    except (OSError, ValueError) as e:
        sys.exit(f"replay_flight: {path}: {e}")
    if text.lstrip().startswith("{"):
        log = json.loads(text).get("logs", {}).get(LOGS[flight])
        if not log:
            sys.exit(f"replay_flight: no movement of the flight '{flight}' in the report (setting: Keep the movement)")
        text = "\n".join(log) if isinstance(log, list) else log
    if not text.startswith("motion "):
        sys.exit("replay_flight: not a file of this kind")
    return text


def build(tg: pathlib.Path, where: pathlib.Path) -> pathlib.Path:
    program = where / "replay"
    flags = ["-std=gnu11", "-O2", f"-I{REPO / 'src'}", f"-I{tg / 'device/sdk'}"]
    sources = [REPO / f"src/{s}.c" for s in [*SOURCES, "pack_data"]]
    compiler = os.environ.get("CC", "cc")
    subprocess.run([compiler, *flags, REPO / "tools/replay.c", *sources, "-lm", "-o", program], check=True)
    return program


def png(path: pathlib.Path, rgb: bytes) -> None:
    lines = b"".join(b"\0" + rgb[y * W * 3 : (y + 1) * W * 3] for y in range(H))

    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    head = struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)
    path.write_bytes(
        b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head) + chunk(b"IDAT", zlib.compress(lines)) + chunk(b"IEND", b"")
    )


def read_table(text: str) -> tuple[list[Seen], list[str]]:
    seen, events = [], []
    for line in text.splitlines():
        word, rest = line.split(" ", 1)
        if word == "at":
            n = rest.split()
            seen.append(Seen(float(n[0]), int(n[1]), int(n[2]), *map(float, n[3:9]), int(n[9]), int(n[10])))
        else:
            events.append(line)
    return seen, events


def misses(seen: list[Seen]) -> list[tuple[float, float, float]]:
    """For each picture: when its card came on the screen, and how far the monster on it was from where it belonged
    by then: in px, and as a share of its size. The place at that moment lies between two later pictures."""
    out = []
    flights: dict[int, list[Seen]] = {}
    for s in seen:
        flights.setdefault(s.born, []).append(s)
    for one in flights.values():
        times = [s.ms for s in one]
        for s in one:
            k = bisect.bisect_left(times, s.card)
            if k == 0 or k >= len(one) or not s.known or times[k] - times[k - 1] > 200:
                continue
            a, b = one[k - 1], one[k]
            part = (s.card - a.ms) / (b.ms - a.ms)
            x, y = a.x + part * (b.x - a.x), a.y + part * (b.y - a.y)
            off = ((s.shown_x - x) ** 2 + (s.shown_y - y) ** 2) ** 0.5
            out.append((s.card, off, off / s.size))
    return sorted(out)


def worst(off: list[tuple[float, float, float]], most: int = 5) -> list[tuple[float, float, float]]:
    """The worst moments, a second apart at least."""
    out: list[tuple[float, float, float]] = []
    for m in sorted(off, key=lambda m: -m[1]):
        if all(abs(m[0] - o[0]) >= 1000 for o in out):
            out.append(m)
        if len(out) == most:
            break
    return sorted(out)


def describe(seen: list[Seen], events: list[str]) -> list[str]:
    end = events[-1].split()
    count = dict(zip(end[2::2], map(int, end[3::2]), strict=True))
    kills = [e.split() for e in events if e.startswith("kill ")]
    hurt = sum(e.startswith("hurt ") for e in events)
    aimed = 100 * sum(s.aimed for s in seen) / len(seen) if seen else 0
    points = max([int(e.split()[2]) for e in events if e.startswith("over ")] + [int(k[3]) for k in kills[-1:]] + [0])
    out = [
        f"{float(end[1]) / 1000:.0f} s, {count['spawned']} monsters, {count['kills']} kills, {count['shots']} shots, "
        f"{points} points, hit {hurt} times, dodged {count['dodged']}, a monster aimed at {aimed:.0f} % of the time"
    ]
    off = misses(seen)
    if len(off) < 20:
        return [*out, "too little to say how well the monsters kept their places"]
    px, share = sorted(m[1] for m in off), sorted(m[2] for m in off)
    high, half = len(off) * 19 // 20, 100 * statistics.median(share)
    out.append(
        f"off their places on the screen: mostly {statistics.median(px):.1f} px ({half:.0f} % of "
        f"their size), one in twenty more than {px[high]:.0f} px ({100 * share[high]:.0f} %)"
    )
    out.append("worst at " + ", ".join(f"{ms / 1000:.1f} s ({o:.0f} px)" for ms, o, _ in worst(off)))
    return out


def run(program: pathlib.Path, log: pathlib.Path, args: argparse.Namespace, d: pathlib.Path) -> str:
    """Runs it, writes the pictures or the film that are asked for, and returns the table."""
    table = d / "table"
    call = [program, log, table, str(args.seed), str(args.camera), str(args.aim)]
    if args.video:
        if not shutil.which("ffmpeg"):
            sys.exit("replay_flight: --video needs ffmpeg")
        film = ["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}"]
        film += ["-r", "60", "-i", "-", "-pix_fmt", "yuv420p", "-crf", "20", str(args.video)]
        with subprocess.Popen([*call, "60"], stdout=subprocess.PIPE) as game:
            subprocess.run(film, stdin=game.stdout, check=True)
        if game.returncode:
            sys.exit("replay_flight: the game could not play this")
    else:
        times = sorted(round(1000 * t) for t in args.at)
        done = subprocess.run([*call, "0", *map(str, times)], stdout=subprocess.PIPE, check=False)
        if done.returncode:
            sys.exit("replay_flight: the game could not play this")
        for i, ms in enumerate(times):
            png(args.out / f"at_{ms / 1000:.2f}s.png", done.stdout[i * W * H * 3 : (i + 1) * W * H * 3])
    return table.read_text(encoding="utf-8")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("file", type=pathlib.Path)
    parser.add_argument("--tg", type=pathlib.Path, default=os.environ.get("TG"), help="a tinkerglass checkout")
    parser.add_argument("--flight", choices=LOGS, default="last")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--camera", type=int, default=-1, help="Camera angle, degrees; as in the flight without it")
    parser.add_argument("--aim", type=int, choices=[0, 1], default=-1, help="1: by turning only")
    parser.add_argument("--at", type=float, action="append", default=[], help="a picture at this second; several times")
    parser.add_argument("--out", type=pathlib.Path, default=pathlib.Path(), help="directory for the pictures")
    parser.add_argument("--video", type=pathlib.Path, help="a film of the whole flight, .mp4")
    args = parser.parse_args()
    if not args.tg:
        parser.error("--tg or TG: where is a tinkerglass checkout?")
    text = log_of(args.file, args.flight)
    args.out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as name:
        d = pathlib.Path(name)
        log = d / "motion.log"
        log.write_text(text, encoding="utf-8")
        print("\n".join(describe(*read_table(run(build(args.tg, d), log, args, d)))))


if __name__ == "__main__":
    main()
