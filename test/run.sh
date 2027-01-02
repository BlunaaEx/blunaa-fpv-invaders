#!/bin/sh
# SPDX-License-Identifier: AGPL-3.0-or-later
# shellcheck disable=SC2046,SC2086  # lists of files and flags are meant to be split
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
HELPER=
trap 'for p in $APP_PID $HELPER; do kill "$p" 2>/dev/null || true; done' EXIT
cd "$B"
mkdir obj
obj() { $CC $F -c "$1" -o "obj/$2.o"; }
# builds test/test_NAME.c with the given objects and libraries and runs it. One command per line:
# in "build && run", set -e would let a failed build pass.
check() {
    name=$1; shift
    obj "$M/test/test_$name.c" "test_$name"
    $CC $F "obj/test_$name.o" "$@" -o "t_$name"
    "./t_$name"
}
RENDER="render draw_world draw_hud check gfx art pack_data"
SOUND="sound mixer record dvr"
WORLD="game horizon"
FRAME="frame $WORLD ground light"
APP="main host settings best report camera source panel core motion $FRAME anchor plane layers overlay tilt trigger $RENDER $SOUND track"
for s in $APP; do obj "$M/src/$s.c" "$s"; done
obj "$M/src/ui/osd_grid.c" osd_grid
objs() { for s in "$@"; do printf 'obj/%s.o ' "$s"; done; }
srcs() { for s in "$@"; do printf '%s/src/%s.c ' "$M" "$s"; done; }

echo "== game"
check game $(objs $WORLD $RENDER) -lm

echo "== flashing"
# without the sanitizers: it draws thousands of pictures
$CC -std=gnu11 -O2 -Wall -Wextra -Werror -I "$M/src" -I "$M/test" -I "$TG/device/sdk" "$M/test/test_flash.c" $(srcs $WORLD $RENDER) -lm -o t_flash
./t_flash

echo "== what is heard"
check events $(objs $WORLD) -lm

echo "== sighting to world"
check frame $(objs $FRAME track) -lm

echo "== ground and light"
check ground $(objs ground light) -lm

echo "== flight"
# filmed gardens through the real tracker: without the sanitizers, or it takes minutes
$CC -std=gnu11 -O2 -Wall -Wextra -Wno-unused-parameter -Werror -I "$M/src" -I "$M/test" -I "$TG/device/sdk" "$M/test/test_flight.c" $(srcs $FRAME track) -lm -o t_flight
./t_flight

echo "== the part inside the goggles' UI"
mkdir ui
$CC -shared -fPIC "$M/test/fake_ui.c" -Wl,-soname,libapp_util.so -o ui/libapp_util.so
obj "$M/test/test_tap.c" test_tap
$CC $F obj/test_tap.o obj/osd_grid.o obj/tilt.o ui/libapp_util.so -Wl,-rpath,"$B/ui" -lm -lpthread -ldl -o t_tap
./t_tap
# as on the goggles: a library loaded before the one with DJI's function
$CC -std=gnu11 -O2 -Wall -Wextra -Wno-unused-parameter -Werror -fvisibility=hidden -D_GNU_SOURCE -shared -fPIC -I "$M/src" -I "$TG/device/sdk" "$M/src/ui/osd_tap.c" "$M/src/ui/osd_grid.c" -ldl -o ui/osd_tap.so
$CC -std=gnu11 -O2 -Wall -Wextra -Werror "$M/test/fake_glasses.c" ui/libapp_util.so -Wl,-rpath,"$B/ui" -lm -o fake_glasses
LD_PRELOAD="$B/ui/osd_tap.so" ./fake_glasses 1

echo "== the radio's switches"
check trigger obj/trigger.o

echo "== the list of flight data"
check check obj/check.o

echo "== switch-off"
check host $(objs host) -lpthread

echo "== camera thread"
check camera $(objs camera track core) -lm -lpthread

echo "== the display's picture"
check panel obj/panel.o

echo "== where the pictures come from"
check source -lpthread
mkdir tsan_source
$CC -std=gnu11 -g -O1 -fsanitize=thread -I "$M/src" -I "$M/test" -I "$TG/device/sdk" "$M/test/test_source.c" -lpthread -o tsan_source/t
TSAN_OPTIONS=halt_on_error=1 tsan_source/t

echo "== the processor"
check core obj/core.o -lpthread

echo "== how the picture moved"
check motion obj/motion.o -lm

echo "== overlay file"
check overlay obj/overlay.o

echo "== drawing"
check gfx obj/gfx.o obj/art.o obj/pack_data.o -lm

echo "== sound"
check mixer obj/pack_data.o -lm
check sound $(objs mixer pack_data) -lm -lpthread

echo "== sound recording"
check record $(objs mixer pack_data) -lm -lpthread

echo "== sound threads"
# the player thread, the recording thread and the game share their state
TSAN_F="-std=gnu11 -g -O1 -fsanitize=thread -I $M/src -I $M/test -I $TG/device/sdk"
for t in sound record; do
    mkdir "tsan_$t"
    $CC $TSAN_F "$M/test/test_$t.c" $(srcs mixer pack_data) -lm -lpthread -o "tsan_$t/t"
    (cd "tsan_$t" && TSAN_OPTIONS=halt_on_error=1 ./t)
done

echo "== fast loops"
check kern

echo "== the UI's layer"
check layers -lpthread

echo "== own plane"
check plane -lpthread

echo "== late correction and own plane"
check anchor $(objs anchor $WORLD $RENDER) -lm -lpthread

echo "== damaged files"
check fuzz $(objs report settings best trigger core panel $WORLD tilt mixer record dvr $RENDER osd_grid) -lm -lpthread

echo "== log"
check report $(objs report settings trigger $WORLD layers $SOUND $RENDER) -lm -lpthread

echo "== settings and prediction"
check small obj/settings.o -lm

echo "== highest scores"
check best obj/best.o

echo "== camera motion"
check track obj/track.o -lm

echo "== camera source"
check drone -lpthread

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
$CC $F obj/test_mdc.o -ldl -o t_mdc
./t_mdc "$B/full" "$B/partial" "$B/empty"

echo "== program"
# camera, display library and Android's properties are stand-ins; without the library ($B/hal) the
# plane is not to be had and the monster is drawn on the card
obj "$M/test/fake_drone.c" fake_drone
obj "$M/test/fake_props.c" fake_props
$CC $F $(objs $APP fake_drone fake_props) -lm -lpthread -ldl -o app
mkdir hal
$CC -shared -fPIC "$M/test/fake_hal.c" -o hal/libduml_hal.so
$CC $F "$M/test/check_overlay.c" -o check_overlay

# the two threads under the thread sanitizer
$CC $TSAN_F $(srcs $APP) "$M/test/fake_drone.c" "$M/test/fake_props.c" -lm -lpthread -ldl -o app_tsan

fail() { echo "FAIL program: $*"; cat run/game.log 2>/dev/null || true; exit 1; }
n=0
fresh() { n=$((n + 1)); mkdir -p "$B/s$n/root/display" "$B/s$n/run"; cd "$B/s$n"; }
start() { FAKE_DRONE=$1 "$B/app" & APP_PID=$!; }
# until: a hit reddens the edges of the card for a moment, for one
await() { i=0; until eval "$1"; do i=$((i + 1)); [ $i -lt 150 ] || fail "timeout: $1"; sleep 0.1; done; }
stop() { "$B/app"; wait "$APP_PID" || fail "exit code after switch-off"; APP_PID=
         [ ! -e root/display/overlay ] && [ ! -L root/display/overlay ] && [ ! -e run/status ] || fail "left files behind"; }
export FPV_TESTCARD_MS=300
# With the usual setting a monster rarely lives for more than a few seconds in these pictures, which hardly move.
# What is looked at here are pictures with a monster in them and the first gun: so as it was before 4.1.0.
printf 'aim=Turning and height\n' > patient.conf
export TG_CONFIG_FILE="$B/patient.conf"
export TG_RUN_ROOT=root TG_RUN_DIR=run      # relative to the scenario directory
export FPV_RAM=none FPV_DISPLAY=planes      # the card in the run directory; planes: see planes()
# the display's memory and what the kernel says about it, as fake_drone.c makes them
panel_env() { export FPV_MEM=mem FPV_REGCFG=regcfg FPV_IOMEM=iomem; }
# the display's list: the places of the goggles' UI and of the layer our plane takes
planes() {
    printf 'VOP 0 - vop_lcdc0:\n\tplane 5 - gfx0:\n\t\tstatus   : user enabled, actually enabled, src: offline\n'
    printf '\t\tframe cnt: 7,\n\t\ttotal repeat: 9\n\t\tblending : pos: 0-0, order: %s, alpha: pixel, alg: 0\n' "$1"
    printf '\tplane 6 - gfx1:\n\t\tstatus   : user disabled, actually disabled, src: offline\n'
}

# tinkerglass marks a line with one of these words as an error or a warning: the regular lines of a
# run without trouble hold none of them
marked='(ground: |light: |tilt: |trigger: |horizon: |sound: card|recording: |game: weapon|anchor: |machine: |settings: |source: |core: |motion: ).*(error|fail|refus|cannot|warn|weak|stale|retry)'

fresh; start ""
await 'test -s root/display/overlay && grep -q tone=green run/status'
await 'grep -q ", card 1440x1080" run/game.log'     # drawing the art takes a while on a slow machine
sleep 0.5; await '"$B/check_overlay" root/display/overlay 1440 2>/dev/null'
stop; echo "program: start, overlay, switch-off ok"

start ""                                            # same directory: the log before is kept
await 'test -s run/game.prev.log && grep -q tone=green run/status'
grep -q ", card 1440x1080" run/game.prev.log || fail "previous log lost"
stop; echo "program: the previous log is kept ok"

# a run that went wrong stays in the report although several short ones follow
for i in 1 2 3 4 5; do
    echo "run $i" > run/game.log
    "$B/app" & APP_PID=$!
    await 'grep -q "FPV Invaders [0-9.]*, started 20..-..-..T..:..:..Z" run/game.log'
    stop
done
for i in 2 4; do grep -q "FPV Invaders" "run/game.prev$i.log" 2>/dev/null || grep -q "^run" "run/game.prev$i.log" || fail "log $i lost"; done
[ -s run/game.prev5.log ] && [ ! -e run/game.prev6.log ] || fail "number of logs kept"
echo "program: the logs of five earlier runs are kept ok"

fresh; FPV_TESTCARD_MS=3000
mkdir snd; : > snd/pcmC1D0p; echo " 1 [Headset ]: USB-Audio" > cards
export FPV_SND_CARDS=cards FPV_SND_DIR=snd; start ""
await 'test -s root/display/overlay && grep -q "test card 640x360" run/game.log'
await '"$B/check_overlay" root/display/overlay testcard 2>/dev/null'      # drawn once the art is ready
await 'grep -q ", card 1440x1080" run/game.log'
sleep 0.5; await '"$B/check_overlay" root/display/overlay 1440 2>/dev/null'
await 'grep -q "value=Running" run/status && grep -q "detail=Kills 0, score 0" run/status'
grep -q "picture 720x540, brightness 110" run/game.log || fail "heartbeat line"
await 'grep -q "audio:.*USB-Audio.*nodes: pcmC1D0p" run/game.log'
unset FPV_SND_CARDS FPV_SND_DIR
stop; FPV_TESTCARD_MS=300; echo "program: test card first, then the game, counters reported ok"

fresh; start pan
await 'test -s root/display/overlay'
await 'grep -q "monsters [1-9]" run/game.log'
await '"$B/check_overlay" root/display/overlay 1440 tracked 2>/dev/null'
grep -q "tracked [1-9]" run/game.log || fail "nothing tracked"
grep -q "ms per frame" run/game.log || fail "no timing"
await 'grep -q "ground: used 1, looked for [1-9][0-9]* times, found [1-9]" run/game.log'
await 'grep -q "light: used 1, blue [1-9]" run/game.log' # while there is a monster to be lit
! grep -qE "$marked" run/game.log || fail "a regular log line reads as an error"
await 'grep -q "check: everything asked for 0; an OSD 0," run/game.log'
grep -q "tilt: used 1, OSD messages 0" run/game.log && grep -q "horizon: from the drone 0" run/game.log || fail "the horizon is not logged"
stop; echo "program: moving picture is followed, monsters appear ok"

# the flight controller's pitch and roll come through the part inside the goggles' UI, and stop
fresh; printf 'show_level=1\ncamera_angle=20\n' > conf; TG_CONFIG_FILE=conf; export TG_CONFIG_FILE; start pan
LD_PRELOAD="$B/ui/osd_tap.so" "$B/fake_glasses" 9 & HELPER=$!
await 'grep -q "tilt: used 1, OSD messages [1-9][0-9]*, readings [1-9][0-9]*, pitch 1, roll 1, heading 1" run/game.log'
await 'grep -q "horizon: from the drone 1" run/game.log && grep -q "horizon: pitch .* ms late" run/game.log'
wait $HELPER || fail "the UI did not get all of its messages"; HELPER=
await 'grep "horizon: from the drone" run/game.log | tail -n 1 | grep -q "drone 0"'
grep -q "check: everything asked for 1; an OSD 1, pitch and roll 1, heading 1" run/game.log || fail "the list of flight data"
! grep -qE "$marked" run/game.log || fail "tilt: a regular log line reads as an error"
cp run/game.log "$B/tilt.log"
grep -q "aim by turning only 1" run/game.log || fail "the usual way to aim"
TG_CONFIG_FILE="$B/patient.conf"
stop; echo "program: pitch and roll from the flight controller's OSD ok"

# the player shoots with a switch of his radio; without it in the OSD the game does it by itself
fresh; printf 'trigger=Radio switch\ntilt=0\n' > conf; TG_CONFIG_FILE=conf; export TG_CONFIG_FILE; start pan
await 'grep -q "trigger: by a switch 1, in the OSD 0" run/game.log'
LD_PRELOAD="$B/ui/osd_tap.so" "$B/fake_glasses" 14 switches & HELPER=$!
await 'grep -q "trigger: by a switch 1, in the OSD 1, weapon by a switch 1; pulled [1-9]" run/game.log'
await 'grep -qE "trigger: .*weapon changed [1-9]" run/game.log && grep -q "weapon: SHOTGUN -> DOUBLE SHOTGUN" run/game.log'
grep -q "tilt: used 0" run/game.log || fail "the tilt switch"
wait $HELPER || fail "the UI did not get all of its messages"; HELPER=
grep -q "check: everything asked for [01]; .*switches [01]" run/game.log || fail "the list with switches"
TG_CONFIG_FILE="$B/patient.conf"
stop; echo "program: shooting with a switch of the radio ok"

# the pictures are on the display earlier than the media service has them: after measuring the game takes
# them from there; how the picture moved is written at the end
fresh; panel_env; start display
await 'test -s run/game.log && grep -q "source: the service hands a picture over [1-9][0-9.]* ms after the display begins to show it" run/game.log'
await 'grep -q "source: pictures from the display: it has them earlier" run/game.log'
await 'grep -q "source: automatic, pictures from the display, .*(40 found on both), changed 1 times" run/game.log'
await 'grep -q "core: .*following worked [0-9.]* ms and waited" run/game.log || grep -q "core: .*not told by the kernel" run/game.log'
await '"$B/check_overlay" root/display/overlay 1440 tracked 2>/dev/null'
! grep -qE "$marked" run/game.log || fail "display: a regular log line reads as an error"
cp run/game.log "$B/display.log"
stop
grep -q "motion: [1-9][0-9]* pictures written to run/motion.log" run/game.log || fail "movement not written"
head -n 1 run/motion.log | grep -q "^motion 2, FPV Invaders" || fail "movement file"
sed -n 2p run/motion.log | grep -q "^with card 1440 1080 scale [68].0000 camera 15 display [0-9]* difficulty 1 aim 0 " || fail "what the game worked with"
mv run/motion.log "$B/motion.log"
unset FPV_MEM FPV_REGCFG FPV_IOMEM
echo "program: pictures from the display once it is known to be earlier ok"

# earlier in the media service: it stays with that, and knows by how much
fresh; panel_env; export FAKE_LATE=1; start display
await 'test -s run/game.log && grep -q "source: the service hands" run/game.log'
await 'grep -q "source: automatic, pictures from the service, .*changed 0 times" run/game.log'
stop; unset FPV_MEM FPV_REGCFG FPV_IOMEM FAKE_LATE
echo "program: pictures stay with the media service when that is not later ok"

# both ways and the measuring under the thread sanitizer
fresh; panel_env; FAKE_DRONE=display TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan" & APP_PID=$!
await 'test -s run/game.log && grep -q "source: the service hands\|source: which of the two" run/game.log'
await 'grep -q "source: automatic, pictures" run/game.log'
TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan"; wait "$APP_PID" || fail "display: thread sanitizer"; APP_PID=
! grep -q "ThreadSanitizer" run/game.log || fail "display: thread sanitizer report"
unset FPV_MEM FPV_REGCFG FPV_IOMEM
echo "program: measuring beside the other threads, no data race reported ok"

fresh; start resize
await 'test -s root/display/overlay && grep -q "frame 960x540, card 1920x1080" run/game.log'
sleep 0.5; await '"$B/check_overlay" root/display/overlay 1920 2>/dev/null'
stop; echo "program: change of video size ok"

fresh; start silent
await 'test -e root/display/overlay'
await 'test ! -e root/display/overlay'
grep -q tone=green run/status || fail "status after video loss"
stop; echo "program: video lost, picture taken down ok"

fresh; FPV_VIDEO_MS=0; export FPV_VIDEO_MS; start novideo
await 'grep -q "value=No video" run/status 2>/dev/null'
stop; unset FPV_VIDEO_MS; echo "program: no video reported ok"

# the drone is switched on later: a card says so, and the game starts by itself
fresh; start late
await 'grep -q "value=Waiting for video" run/status 2>/dev/null && test -s root/display/overlay'
await 'grep -q ", card 1440x1080" run/game.log && grep -q tone=green run/status'
stop
fresh; start novideo
await 'grep -q "value=Waiting for video" run/status 2>/dev/null'
stop; echo "program: waits for the video, can be switched off meanwhile ok"

# the card in memory
if RAM=$(mktemp -d /dev/shm/fpv_run_XXXXXX 2>/dev/null); then
    fresh; FPV_RAM=$RAM; start pan
    await 'grep -q "card: kept in memory" run/game.log && grep -q "monsters [1-9]" run/game.log'
    [ -L root/display/overlay ] && [ -s "$RAM/blunaa_fpv_invaders.card" ] || fail "the card is not in memory"
    await '"$B/check_overlay" root/display/overlay 1440 tracked 2>/dev/null'
    stop; FPV_RAM=none
    rmdir "$RAM" || fail "left the card in memory"
    echo "program: card in memory, removed at the end ok"
fi

fresh; start dies
await 'grep -q "value=Stopped" run/status 2>/dev/null'
# the card had been up; it must be gone at once, not only after the 8 s the message stays
grep -q "test card 640x360" run/game.log || fail "no card before the service died"
kill -0 "$APP_PID" && [ ! -e root/display/overlay ] || fail "picture left over the video"
rc=0; wait "$APP_PID" || rc=$?; APP_PID=
[ $rc = 1 ] && [ ! -e run/status ] && [ ! -e root/display/overlay ] || fail "dead service: rc=$rc"
echo "program: media service died ok"

fresh; printf 'threads=0\nfirst=0\nmotion=0\nfrom=Media service\npredict=0\nmemory=0\nlate=0\nplane=0\nsmall_gun=1\nlens=3\ncalm=true\ntilt=0\nground=0\nmatch_light=0\nwalking=0\naim=Turning and height\n' > conf; TG_CONFIG_FILE=conf; export TG_CONFIG_FILE; start pan
await 'grep -q "monsters [1-9]" run/game.log'
grep -q "switches: predict 0, memory 0, threads 0, late 0, plane 0, small gun 1, fewer flashes 1, lens 3 %" run/game.log || fail "switches"
grep -q "views 1, recognised 0" run/game.log || fail "memory switch"
grep -q "tilt: used 0" run/game.log && grep -q "ground: used 0" run/game.log && grep -q "light: used 0, .*walking 0" run/game.log || fail "tilt, ground, light, walking switches"
await 'grep -q "settings: predict 0, display delay 10 ms, soft correction 1, coarse large monsters 0, aim by turning only 0" run/game.log'
TG_CONFIG_FILE="$B/patient.conf"
stop; echo "program: all switches off, one thread ok"

# a crash leaves its reason in the log, and the next start works
fresh; start pan
await 'grep -q "monsters [1-9]" run/game.log'
kill -SEGV "$APP_PID"
rc=0; wait "$APP_PID" || rc=$?; APP_PID=
[ $rc = 139 ] || fail "crash: exit code $rc"
grep -q "crash: signal 11 (memory)" run/game.log && grep -q "crash: at " run/game.log || fail "crash not logged"
start pan
await 'grep -q "crash: signal 11" run/game.prev.log 2>/dev/null && grep -q "monsters [1-9]" run/game.log'
cp run/game.prev.log "$B/crash.log"
stop; echo "program: a crash is logged, the next start works ok"

fresh; FPV_TESTCARD_MS=300
FAKE_DRONE=pan TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan" & APP_PID=$!
await 'grep -q "monsters [1-9]" run/game.log'
grep -q "threads 1" run/game.log || fail "not threaded"
TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan"; wait "$APP_PID" || fail "thread sanitizer"; APP_PID=
! grep -q "ThreadSanitizer" run/game.log || fail "thread sanitizer report"
echo "program: two threads, no data race reported ok"

# the plane is there: taken, used, and everything given back at the end
fresh; planes 2 > planes
LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=pan "$B/app" & APP_PID=$!
await 'grep -q "plane: GFX1 taken, dji_arhome stopped" run/game.log'
await 'grep -q "anchor: late correction 1 .*plane 1, open 1 (in all: [1-9]" run/game.log'
grep -q "anchor: on the screen [0-9.]* ms after it was handed over (mean of [1-9]" run/game.log || fail "delay not measured"
[ -e run/arhome.stopped ] || fail "no marker while arhome is stopped"
LD_LIBRARY_PATH="$B/hal" "$B/app"; wait "$APP_PID" || fail "plane: exit code after switch-off"; APP_PID=
[ ! -e run/arhome.stopped ] || fail "arhome left stopped"
grep -q "plane: given back, dji_arhome started again" run/game.log || fail "giving back not logged"
! grep -qE "$marked" run/game.log || fail "plane: a regular log line reads as an error"
grep -q "screen: .*UI at place 2" run/game.log || grep -q "UI is above" run/game.log || fail "the UI's place is not logged"
cp run/game.log "$B/plane.log"
echo "program: takes the plane, shows the monster, gives everything back ok"

# 2026-12-31: the goggles' UI was where the plane went, and all of it was gone from the screen. Now
# core.display moves it; the plane comes after that
fresh; planes 1 > planes
python3 "$M/test/fake_core_display.py" root planes & HELPER=$!
LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=pan "$B/app" & APP_PID=$!
await 'grep -q "anchor: late correction 1 .*plane 1, open 1 (in all: [1-9]" run/game.log'
awk '/UI was at place 1 .*now at 2/ { moved = NR } /plane: GFX1 taken/ { taken = NR } END { exit !(moved && moved < taken) }' run/game.log ||
    fail "the UI has to be moved first"
# it gets there while the plane is up
planes 1 > planes.x; mv planes.x planes
await '[ "$(grep -c "UI was at place 1 .*now at 2" run/game.log)" = 2 ]'
kill $HELPER; wait $HELPER 2>/dev/null || true; HELPER=
# nobody moves it any more: the plane goes, the monster is on the card
planes 1 > planes.x; mv planes.x planes
await 'grep -q "plane: given back, the goggles. UI needs its place" run/game.log'
[ ! -e run/arhome.stopped ] || fail "arhome left stopped"
await 'grep -q "anchor: late correction 1 .*plane 1, open 0" run/game.log'
await '"$B/check_overlay" root/display/overlay 1440 tracked 2>/dev/null'
LD_LIBRARY_PATH="$B/hal" "$B/app"; wait "$APP_PID" || fail "UI in the way: exit code"; APP_PID=
echo "program: the goggles' UI stays in sight, whoever has its place ok"

# the media service dies while the monster is on the plane: the cause is logged and the picture is
# gone before the plane is given back
fresh; planes 2 > planes
LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=dies "$B/app" & APP_PID=$!
await 'grep -q "value=Stopped" run/status 2>/dev/null && grep -q "given back" run/game.log'
[ ! -e root/display/overlay ] || fail "picture left over the video"
awk '/Stopped: media service died/ { cause = NR } /plane: given back/ { back = NR } END { exit !(cause && cause < back) }' run/game.log ||
    fail "the cause has to be logged first"
rc=0; wait "$APP_PID" || rc=$?; APP_PID=
[ $rc = 1 ] || fail "dead service with the plane: rc=$rc"
echo "program: media service died with the plane in use ok"

# the follower on the camera thread and the main thread share the plane: no data race
fresh; planes 2 > planes
LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=pan TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan" & APP_PID=$!
await 'grep -q "anchor: late correction 1 .*plane 1, open 1 (in all: [1-9]" run/game.log'
LD_LIBRARY_PATH="$B/hal" TSAN_OPTIONS=halt_on_error=1 "$B/app_tsan"; wait "$APP_PID" || fail "plane: thread sanitizer"; APP_PID=
! grep -q "ThreadSanitizer" run/game.log || fail "plane: thread sanitizer report"
echo "program: plane with two threads, no data race reported ok"

# the goggles' battery is pulled in the middle of a game: what is left behind (all of it on flash)
# does not disturb, and the next start puts it right
fresh; planes 2 > planes
LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=pan "$B/app" & APP_PID=$!
await 'grep -q "anchor: late correction 1 .*plane 1, open 1 (in all: [1-9]" run/game.log'
kill -9 "$APP_PID"; wait "$APP_PID" 2>/dev/null || true; APP_PID=
[ -e run/arhome.stopped ] && [ -e run/status ] && [ -e root/display/overlay ] || fail "nothing left behind: nothing tested"
mv run/game.log first.log # or it would be taken for the next one's
LD_LIBRARY_PATH="$B/hal" FAKE_DRONE=pan "$B/app" & APP_PID=$!
await 'grep -q "anchor: late correction 1 .*plane 1, open 1 (in all: [1-9]" run/game.log'
awk '/dji_arhome started again/ { back = NR } /plane: GFX1 taken/ { taken = NR } END { exit !(back && back < taken) }' run/game.log ||
    fail "arhome not started again first"
LD_LIBRARY_PATH="$B/hal" "$B/app"; wait "$APP_PID" || fail "after a power cut: exit code"; APP_PID=
[ ! -e run/arhome.stopped ] && [ ! -e run/status ] && [ ! -e root/display/overlay ] || fail "left files behind"
echo "program: power cut in the middle of a game, next start ok"

# music: a file beside the log is named in it
fresh; mkdir data; echo "normal 500" > data/scores.txt; TG_DATA_DIR=data; export TG_DATA_DIR
python3 -c 'import wave; w = wave.open("data/music.wav", "wb"); w.setparams((2, 2, 22050, 0, "NONE", "")); w.writeframes(bytes(88200))'
start ""
await 'grep -q "sound: music data/music.wav, 22050 Hz, 2 channels, 1 s" run/game.log'
await 'grep -q "assets: 18 monsters, 13 weapons" run/game.log'
await 'grep -q "drawing per frame: monsters" run/game.log && grep -q "machine: memory [1-9]" run/game.log'
grep -q "spawn: ZOMBIE" run/game.log || await 'grep -q "spawn: ZOMBIE" run/game.log'
grep -q "best: easy 0, normal 500, hard 0" run/game.log || fail "highest scores not read"
unset TG_DATA_DIR
stop; echo "program: highest scores and music found, assets, drawing times and monsters logged ok"

# DJI's recorder films: the sound goes to the card, without a sound card and whatever the volume is
fresh; mkdir -p sd/DCIM/100MEDIA data; TG_DATA_DIR=data; export TG_DATA_DIR
echo old > sd/DCIM/100MEDIA/DJI_0004.MOV
python3 -c 'import wave; w = wave.open("data/music.wav", "wb"); w.setparams((1, 2, 44100, 0, "NONE", "")); w.writeframes(b"\0\x20" * 44100)'
printf 'volume=Off\n' > conf; TG_CONFIG_FILE=conf; export TG_CONFIG_FILE
FPV_SDCARD=sd; export FPV_SDCARD; start pan
await 'grep -q "recording: with the DVR, SD card 1; newest video 100MEDIA/DJI_0004.MOV.*growing 0" run/game.log'
[ ! -e sd/FPV_INVADERS ] || fail "recording without a video"
(while sleep 0.2; do echo more >> sd/DCIM/100MEDIA/DJI_0005.MOV; done) & CAMERA=$!
await 'grep -q "growing 1; sound files 1, now DJI_0005.wav, [2-9]" run/game.log'
kill $CAMERA; wait $CAMERA 2>/dev/null || true
await 'grep -q "recording: DJI_0005.wav: video ended, [0-9.]* s of sound" run/game.log'
! grep -qE "$marked" run/game.log || fail "recording: a regular log line reads as an error"
python3 "$M/test/check_sound.py" sd/FPV_INVADERS/DJI_0005.wav 2500 || fail "the sound file"
unset TG_DATA_DIR FPV_SDCARD; TG_CONFIG_FILE="$B/patient.conf"
stop; echo "program: sound recorded beside the video ok"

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
    arm() { name=$1; shift; $A "$M/test/test_$name.c" "$@" -lm -o "a_$name"; qemu-aarch64 "./a_$name"; }
    arm kern
    arm track $(srcs track)
    arm ground $(srcs ground light)
    arm mixer $(srcs pack_data)
    arm game $(srcs $WORLD $RENDER)
    arm frame $(srcs $FRAME track)
    arm trigger $(srcs trigger)
    arm panel $(srcs panel) # with the instructions for the processor's cache
    $A -D_GNU_SOURCE "$M/test/test_fuzz.c" $(srcs report settings best trigger core panel $WORLD tilt mixer record dvr $RENDER ui/osd_grid) -lm -lpthread -o a_fuzz
    qemu-aarch64 ./a_fuzz 300
else
    echo "ARM (NEON) tests SKIPPED (no aarch64-linux-gnu-gcc and qemu-aarch64)"
fi

echo "== manifest"
python3 "$M/test/test_manifest.py"
python3 "$M/test/test_project.py"
python3 "$M/test/test_read_report.py" "$B/plane.log" "$B/crash.log" "$B/tilt.log" "$B/display.log"
"$B/t_motion" "$B/swing.log"
python3 "$M/test/test_read_motion.py" "$B/motion.log" "$B/swing.log"
TG="$TG" python3 "$M/test/test_replay_flight.py" "$B/motion.log"
sh "$M/test/test_start_release.sh"
cp "$TG/host/cli/src/build.ts" build.ts
python3 "$M/tools/patch_build.py" build.ts
grep -q 'copyFileSync(dst, join(out, "fpv_invaders.symbols"))' build.ts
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
    for s in main:main host:host settings:settings report:report best:best camera:camera frame:frame anchor:anchor plane:plane layers:layers overlay:overlay game:game render:render draw_world:draw_world draw_hud:draw_hud gfx:gfx art:art sound:test_sound mixer:mixer record:test_record dvr:test_record track:track horizon:horizon tilt:tilt ground:ground light:light trigger:trigger check:check panel:panel source:test_source core:core motion:motion osd_grid:osd_grid; do gcov -n -o obj "obj/${s%:*}.gcda" 2>/dev/null | grep -A1 "src/${s#*:}.c'" || true; done
    for s in drone:test_drone mdc:test_mdc; do gcov -n -o obj "obj/${s#*:}.gcda" 2>/dev/null | grep -A1 "src/${s%:*}.c'" || true; done
fi
cd /
rm -rf "$B"                             # kept after a failure, for a look at the logs
echo "ALL TESTS PASSED"
