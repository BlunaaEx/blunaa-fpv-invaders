# Blunaa - FPV Invaders 2.5.1 (alpha)

AR alien shooter for DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) 0.4.0 mod. Versions 2.0.0, 2.2.0 and 2.4.0 ran on goggles; **2.4.1 to 2.5.1 are not tested on goggles.** 2.4.0 reorganised and documented the code; 2.4.1 fixes two error cases; 2.4.2 reduces drawing load and delay; 2.4.3 fixes two timing errors and keeps the previous run's log; 2.4.4 adds the display delay to the prediction, glides monsters into recognised places, offers coarse drawing of large monsters and builds for the goggles' processor; 2.5.0 leaves the game as it was and adds a second mod, the Lab, for experiments; 2.5.1 sets the display plane's blending exactly as tinkerglass PC Display does (Lab only). Mod and documents carry the same version.

The workflow builds tinkerglass 0.4.0 with this mod and publishes its web app with GitHub Pages
(Settings → Pages → Source: GitHub Actions). Source of the published app: tinkerglass tag `v0.4.0` plus this repository.

How the code is put together: `docs/ARCHITECTURE.md`. Setup and risks: `docs/`.

## Install (try only, gone after a restart)
1. Open the published app in Chrome or Edge, goggles on USB, **Connect**.
2. More → Developer mode on. Mods → Add or remove mods, tick **Blunaa - FPV Invaders**.
3. **Just try it (until restart)**. Do not press Install.

## Play
- Small test card for 3 seconds, then the game. No markers, no remote control.
- One monster at a time, five kinds; a pause of 3–6 s before the next. Their place is kept by following distinctive corners in the picture, so they **can drift**; dark or plain surroundings lose it. Views seen before are recognised, and their aliens put back.
- Settings (tinkerglass → Mods → the mod): Predict movement, Display delay, Soft correction, Remember places, Two threads, Small gun, Largest monster, Coarse large monsters, Lens correction (leave 0, not measured). Each can be switched off to compare.
- Shooting is automatic when the crosshair rests on an alien; the weapon reloads by itself.
- A monster you fly towards grows to half the picture height; setting "Largest monster: Whole picture" lets it fill the picture as before (much slower to draw).
- "Display delay" (ms, 10): how much further the prediction looks. The true value is not measured; raise it if monsters trail behind the picture, lower it if they run ahead.
- "Soft correction" (on): a monster glides into a recognised place instead of jumping, and the prediction is steadied while the picture moves slowly. It does not stop drift.
- "Coarse large monsters" (off): a monster drawn very large gets blocky edges and draws much faster.
- Weapons: PULSE, TWIN from 5 kills, NOVA from 12. With TWIN brutes (6 hits) join, with NOVA overlords (12 hits).
- While you fly sideways the monsters turn and show a side view (front, left, right). Setting "Turning monsters": toward flight, away, off.
- Shot, reload and ready sounds on a USB-C sound adapter (a first shot tone was heard on goggles with 2.0.0; the new sounds were not). Volume in the settings; turn it down before putting headphones on. Without an adapter the game is silent.
- **Download report** in the app (before restarting the goggles) includes the game's log: frames, tracked frames, time per stage, sound devices and whether the tone could be played.

## Lab (test variant, `lab/mod.json`)
A second mod, **Blunaa - FPV Invaders Lab**, built from the same sources with `-DFPV_LAB=1`, to compare against the normal one. Run only one of the two at a time. Its extra switches are off by default:

- **Late correction:** just before the monster is shown it is moved by what the camera has seen since the picture it was drawn for.
- **Own display plane:** the living monster is shown on the display plane GFX1 instead of the overlay card. With late correction on too, it follows each new camera picture. **This stops DJI's `dji_arhome` service while in use** (as tinkerglass PC Display does). What else that service does is not documented. **Bench only, never in flight.** If the screen looks wrong or the service was left stopped after a crash, restart the goggles.
- **Test tag on screen:** `LAB`, `LAB 38`, `LAB 40` in the top right corner, to tell recordings apart.

Its log (`lab:`, `plane:`, `probe:` lines) is part of **Download report**. Test plan: `docs/TESTPLAN_*`.

## Public release (not done yet)
1. Repository → About → add the topic `tinkerglass-mod`.
2. Push a tag `v<version of mod.json>` (GitHub Desktop: History → Create Tag, then Push). Do not create the release by hand: `release.yml` creates it.
3. Built with tinkerglass SDK 1.9.0 (main), so it installs with `dev.tinkerglass.org` or a later tinkerglass release, not with 0.4.0.
4. Listed as trusted only after a review in [tinkerglass-mods](https://github.com/tinkerglass-org/tinkerglass-mods).

## Tests
    TG=<tinkerglass 0.4.0 checkout> ./test/run.sh

Needs gcc or clang and python3; with node and the checkout's packages installed, `mod.json` is also checked by tinkerglass. They run on every push and pull request. Everything runs on the computer: **no Android build and no goggles are tested by them.** New code comes with a test.

After a change that must not alter what is drawn or how the game plays:

    TG=<tinkerglass checkout> tools/compare_golden.sh <earlier commit>

## Credits and licences
- © 2026 Blunaa ([BlunaaEx](https://github.com/BlunaaEx)). AGPL-3.0-or-later (`LICENSE`) with an attribution term under section 7(b) (`NOTICE`): keep the name Blunaa and the GitHub user.
- Contributions: `CONTRIBUTING.md`.
- `src/drone.c`, `src/mdc.c`, `src/mdc.h`: unchanged from tinkerglass `mods/screencast`, AGPL-3.0-or-later
- `test/test_drone.c`: adapted from tinkerglass `mods/screencast/test/drone_test.c`, AGPL-3.0-or-later
- Idea: fr0gOS Live AR by FR0GZERO. Not affiliated with fr0gzero, tinkerglass or DJI.
