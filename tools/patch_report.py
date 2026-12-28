#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Adds the logs of the game and its Lab variant to tinkerglass's support report ("Download report").
Usage: patch_report.py <tinkerglass>/host/core/src/report.ts. Fails if tinkerglass changed."""
import pathlib, sys

ANCHOR = '  for (const f of ["last_crash", "last_boot"]) {\n'
ADD = '''  for (const mod of ["blunaa_fpv_invaders/", "blunaa_fpv_invaders_lab/"]) for (const f of ["game.log", "game.prev.log"]) {
    const r = await dev.sh(`cat ${shq(devPath("run", mod + f))} 2>/dev/null`);
    if (r.code === 0 && r.out) logs[mod + f] = r.out;
  }
'''
p = pathlib.Path(sys.argv[1])
s = p.read_text(encoding="utf-8")
if ADD in s:
    sys.exit(0)
if s.count(ANCHOR) != 1:
    sys.exit("patch_report: anchor not found in " + str(p))
p.write_text(s.replace(ANCHOR, ADD + ANCHOR), encoding="utf-8")
