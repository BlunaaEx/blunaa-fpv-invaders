#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""A recorded sound file of run.sh: its form, the beep at the start and the constant music after it."""

import array
import math
import sys
import wave

path, level = sys.argv[1], int(sys.argv[2])
with wave.open(path) as w:
    assert (w.getnchannels(), w.getsampwidth(), w.getframerate()) == (1, 2, 48000), w.getparams()
    s = array.array("h", w.readframes(w.getnframes()))
    assert len(s) == w.getnframes() > 48000, f"{len(s)} samples"
beep = sum(x * math.sin(2 * math.pi * i / 48) for i, x in enumerate(s[:4800])) / 2400
assert abs(beep - 12000) < 300, f"beep {beep:.0f}"
# between the sounds only the music is heard
quiet = sum(x == level for x in s[4800:])
assert quiet > 24000, f"music on {quiet} samples only, expected level {level}"
print(f"sound file: {len(s) / 48000:.1f} s, beep and music ok")
