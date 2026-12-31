#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Stands in for tinkerglass's core.display in run.sh: when a program holds run/display/gui_hide, it
answers and the display's list says that the UI is at place 2.
Usage: fake_core_display.py <run root> <list of planes>"""

import fcntl
import pathlib
import sys
import time

display, planes = pathlib.Path(sys.argv[1]) / "display", pathlib.Path(sys.argv[2])
request, answer = display / "gui_hide", display / "gui_hidden"


def held() -> bool:
    try:
        with request.open("rb") as f:
            try:
                fcntl.flock(f, fcntl.LOCK_SH | fcntl.LOCK_NB)
            except OSError:
                return True
            request.unlink()
    except FileNotFoundError:
        pass
    return False


was = False
while True:
    time.sleep(0.02)
    now = held()
    if now == was:
        continue
    was = now
    new = planes.with_suffix(".new")
    new.write_text(planes.read_text(encoding="utf-8").replace("order: 1,", "order: 2,"), encoding="utf-8")
    new.rename(planes)
    if now:
        answer.write_text("alpha=255\n", encoding="utf-8")
    else:
        answer.unlink(missing_ok=True)
