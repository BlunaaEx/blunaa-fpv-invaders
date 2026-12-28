# Architecture (since 2.4.0)

One program, `fpv_invaders`, in C. All sources are in `src/`; each header says what its module does.

## Data flow

    drone.c ──picture──> camera.c ──sighting──> frame.c ──> game.c (world)
                           │ track.c              │              │
                                                  │              └──> render.c ──> card_write.h ──> overlay card
                                                  └──> sound.c ──> USB-C sound card

## Modules

| Layer | Files | Job | Knows nothing about |
|---|---|---|---|
| Capture | `drone.c`, `mdc.c`, `mdc.h`, `bridge.h` | camera pictures from DJI's media service; unchanged from tinkerglass `mods/screencast` | the game |
| Tracking | `camera.c`, `track.c`, `kern.h` | reduce the picture, estimate its motion, remember views; optionally on its own thread | monsters, drawing |
| World | `game.c`, `predict.h` | monsters, weapons, rules, look-ahead | devices, pixels |
| Link | `frame.c` | applies one sighting to the world and starts the sounds | files, devices |
| Rendering | `render.c`, `draw_world.c`, `draw_hud.c`, `draw.h`, `gfx.c`, `art.c` | layers, tiles, shapes, pre-drawn pictures; reads the world only | devices |
| Output | `overlay.c`, `card_write.h`, `sound.c` | the overlay card file, PCM sound | rules |
| Program | `main.c`, `host.c`, `settings.h` | start, loop, report, shut-down, signals, status, settings | |
| Shared | `views.h` | the three view numbers used by world and art | |

## Coordinates and time

- Camera picture: 720×540, about 30 per second.
- Tracker px: the picture reduced by 3 (240×180); motion is measured from the centre.
- Card px: the overlay picture, 1440×1080; the crosshair is its centre. `k = 1080 / picture height × reduction` converts tracker px to card px.
- Time: microseconds of the monotonic clock, passed into the world and the renderer.

## Look-ahead and correction

- `predict` looks ahead by the measured time from camera picture to overlay card plus the setting "Display delay" (the display service polls the card every 20 ms; the real delay to the screen is not measured).
- "Soft correction": `predict_steady` smooths the look-ahead, strongly in slow movement and hardly in fast. When a view is recognised, the world is corrected at once and each monster keeps the difference as an offset (`ox`, `oy`, `os`) that `game_step` halves every 80 ms. Picture and aim both use the offset (`game_seen`). Jumps beyond a quarter of the card are not glided.

## Threads

- Main: settings, world, drawing, output.
- Camera (setting "Two threads"): capture and tracking; hands over through a one-place box. A newer picture is folded into one the game has not taken yet (`sighting_fold`), so a slow drawing loop still gets a fresh one; where that would lose something, the thread waits.
- Sound: plays queued sounds.
- DJI's binder thread: copies frames into a queue (`drone.c`).

## Lab (since 2.5.0)
`lab/mod.json` builds the same sources plus `lab.c` and `plane.c` with `-DFPV_LAB=1`; the hooks in `main.c` are inside `#ifdef FPV_LAB`, so the normal mod does not contain them.

- `camera_since` keeps the last 32 per-picture motion steps and composes those newer than a given picture.
- Late correction (`game_late`): newer-moved world plus the rest of the look-ahead, minus what was drawn; capped to a tenth of the card width. On the card it shifts the front layer (`game_late_hook`).
- `plane.c`: GFX1 through `libduml_hal`, `dji_arhome` stopped with a marker file so that the next start can restore it after a crash. Given back after 30 refused pictures in a row.
- `lab.c`: draws the living monster into a square picture for the plane, pushes it only when its content changed, otherwise moves it; the camera thread moves it between two drawings (`camera_on_picture`), under one mutex.

## Tests

| What | Where |
|---|---|
| world and renderer | `test/test_game.c`, `test/test_gfx.c` |
| sighting to world | `test/test_frame.c` |
| overlay file | `test/test_overlay.c` |
| tracking, fast loops, sound, settings, prediction, capture | the other `test/test_*.c` |
| the whole program with a fake camera, also under the thread sanitizer | `test/run.sh` |
| Lab: plane and switches with a stand-in display library | `test/test_plane.c`, `test/test_lab.c`, `test/fake_hal.c` |
| same pixels and rules as an earlier commit (run by hand) | `tools/compare_golden.sh` |

Not covered: the Android build of the mod and anything on real goggles.
