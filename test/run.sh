#!/bin/sh
# Host tests (Linux, gcc or clang). TG = a tinkerglass checkout. Nothing here touches goggles.
# Needs: python3. With node and TG's packages installed, mod.json is
# also checked by tinkerglass's validator. COVERAGE=1 prints line coverage (gcc).
set -eu
TG=$(cd "${TG:?set TG to a tinkerglass checkout}" && pwd)
M=$(cd "$(dirname "$0")/.." && pwd)
B=$(mktemp -d)
CC=${CC:-cc}
F="-std=gnu11 -g -Wall -Wextra -Wno-unused-parameter -Werror -fsanitize=address,undefined -fno-sanitize-recover -I $M/src -I $M/test -I $TG/device/sdk"
if [ "${COVERAGE:-}" = 1 ]; then F="$F -O0 --coverage"; else F="$F -O2"; fi
APP_PID=
trap '[ -z "$APP_PID" ] || kill "$APP_PID" 2>/dev/null || true' EXIT
cd "$B"
mkdir obj
obj() { $CC $F -c "$1" -o "obj/$2.o"; }
RENDER="render draw_world draw_hud gfx art pack_data"
APP="main host camera frame overlay game $RENDER sound track"
for s in $APP; do obj "$M/src/$s.c" "$s"; done
objs() { for s in "$@"; do printf 'obj/%s.o ' "$s"; done; }
srcs() { for s in "$@"; do printf '%s/src/%s.c ' "$M" "$s"; done; }

echo "== game"
obj "$M/test/test_game.c" test_game
$CC $F obj/test_game.o $(objs game $RENDER) -lm -o t_game && ./t_game

echo "== sighting to world"
obj "$M/test/test_frame.c" test_frame
$CC $F obj/test_frame.o $(objs frame game track) -lm -o t_frame && ./t_frame

echo "== switch-off"
obj "$M/test/test_host.c" test_host
$CC $F obj/test_host.o $(objs host) -o t_host && ./t_host

echo "== camera thread"
obj "$M/test/test_camera.c" test_camera
$CC $F obj/test_camera.o $(objs camera track) -lm -lpthread -o t_camera && ./t_camera

echo "== overlay file"
obj "$M/test/test_overlay.c" test_overlay
$CC $F obj/test_overlay.o obj/overlay.o -o t_overlay && ./t_overlay

echo "== drawing"
obj "$M/test/test_gfx.c" test_gfx
$CC $F obj/test_gfx.o obj/gfx.o obj/art.o obj/pack_data.o -lm -o t_gfx && ./t_gfx

echo "== sound"
obj "$M/test/test_sound.c" test_sound
$CC $F obj/test_sound.o obj/pack_data.o -lm -lpthread -o t_sound && ./t_sound

echo "== fast loops"
obj "$M/test/test_kern.c" test_kern
$CC $F obj/test_kern.o -o t_kern && ./t_kern

echo "== Lab: own plane"
obj "$M/test/test_plane.c" test_plane
$CC $F obj/test_plane.o -lpthread -o t_plane && ./t_plane

echo "== Lab: switches"
obj "$M/test/test_lab.c" test_lab
obj "$M/src/lab.c" lab_alone
$CC $F obj/test_lab.o obj/lab_alone.o $(objs game $RENDER) -lm -lpthread -o t_lab && ./t_lab

echo "== settings and prediction"
obj "$M/test/test_small.c" test_small
$CC $F obj/test_small.o -lm -o t_small && ./t_small

echo "== camera motion"
obj "$M/test/test_track.c" test_track
$CC $F obj/test_track.o obj/track.o -lm -o t_track && ./t_track

echo "== camera source"
obj "$M/test/test_drone.c" test_drone
$CC $F obj/test_drone.o -lpthread -o t_drone && ./t_drone

echo "== DJI library loading"
mkdir full partial empty
syms="mdc_connect mdc_service_disconnect mdc_service_get_channel mdc_service_create_receiver mdc_receiver_release
      mdc_buffer_get_dusssb mdc_buffer_get_dussfb duss_hal_mem_map duss_hal_mem_unmap"
for s in $syms; do echo "int $s(void) { return 0; }"; done > all.c
grep -v duss_hal_mem_unmap all.c > some.c
: > none.c
for l in libmdcbuffer libmdcclient libduml_hal; do
    if [ $l = libmdcbuffer ]; then a=all.c; p=some.c; else a=none.c; p=none.c; fi
    $CC -shared -fPIC "$a" -o "full/$l.so"
    $CC -shared -fPIC "$p" -o "partial/$l.so"
done
obj "$M/test/test_mdc.c" test_mdc
$CC $F obj/test_mdc.o -ldl -o t_mdc && ./t_mdc "$B/full" "$B/partial" "$B/empty"

echo "== program"
obj "$M/test/fake_drone.c" fake_drone
$CC $F $(objs $APP) obj/fake_drone.o -lm -lpthread -o app
$CC $F "$M/test/check_overlay.c" -o check_overlay

# the two threads under the thread sanitizer
TSAN_F="-std=gnu11 -g -O1 -fsanitize=thread -I $M/src -I $M/test -I $TG/device/sdk"
$CC $TSAN_F $(srcs $APP) "$M"/test/fake_drone.c -lm -lpthread -o app_tsan

fail() { echo "FAIL program: $*"; cat run/game.log 2>/dev/null || true; exit 1; }
n=0
fresh() { n=$((n + 1)); mkdir -p "$B/s$n/root/display" "$B/s$n/run"; cd "$B/s$n"; }
start() { FAKE_DRONE=$1 "$B/app" & APP_PID=$!; }
await() { i=0; until eval "$1"; do i=$((i + 1)); [ $i -lt 150 ] || fail "timeout: $1"; sleep 0.1; done; }
stop() { "$B/app"; wait "$APP_PID" || fail "exit code after switch-off"; APP_PID=
         [ ! -e root/display/overlay ] && [ ! -e run/status ] || fail "left files behind"; }
export FPV_TESTCARD_MS=300
export TG_RUN_ROOT=root TG_RUN_DIR=run      # relative to the scenario directory

fresh; start ""
await 'test -s root/display/overlay && grep -q tone=green run/status'
await 'grep -q ", card 1440x1080" run/game.log'     # drawing the art takes a while on a slow machine
sleep 0.5; "$B/check_overlay" root/display/overlay 1440
stop; echo "program: start, overlay, switch-off ok"

start ""                                            # same directory: the log before is kept
await 'test -s run/game.prev.log && grep -q tone=green run/status'
grep -q ", card 1440x1080" run/game.prev.log || fail "previous log lost"
stop; echo "program: the previous log is kept ok"

fresh; FPV_TESTCARD_MS=3000
mkdir snd; : > snd/pcmC1D0p; echo " 1 [Headset ]: USB-Audio" > cards
export FPV_SND_CARDS=cards FPV_SND_DIR=snd; start ""
await 'test -s root/display/overlay && grep -q "test card 640x360" run/game.log'
await '"$B/check_overlay" root/display/overlay testcard 2>/dev/null'      # drawn once the art is ready
await 'grep -q ", card 1440x1080" run/game.log'
sleep 0.5; "$B/check_overlay" root/display/overlay 1440
await 'grep -q "value=Running" run/status && grep -q "detail=Frames " run/status'
grep -q "picture 720x540, brightness 110" run/game.log || fail "heartbeat line"
await 'grep -q "audio:.*USB-Audio.*nodes: pcmC1D0p" run/game.log'
unset FPV_SND_CARDS FPV_SND_DIR
stop; FPV_TESTCARD_MS=300; echo "program: test card first, then the game, counters reported ok"

fresh; start pan
await 'test -s root/display/overlay'
await 'grep -q "aliens [1-9]" run/status'
"$B/check_overlay" root/display/overlay 1440 tracked
grep -q "tracked [1-9]" run/status || fail "nothing tracked"
grep -q "ms per frame" run/game.log || fail "no timing"
stop; echo "program: moving picture is followed, aliens appear ok"

fresh; start resize
await 'test -s root/display/overlay && grep -q "frame 960x540, card 1920x1080" run/game.log'
sleep 0.5; "$B/check_overlay" root/display/overlay 1920
stop; echo "program: change of video size ok"

fresh; start silent
await 'test -e root/display/overlay'
await 'test ! -e root/display/overlay'
grep -q tone=green run/status || fail "status after video loss"
stop; echo "program: video lost, picture taken down ok"

fresh; start novideo
await 'grep -q "value=No video" run/status 2>/dev/null'
stop; echo "program: no video reported ok"

fresh; start dies
await 'grep -q "value=Stopped" run/status 2>/dev/null'
# the card had been up; it must be gone at once, not only after the 8 s the message stays
grep -q "test card 640x360" run/game.log || fail "no card before the service died"
kill -0 "$APP_PID" && [ ! -e root/display/overlay ] || fail "picture left over the video"
rc=0; wait "$APP_PID" || rc=$?; APP_PID=
[ $rc = 1 ] && [ ! -e run/status ] && [ ! -e root/display/overlay ] || fail "dead service: rc=$rc"
echo "program: media service died ok"

fresh; printf 'threads=0\npredict=0\nmemory=0\nsmall_gun=1\nlens=3\n' > conf; TG_CONFIG_FILE=conf; export TG_CONFIG_FILE; start pan
await 'grep -q "aliens [1-9]" run/status'
grep -q "switches: predict 0, memory 0, threads 0, small gun 1, lens 3 %" run/game.log || fail "switches"
grep -q "views 1, recognised 0" run/game.log || fail "memory switch"
await 'grep -q "settings: predict 0, display delay 10 ms, soft correction 1, coarse large monsters 0" run/game.log'
unset TG_CONFIG_FILE
stop; echo "program: all switches off, one thread ok"

fresh; FPV_TESTCARD_MS=300
FAKE_DRONE=pan TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan" & APP_PID=$!
await 'grep -q "aliens [1-9]" run/status'
grep -q "threads 1" run/game.log || fail "not threaded"
TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan"; wait "$APP_PID" || fail "thread sanitizer"; APP_PID=
! grep -q "ThreadSanitizer" run/game.log || fail "thread sanitizer report"
echo "program: two threads, no data race reported ok"

# the Lab variant, with a stand-in for the display library and Android's properties
mkdir -p "$B/hal"
$CC -shared -fPIC "$M/test/fake_hal.c" -o "$B/hal/libduml_hal.so"
$CC $F -DFPV_LAB=1 $(srcs $APP lab plane) "$M"/test/fake_drone.c "$M"/test/fake_props.c -lm -lpthread -ldl -o "$B/app_lab"
fresh; printf 'late=1\nplane=1\ntag=1\n' > conf
TG_CONFIG_FILE=conf LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=pan "$B/app_lab" & APP_PID=$!
await 'grep -q "plane: GFX1 taken, dji_arhome stopped" run/game.log'
await 'grep -q "lab: late 1 .*plane 1, open 1 (in all: [1-9]" run/game.log'
[ -e run/arhome.stopped ] || fail "no marker while arhome is stopped"
LD_LIBRARY_PATH="$B/hal" "$B/app_lab"; wait "$APP_PID" || fail "Lab: exit code after switch-off"; APP_PID=
[ ! -e run/arhome.stopped ] || fail "arhome left stopped"
echo "program: Lab variant takes the plane, shows the monster, gives everything back ok"

# the follower on the camera thread and the main thread share the plane: no data race
$CC $TSAN_F -DFPV_LAB=1 $(srcs $APP lab plane) "$M"/test/fake_drone.c "$M"/test/fake_props.c -lm -lpthread -ldl -o "$B/app_lab_tsan"
fresh; printf 'late=1\nplane=1\ntag=1\n' > conf
TG_CONFIG_FILE=conf LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=pan TSAN_OPTIONS=halt_on_error=1 "$B/app_lab_tsan" & APP_PID=$!
await 'grep -q "lab: late 1 .*plane 1, open 1 (in all: [1-9]" run/game.log'
LD_LIBRARY_PATH="$B/hal" TSAN_OPTIONS=halt_on_error=1 "$B/app_lab_tsan"; wait "$APP_PID" || fail "Lab: thread sanitizer"; APP_PID=
! grep -q "ThreadSanitizer" run/game.log || fail "Lab: thread sanitizer report"
echo "program: Lab with two threads, no data race reported ok"

# music: a file beside the log is named in it
fresh; python3 -c 'import wave; w = wave.open("run/music.wav", "wb"); w.setparams((2, 2, 22050, 0, "NONE", "")); w.writeframes(bytes(88200))'
start ""
await 'grep -q "sound: music run/music.wav, 22050 Hz, 2 channels, 1 s" run/game.log'
await 'grep -q "assets: 18 monsters, 13 weapons" run/game.log'
await 'grep -q "drawing per frame: monsters" run/game.log && grep -q "machine: memory [1-9]" run/game.log'
grep -q "spawn: ZOMBIE" run/game.log || await 'grep -q "spawn: ZOMBIE" run/game.log'
stop; echo "program: music found, assets, drawing times and monsters logged ok"

fresh; : > root/display/overlay.lock
echo "another program's card" > root/display/overlay
flock root/display/overlay.lock sleep 6 & HOLDER=$!
sleep 0.3; start ""
await 'grep -q "overlay in use" run/status 2>/dev/null'
"$B/app"; wait "$APP_PID" || fail "exit code after switch-off"; APP_PID=
[ -s root/display/overlay ] || fail "removed another program's card"
kill $HOLDER 2>/dev/null || true; echo "program: overlay already in use reported, other card left alone ok"

cd "$B"
if command -v aarch64-linux-gnu-gcc >/dev/null && command -v qemu-aarch64 >/dev/null; then
    echo "== ARM (NEON) under qemu"
    A="aarch64-linux-gnu-gcc -O3 -std=gnu11 -static -Wall -Wextra -Wno-unused-parameter -Werror -I $M/src -I $M/test -I $TG/device/sdk"
    $A "$M/test/test_kern.c" -o a_kern && qemu-aarch64 ./a_kern
    $A "$M/test/test_track.c" "$M/src/track.c" -lm -o a_track && qemu-aarch64 ./a_track
    $A "$M/test/test_game.c" $(srcs game $RENDER) -lm -o a_game && qemu-aarch64 ./a_game
    $A "$M/test/test_frame.c" $(srcs frame game track) -lm -o a_frame && qemu-aarch64 ./a_frame
else
    echo "ARM (NEON) tests SKIPPED (no aarch64-linux-gnu-gcc and qemu-aarch64)"
fi

echo "== manifest"
python3 "$M/test/test_manifest.py"
if command -v node >/dev/null && [ -d "$TG/node_modules" ]; then
    (cd "$TG" && node --import tsx "$M/test/test_manifest.mts" "$TG" "$M")
    T="$TG/host/core/src/report.blunaa_test.ts"      # a copy beside the original, for its imports
    cp "$TG/host/core/src/report.ts" "$T"
    python3 "$M/tools/patch_report.py" "$T"
    rc=0; (cd "$TG" && node --import tsx "$M/test/test_report.mts" "$T") || rc=$?
    rm -f "$T"
    [ $rc = 0 ] || exit 1
else
    echo "manifest: tinkerglass validator and report test SKIPPED (no node or no packages in TG)"
fi

if [ "${COVERAGE:-}" = 1 ]; then
    echo "== line coverage"
    for s in main:main host:host camera:camera frame:frame overlay:overlay game:game render:render draw_world:draw_world draw_hud:draw_hud gfx:gfx art:art sound:test_sound track:track; do gcov -n -o obj "obj/${s%:*}.gcda" 2>/dev/null | grep -A1 "src/${s#*:}.c'" || true; done
    for s in drone:test_drone mdc:test_mdc; do gcov -n -o obj "obj/${s#*:}.gcda" 2>/dev/null | grep -A1 "src/${s%:*}.c'" || true; done
fi
echo "ALL TESTS PASSED"
