#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# shellcheck disable=SC2046,SC2086  # lists of files are meant to be split
# Long run: plays for a while and looks every ten seconds whether memory, open files, threads and
# the log stay small. With plane, music, recording and pitch and roll from the OSD, as on goggles. Not
# part of run.sh: it takes as long as you say.
# Usage: TG=<tinkerglass checkout> test/soak.sh [minutes, default 30]
set -eu
TG=$(cd "${TG:?set TG to a tinkerglass checkout}" && pwd)
M=$(cd "$(dirname "$0")/.." && pwd)
MINUTES=${1:-30}
B=$(mktemp -d)
APP=
CAMERA=
PILOT=
trap 'kill $APP $CAMERA $PILOT 2>/dev/null || true; rm -rf "$B"' EXIT
cd "$B"
CC=${CC:-cc}
$CC -std=gnu11 -O2 -I "$M/src" -I "$M/test" -I "$TG/device/sdk" \
    $(python3 -c 'import json, sys
print(*(sys.argv[1] + "/" + s for s in json.load(open(sys.argv[1] + "/mod.json"))["build"]["bins"]["fpv_invaders"]["src"]
        if s not in ("src/drone.c", "src/mdc.c")))' "$M") \
    "$M/test/fake_drone.c" "$M/test/fake_props.c" -lm -lpthread -ldl -o app
mkdir -p hal root/display run data sd/DCIM/100MEDIA
$CC -shared -fPIC "$M/test/fake_hal.c" -o hal/libduml_hal.so
printf 'VOP 0 - vop_lcdc0:\n\tplane 5 - gfx0:\n\t\tstatus   : user enabled, actually enabled, src: offline\n' > planes
printf '\t\tframe cnt: 7,\n\t\ttotal repeat: 9\n\t\tblending : pos: 0-0, order: 2, alpha: pixel, alg: 0\n' >> planes
python3 -c 'import wave; w = wave.open("data/music.wav", "wb"); w.setparams((1, 2, 22050, 0, "NONE", "")); w.writeframes(b"\0\x20" * 220500)'
(while sleep 0.5; do echo more >> sd/DCIM/100MEDIA/DJI_0001.MOV; done) & CAMERA=$!
export TG_RUN_ROOT=root TG_RUN_DIR=run TG_DATA_DIR=data FPV_TESTCARD_MS=300 FPV_RAM=/dev/shm FPV_DISPLAY=planes FPV_SDCARD=sd
mkdir ui
$CC -shared -fPIC "$M/test/fake_ui.c" -Wl,-soname,libapp_util.so -o ui/libapp_util.so
$CC -std=gnu11 -O2 -D_GNU_SOURCE -shared -fPIC -I "$M/src" -I "$TG/device/sdk" "$M/src/ui/osd_tap.c" "$M/src/ui/osd_grid.c" -ldl -o ui/osd_tap.so
$CC -std=gnu11 -O2 "$M/test/fake_glasses.c" ui/libapp_util.so -Wl,-rpath,"$B/ui" -lm -o fake_glasses
LD_PRELOAD="$B/ui/osd_tap.so" ./fake_glasses $((MINUTES * 60 + 60)) & PILOT=$!
export LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=display FPV_MEM=mem FPV_REGCFG=regcfg FPV_IOMEM=iomem
./app & APP=$!
top_rss=0; base_rss=0; top_fds=0; base_fds=0; top_threads=0; base_threads=0; top_log=0
look() {
    kill -0 "$APP" 2>/dev/null || { echo "FAIL soak: the program ended by itself"; tail -n 5 run/game.log; exit 1; }
    rss=$(awk '/^VmRSS/ { print $2 }' "/proc/$APP/status"); threads=$(awk '/^Threads/ { print $2 }' "/proc/$APP/status")
    fds=$(find "/proc/$APP/fd" -mindepth 1 | wc -l); log=$(wc -c < run/game.log)
    [ "$rss" -le "$top_rss" ] || top_rss=$rss
    [ "$fds" -le "$top_fds" ] || top_fds=$fds
    [ "$threads" -le "$top_threads" ] || top_threads=$threads
    [ "$log" -le "$top_log" ] || top_log=$log
}
i=0
while [ $i -lt $((MINUTES * 6)) ]; do
    sleep 10; i=$((i + 1)); look
    [ $i -ne 12 ] || { base_rss=$top_rss; base_fds=$top_fds; base_threads=$top_threads; } # two minutes in
    [ $((i % 30)) -ne 0 ] || echo "$((i / 6)) min: memory $rss kB, open files $fds, threads $threads, log $log bytes"
done
kills=$(sed -n 's/^Frames .*kills \([0-9]*\),.*/\1/p' run/game.log | tail -n 1)
./app; wait "$APP" || { echo "FAIL soak: exit code"; exit 1; }; APP=
echo "soak: $MINUTES min, ${kills:-0} kills since the last new game; memory $base_rss -> $top_rss kB, open files $base_fds -> $top_fds," \
     "threads $base_threads -> $top_threads, longest log $top_log bytes"
[ "$top_rss" -le $((base_rss + 8192)) ] || { echo "FAIL soak: memory grows"; exit 1; }
[ "$top_fds" -le $((base_fds + 3)) ] || { echo "FAIL soak: open files grow"; exit 1; }
[ "$top_threads" -le $((base_threads + 1)) ] || { echo "FAIL soak: threads grow"; exit 1; }
[ "$top_log" -le 330000 ] || { echo "FAIL soak: the log grows"; exit 1; }
grep -q "source: automatic, pictures from the display" run/game.log || { echo "FAIL soak: not from the display"; exit 1; }
grep -q "horizon: from the drone 1" run/game.log || { echo "FAIL soak: no pitch and roll"; exit 1; }
! grep -qiE "error|fail|refus|cannot" run/game.log || { grep -iE "error|fail|refus|cannot" run/game.log | head; exit 1; }
[ -s run/motion.log ] && [ "$(wc -c < run/motion.log)" -lt 400000 ] || { echo "FAIL soak: the movement"; exit 1; }
[ ! -e run/status ] && [ ! -e run/arhome.stopped ] && [ ! -e root/display/overlay ] || { echo "FAIL soak: files left behind"; exit 1; }
echo "soak: ok"
