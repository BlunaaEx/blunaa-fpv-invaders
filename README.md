# Blunaa - FPV Invaders 0.1.3 (alpha)

AR monster hunt for DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) 0.4.0 mod. **Not tested on goggles.**

The workflow builds tinkerglass 0.4.0 with this mod and publishes its web app with GitHub Pages
(Settings → Pages → Source: GitHub Actions). Source of the published app: tinkerglass tag `v0.4.0` plus this repository.

Setup and risks: `docs/`. Markers: `docs/marker_A4.pdf`, **pages 1 to 4** (ids 0 to 3), printed at 100 %.

## Install (try only, gone after a restart)
1. Open the published app in Chrome or Edge, goggles on USB, **Connect**.
2. More → Developer mode on. Mods → Add or remove mods, tick **Blunaa - FPV Invaders**.
3. **Just try it (until restart)**. Do not press Install.

## Play
- Test card for 10 seconds, then the game.
- Monsters appear only on the printed markers in the camera picture. No remote control needed; shooting is automatic when the crosshair rests on a monster.
- Four boxes at the bottom (markers 0 to 3) turn green while the camera reads that marker.
- **Download report** in the app (before restarting the goggles) includes the game's log: frames, markers, brightness.

## Tests
    TG=<tinkerglass 0.4.0 checkout> ./test/run.sh

Needs gcc or clang, python3 and `pdftoppm`; with node and the checkout's packages installed, `mod.json` is also checked by tinkerglass. They run on every push and pull request. Everything runs on the computer: **no Android build and no goggles are tested by them.** New code comes with a test.

## Credits and licences
- AGPL-3.0-or-later (`LICENSE`)
- `src/drone.c`, `src/mdc.c`, `src/mdc.h`: unchanged from tinkerglass `mods/screencast`, AGPL-3.0-or-later
- `test/test_drone.c`: adapted from tinkerglass `mods/screencast/test/drone_test.c`, AGPL-3.0-or-later
- `src/ar_tags.*`, `src/ar_codes.inc`: unchanged from [fr0gzero-Goggle](https://github.com/fr0gzero/fr0gzero-Goggle/tree/fr0g-ar), MIT (`LICENSE-MIT-hdzero`)
- `docs/marker_A4.pdf`: from [fr0gOS](https://github.com/fr0gzero/fr0gOS) (GPL-3.0)
- Idea: fr0gOS Live AR by FR0GZERO. Not affiliated with fr0gzero, tinkerglass or DJI.
