#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Adds the game's logs, and how the picture moved (motion.h), to tinkerglass's support report ("Download report").
Usage: patch_report.py <tinkerglass>/host/core/src/report.ts. Knows the report of tinkerglass 0.4.0
(format 1) and that of its main branch since December 2026 (format 2); fails if it is another one."""

import json
import pathlib
import sys

NAMES = [f"game{back}" for back in ("", ".prev", ".prev2", ".prev3", ".prev4", ".prev5")] + ["motion", "motion.prev"]
LOGS = json.dumps(NAMES)
# what goes in, and the only line of tinkerglass that it goes in front of
KNOWN = {
    1: (
        f"""  for (const name of {LOGS}) {{
    const f = `blunaa_fpv_invaders/${{name}}.log`;
    const r = await dev.sh(`cat ${{shq(devPath("run", f))}} 2>/dev/null`);
    if (r.code === 0 && r.out) logs[f] = r.out;
  }}
""",
        '  for (const f of ["last_crash", "last_boot"]) {\n',
    ),
    2: (
        f"""    ...{LOGS}.map((name) => devPath("run", `blunaa_fpv_invaders/${{name}}.log`)),
""",
        '    ...["last_crash", "last_boot"].map((f) => devPath("state", f)),\n',
    ),
}


def patched(source: str) -> str | None:
    for added, anchor in KNOWN.values():
        if added in source:
            return source
        if source.count(anchor) == 1:
            return source.replace(anchor, added + anchor)
    return None


def main() -> None:
    report = pathlib.Path(sys.argv[1])
    source = patched(report.read_text(encoding="utf-8"))
    if source is None:
        sys.exit(f"patch_report: anchor not found in {report}")
    report.write_text(source, encoding="utf-8")


if __name__ == "__main__":
    main()
