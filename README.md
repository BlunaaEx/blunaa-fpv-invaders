# Blunaa - FPV Invaders 3.0.0 (alpha)

AR monster shooter for DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) 0.4.0 mod. Versions up to 2.5.1 ran on goggles; **3.0.0 is not tested on goggles.** 3.0.0 replaces the own drawings and tones by 18 Freedoom monsters built of little cubes, 13 weapons, effects and recorded sounds, and adds health, attacking monsters, pick-ups and music from a file of your own. Mod and documents carry the same version.

The workflow builds tinkerglass 0.4.0 with this mod and publishes its web app with GitHub Pages
(Settings → Pages → Source: GitHub Actions). Source of the published app: tinkerglass tag `v0.4.0` plus this repository.

How the code is put together: `docs/ARCHITECTURE.md`. Setup and risks: `docs/`.

## Install (try only, gone after a restart)
1. Open the published app in Chrome or Edge, goggles on USB, **Connect**.
2. More → Developer mode on. Mods → Add or remove mods, tick **Blunaa - FPV Invaders**.
3. **Just try it (until restart)**. Do not press Install.

## Play
- Small test card for 3 seconds, then the game. No markers, no remote control.
- One monster at a time, 18 kinds from easy to hard; a pause of 3–6 s before the next. Their place is kept by following distinctive corners in the picture, so they **can drift**; dark or plain surroundings lose it.
- Shooting is automatic while the crosshair rests on a monster; a magazine is reloaded by itself.
- **Every kill brings the next of 13 weapons** (nine from fr0gOS Live AR, four from Freedoom), so that all can be tried. The new weapon gets at least one magazine. The saws only cut what is close.
- Monsters fight back: bullets hit at once (8), fireballs fly to where you looked (20; turn away or shoot them in the second half of their flight), biters come closer (15). A kill gives 10 health. At 0: game over, after 4 s a new game.
- A killed monster leaves ammunition or health: hold the crosshair on it, or fly up to it.
- Settings (tinkerglass → Mods → the mod): Predict movement, Display delay, Soft correction, Remember places, Two threads, Sound volume, Turning monsters, Music, Small gun, Largest monster, Coarse large monsters, Lens correction (leave 0, not measured).
- **Sound** needs a USB-C sound adapter (without one the game is silent). Turn the volume down before putting headphones on.
- **Music:** upload a WAV file (16 bit, mono or stereo, up to 40 MB) on the mod's page under "Music file", then switch the game on. No music is part of this repository. For a mono file: `ffmpeg -i song.mp3 -ac 1 -ar 22050 -c:a pcm_s16le music.wav`. The Lab has its own upload.
- **Download report** in the app (before restarting the goggles) includes the game's log: every monster, kill, weapon change and hit, drawing times, sound card, memory and temperature.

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
- Pictures and sounds (`src/pack_data.c`): Freedoom (BSD-3-Clause) and weapon pictures of fr0gzero-Goggle (repository MIT) with art from Freedoom, Xonotic (GPL-2.0-or-later) and CC0 sources: `THIRD_PARTY.md`.
- Idea: fr0gOS Live AR by FR0GZERO. Not affiliated with fr0gzero, tinkerglass or DJI.
