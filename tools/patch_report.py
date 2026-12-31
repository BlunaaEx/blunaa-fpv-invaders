#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Adds the game's logs to tinkerglass's support report ("Download report").
Usage: patch_report.py <tinkerglass>/host/core/src/report.ts. Fails if tinkerglass changed."""

import pathlib
import sys

ANCHOR = '  for (const f of ["last_crash", "last_boot"]) {\n'
ADD = """  for (const back of ["", ".prev", ".prev2", ".prev3", ".prev4", ".prev5"]) {
    const f = `blunaa_fpv_invaders/game${back}.log`;
    const r = await dev.sh(`cat ${shq(devPath("run", f))} 2>/dev/null`);
    if (r.code === 0 && r.out) logs[f] = r.out;
  }
"""


def main() -> None:
    report = pathlib.Path(sys.argv[1])
    source = report.read_text(encoding="utf-8")
    if ADD in source:
        return
    if source.count(ANCHOR) != 1:
        sys.exit(f"patch_report: anchor not found in {report}")
    report.write_text(source.replace(ANCHOR, ADD + ANCHOR), encoding="utf-8")


if __name__ == "__main__":
    main()
