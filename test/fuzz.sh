#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# shellcheck disable=SC2046,SC2086
# Lets libFuzzer look for files that the game cannot stand (test_fuzz.c). TG = a tinkerglass checkout,
# FUZZ = seconds. Needs clang with its runtime (Ubuntu: clang and libclang-rt-dev). What it finds is
# kept in a file named crash-...; run t_fuzz with it to see it again.
set -eu
TG=$(cd "${TG:?set TG to a tinkerglass checkout}" && pwd)
M=$(cd "$(dirname "$0")/.." && pwd)
B=$(mktemp -d)
srcs() { for s in "$@"; do printf '%s/src/%s.c ' "$M" "$s"; done; }
cd "$B"
clang -std=gnu11 -g -O1 -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined -DLIBFUZZER \
    -Wno-unused-parameter -I "$M/src" -I "$M/test" -I "$TG/device/sdk" "$M/test/test_fuzz.c" \
    $(srcs report settings best game mixer record dvr render draw_world draw_hud gfx art pack_data) \
    -lm -lpthread -o t_fuzz
cc -std=gnu11 -O1 -Wno-unused-parameter -DSEEDS -I "$M/src" -I "$M/test" -I "$TG/device/sdk" \
    "$M/test/test_fuzz.c" $(srcs report settings best game mixer record dvr render draw_world draw_hud gfx art pack_data) \
    -lm -lpthread -o seeds
mkdir corpus
./seeds corpus
echo "in $B"
./t_fuzz -max_total_time="${FUZZ:-60}" -max_len=4096 -print_final_stats=1 corpus 2> fuzz.log ||
    { tail -40 fuzz.log; exit 1; }
grep -E "^stat::number_of|^#.*DONE" fuzz.log
