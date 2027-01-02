#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Host test: tools/read_motion.py on a file that the program has written (argv 1) and on one of a drone that
swings to and fro (argv 2, test_motion.c), where it is known which rule has to win."""

import json
import pathlib
import re
import subprocess
import sys
import tempfile

TOOL = pathlib.Path(__file__).resolve().parent.parent / "tools" / "read_motion.py"
program, swinging = (pathlib.Path(p).read_text(encoding="utf-8") for p in sys.argv[1:3])


def read(content: str, *flags: str) -> subprocess.CompletedProcess[str]:
    with tempfile.TemporaryDirectory() as d:
        path = pathlib.Path(d) / "file"
        path.write_text(content, encoding="utf-8")
        return subprocess.run([sys.executable, TOOL, path, *flags], capture_output=True, text=True, check=False)


def off(out: str, rule: str) -> float:
    return float(re.search(rf"{rule} +([\d.]+)", out)[1])


got = read(program)
assert got.returncode == 0, got.stderr
assert re.search(r"\d+ pictures in \d+ s, followed \d+ %", got.stdout), got.stdout
assert "best here" in got.stdout, got.stdout

swing = read(swinging).stdout
assert "900 pictures in 30 s, followed 99 %" in swing and "from the display 0 %" in swing, swing
assert "mostly 4 ms on the screen when taken over, 6 ms to follow, 20 ms until handed over" in swing
# 8 px a picture at most, 34 ms ahead: about 50 px on the card without looking ahead, and less with every better rule
none, careful, last, trend = (
    off(swing, r) for r in ("no look-ahead", "as the mod does", "the last speed", "trend of the last five")
)
assert 30 < none < 40 and trend < last < careful < none, swing
assert off(read(swinging, "--screen", "40").stdout, "no look-ahead") > none

# the file says how large a pixel of the reduced picture is on the card
double = read(swinging.replace("scale 6.0000", "scale 12.0000")).stdout
assert abs(off(double, "no look-ahead") - 2 * none) < 0.2, double

# in a report, in both formats, and the run before too
name = "blunaa_fpv_invaders/motion"
for lines in (str, str.splitlines):
    logs = {f"{name}.log": lines(swinging), f"{name}.prev.log": lines(program)}
    out = read(json.dumps({"logs": logs})).stdout
    assert out.index("motion.prev.log") < out.index("motion.log") and swing.split("\n", 1)[1] in out + "\n"
for wrong in ("", "something else", json.dumps({"logs": {}})):
    bad = read(wrong)
    assert bad.returncode == 1 and bad.stderr.startswith("read_motion: "), bad.stderr
assert "too short" in read("\n".join(program.splitlines()[:12])).stdout
print("read_motion: file and report, rules compared, wrong files refused ok")
