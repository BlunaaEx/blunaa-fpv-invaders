#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Host test: tools/read_report.py on logs that the program has just written.
argv: the log of a run on the plane, of a run that ended in a crash, of a run with flight data."""

import json
import pathlib
import subprocess
import sys
import tempfile

TOOL = pathlib.Path(__file__).resolve().parent.parent / "tools" / "read_report.py"
VERSION = json.loads((TOOL.parent.parent / "mod.json").read_text(encoding="utf-8"))["version"]
GAME = "blunaa_fpv_invaders/game"
good, crashed, flown = (pathlib.Path(p).read_text(encoding="utf-8") for p in sys.argv[1:4])

status = {
    "version": "0.4.0",
    "ram": True,
    "armed": True,
    "disabled": False,
    "mods": [{"id": "blunaa_fpv_invaders", "version": VERSION, "kind": "mod"}],
    "last_crash": None,
}


def read(report: object, *flags: str) -> subprocess.CompletedProcess[str]:
    with tempfile.TemporaryDirectory() as d:
        path = pathlib.Path(d) / "report.json"
        path.write_text(report if isinstance(report, str) else json.dumps(report), encoding="utf-8")
        return subprocess.run([sys.executable, TOOL, path, *flags], capture_output=True, text=True, check=False)


def report(number: int, logs: dict[str, str], **changes: object) -> dict:
    as_kept = {k: v.splitlines() for k, v in logs.items()} if number == 2 else logs
    return {"report": number, "created": "now", "client": "test", "firmware": "01.00.1600", "logs": as_kept} | {
        "status": status | changes
    }


def run_of(out: str, name: str) -> str:
    """The part of the output about one run."""
    return next(part for part in out.split("\n\n") if part.startswith(name))


logs = {f"{GAME}.log": good, f"{GAME}.prev.log": crashed, "tinkerglass.log": "x"}
one, two = (read(report(n, logs)) for n in (1, 2))
assert one.returncode == two.returncode == 0, one.stderr + two.stderr
assert one.stdout.replace("format 1", "format 2") == two.stdout  # the same from both formats
out = one.stdout
assert "tried until the restart), start at power-on on" in out
assert f"the game   {VERSION}" in out
assert out.index("game.prev.log:") < out.index("game.log:")  # oldest first

# every line of the program that is read is still written the way it is read
newest = run_of(out, "game.log:")
assert newest.startswith(f"game.log: {VERSION}, started 20")
assert "not in the log" not in newest, newest
assert "?" not in newest, newest
assert "plane in use" in newest
assert "played     about 0 s" not in newest
assert "LOOK" not in newest, newest

oldest = run_of(out, "game.prev.log:")
assert "LOOK       crash: signal 11 (memory)" in oldest

assert "flight     no numbers from the flight controller's OSD" in newest
with_data = read(report(1, {f"{GAME}.log": flown})).stdout
assert "flight     pitch, roll, heading from the flight controller's OSD, " in with_data, with_data
assert "ms late; the tracker sees " in with_data and "of a tilt" in with_data

# what deserves a look
bad = good.replace(" 0 dropped, 0 faults", " 3 dropped, 2 errors").replace("gaps 0, faults 0", "gaps 7, errors 1")
bad = bad.replace("spawn:", "") + "battery 47.5 C\nscreen: 60.0 pictures a second, the goggles' UI at place 1\n"
seen = read(report(2, {f"{GAME}.log": bad}, last_crash="2026-12-31 ui", ram=False, armed=False)).stdout
for line in (
    "pictures dropped by the plane: 3",
    "faults of the plane: 2",
    "gaps in the sound: 7",
    "faults of the sound: 1",
    "no monster appeared",
    "wanted the same place",
    "the battery got 48 C warm",
    "the goggles' UI crashed: 2026-12-31 ui",
    "installed), start at power-on off",
):
    assert line in seen, (line, seen)

assert "not made with the game's own web page" in read(report(2, {"tinkerglass.log": "x"})).stdout
assert good.splitlines()[0] in read(report(1, logs), "--log").stdout
for wrong in ("no json", "[]", '{"report": 3, "logs": {}}'):
    assert read(wrong).returncode == 1
print("read_report: both formats, runs, crash and findings ok")
