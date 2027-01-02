#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Host test: tools/replay_flight.py on a file that the program has written (argv 1) and on made-up flights, in
which it is known how the game has to go. Needs a C compiler and TG, a tinkerglass checkout."""

import json
import math
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import zlib
from collections.abc import Callable

TOOL = pathlib.Path(__file__).resolve().parent.parent / "tools" / "replay_flight.py"
FOCAL = 0.3475 * 240  # px of the reduced picture, as the game takes the lens to be (src/horizon.h)
Angle = Callable[[float], float]


def flight(seconds: int, yaw: Angle, pitch: Angle, roll: Angle, late: int = 21, camera: int = 15) -> str:
    """What the game writes when a drone looks about like that on the spot, its flight data in the OSD."""
    with_ = f"with card 1440 1080 scale 6.0000 camera {camera} display 10 difficulty 1 aim 1 predict 1 soft 1 lens 0"
    lines = ["motion 2, FPV Invaders, made up", with_]
    before = None
    for i in range(seconds * 30):
        now = [angle(i / 30) for angle in (yaw, pitch, roll)]
        y, p, r = (math.radians(a - b) for a, b in zip(now, before or now, strict=True))
        before = now
        move = f"{round(-8 * y * FOCAL)} {round(8 * p * FOCAL)} {round(-1e4 * r)} 0"
        data = f"{round(10 * now[1])} {round(10 * now[2])} {round(now[0]) % 360}"
        lines.append(f"{round(i * 1000 / 30)} {move} 1 4 6 {late} 0 0 {data}")
    return "\n".join(lines) + "\n"


def play(content: str, *flags: str, where: pathlib.Path | None = None) -> subprocess.CompletedProcess[str]:
    with tempfile.TemporaryDirectory() as d:
        path = pathlib.Path(d) / "file"
        path.write_text(content, encoding="utf-8")
        call = [sys.executable, TOOL, path, "--out", where or d, *flags]
        return subprocess.run(call, capture_output=True, text=True, check=False)


def number(out: str, before: str, after: str = "") -> float:
    found = re.search(rf"{before}([\d.]+){after}", out)
    assert found, out
    return float(found[1])


def picture(path: pathlib.Path) -> list[bytes]:
    """The lines of a picture, 3 bytes for a pixel."""
    data = path.read_bytes()
    assert data.startswith(b"\x89PNG\r\n\x1a\n") and data[16:24] == (720).to_bytes(4, "big") + (540).to_bytes(4, "big")
    at = data.index(b"IDAT")
    raw = zlib.decompress(data[at + 4 : at + 4 + int.from_bytes(data[at - 4 : at], "big")])
    return [raw[y * 2161 + 1 : (y + 1) * 2161] for y in range(540)]


# what the program itself has written can be played
own = play(pathlib.Path(sys.argv[1]).read_text(encoding="utf-8"))
assert own.returncode == 0 and re.match(r"\d+ s, \d+ monsters, \d+ kills", own.stdout), own.stdout + own.stderr

# A drone that hovers and looks about: aiming by turning only hits, with the height it does not.
# The tilt of a hovering drone is no more than a few degrees, and its camera points up 15.
hover = flight(
    120,
    lambda t: 25 * math.sin(t / 2) + 8 * math.sin(1.7 * t),
    lambda t: 3 * math.sin(0.9 * t),
    lambda t: 4 * math.sin(0.7 * t),
)
turning, height = play(hover).stdout, play(hover, "--aim", "0").stdout
assert number(turning, "monsters, ", " kills") >= 5 > number(height, "monsters, ", " kills"), turning + height
# the same flight gives the same game, another seed another one
assert play(hover).stdout == turning != play(hover, "--seed", "2").stdout

# How far a monster is off its place: hardly in a steady turn, more the longer the way to the screen takes
sway = [flight(60, lambda t: 20 * math.sin(3 * t), lambda t: 0, lambda t: 0, late) for late in (10, 60)]
little, much = (number(play(s).stdout, "mostly ", " px") for s in sway)
assert little < much < 60, (little, much)

# pictures: the sky above, the ground below, the horizon as far down as the camera points up
still = flight(20, lambda t: 0, lambda t: 0, lambda t: 0)
with tempfile.TemporaryDirectory() as d:
    out = pathlib.Path(d)
    got = play(still, "--at", "1.5", "--at", "0.5", where=out)
    assert got.returncode == 0 and sorted(p.name for p in out.iterdir()) == ["at_0.50s.png", "at_1.50s.png"]
    for name in out.iterdir():
        column = [line[300:303] for line in picture(name)]  # left of everything that is drawn
        ground = next(y for y in range(200, 540) if column[y][0] < 100 and column[y + 9][0] < 100)
        assert abs(ground - (270 + 0.5 * 0.3475 * 1440 * math.tan(math.radians(15)))) < 4, ground
    if shutil.which("ffmpeg"):
        film = out / "film.mp4"
        assert play(still, "--video", str(film)).returncode == 0 and film.stat().st_size > 10000

# in a report, in both formats, and the flight before
name = "blunaa_fpv_invaders/motion"
for lines in (str, str.splitlines):
    report = json.dumps({"logs": {f"{name}.log": lines(hover), f"{name}.prev.log": lines(still)}})
    assert play(report).stdout == turning and play(report, "--flight", "before").stdout.startswith("20 s, ")
for wrong in ("", "something else", json.dumps({"logs": {}}), "motion 2, nothing in it\n"):
    bad = play(wrong)
    assert bad.returncode == 1 and "replay_flight: " in bad.stderr, bad.stderr
assert os.environ.get("TG")
print("replay_flight: own file, aiming, look-ahead, pictures, film, report, wrong files refused ok")
