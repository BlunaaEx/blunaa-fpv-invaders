#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Has tinkerglass's build keep the program as it was before its symbols were removed, in
out/fpv_invaders.symbols: with it the places in a crash log can be looked up (docs/ARCHITECTURE.md).
Usage: patch_build.py <tinkerglass>/host/cli/src/build.ts. Fails if tinkerglass changed."""

import pathlib
import sys

ANCHOR = "        await exec(tc.strip, ["
ADD = '        if (basename(relOut) === "fpv_invaders") copyFileSync(dst, join(out, "fpv_invaders.symbols"));\n'


def main() -> None:
    build = pathlib.Path(sys.argv[1])
    source = build.read_text(encoding="utf-8")
    if ADD in source:
        return
    if source.count(ANCHOR) != 1 or "copyFileSync" not in source:
        sys.exit(f"patch_build: anchor not found in {build}")
    build.write_text(source.replace(ANCHOR, ADD + ANCHOR), encoding="utf-8")


if __name__ == "__main__":
    main()
