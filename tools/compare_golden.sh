#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# Shows that src/ draws and plays exactly like an earlier commit (see test/golden.c).
# Usage: TG=<tinkerglass checkout> tools/compare_golden.sh <commit>
# CC and RUN can be set for a cross check, e.g. CC="aarch64-linux-gnu-gcc -static" RUN=qemu-aarch64
set -eu
ref=${1:?usage: compare_golden.sh <commit>}
TG=$(cd "${TG:?set TG to a tinkerglass checkout}" && pwd)
M=$(cd "$(dirname "$0")/.." && pwd)
B=$(mktemp -d)
CC=${CC:-cc}
mkdir "$B/old"
git -C "$M" archive "$ref" src | tar -x -C "$B/old"
build() {       # $1: source directory, $2: program
    s=
    for f in game horizon render draw_world draw_hud check gfx art pack_data; do [ -f "$1/$f.c" ] && s="$s $1/$f.c"; done
    $CC -std=gnu11 -O2 -I "$1" -I "$TG/device/sdk" "$M/test/golden.c" $s -lm -o "$2"
}
build "$B/old/src" "$B/before"
build "$M/src" "$B/after"
${RUN:-} "$B/before" > "$B/before.txt"
${RUN:-} "$B/after" > "$B/after.txt"
if diff "$B/before.txt" "$B/after.txt"; then
    tail -n 2 "$B/after.txt"
    echo "identical to $ref"
else
    echo "DIFFERS from $ref"
    exit 1
fi
