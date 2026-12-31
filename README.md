# Blunaa - FPV Invaders 3.2.2 (alpha)

AR monster shooter for DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) 0.4.0 mod: monsters appear in the drone's live picture and stay where they are while you fly.

**State:** 3.2.1 ran on goggles, but the goggles' whole display could vanish while the game ran (see `CHANGELOG.md`); **3.2.2 corrects that and is not tested on goggles yet.** What changed: `CHANGELOG.md`. Mod and documents carry the same version.

| You want to | Look at |
|---|---|
| play | [Install](#install-try-only-gone-after-a-restart) and [Play](#play) below |
| understand the code | `docs/ARCHITECTURE.md` |
| change something | `CONTRIBUTING.md` |
| know the state and risks (German) | newest `docs/STATUS_*` |

The workflow builds tinkerglass 0.4.0 with this mod and publishes its web app with GitHub Pages
(Settings → Pages → Source: GitHub Actions). Source of the published app: tinkerglass tag `v0.4.0` plus this repository.

## Install (try only, gone after a restart)
1. Open the published app in Chrome or Edge, goggles on USB, **Connect**.
2. More → Developer mode on. Mods → Add or remove mods, tick **Blunaa - FPV Invaders**.
3. **Just try it (until restart)**. Do not press Install.

## Play
- Small test card for 3 seconds, then the game. No markers, no remote control.
- One monster at a time, 18 kinds from easy to hard; a pause of 3–6 s before the next. Their place is kept by following distinctive corners in the picture, so they **can drift**; dark or plain surroundings lose it.
- Shooting is automatic while the crosshair rests on a monster; a magazine is reloaded by itself.
- **Every kill brings the next of 13 weapons** (nine from fr0gOS Live AR, four from Freedoom), so that all can be tried. The new weapon gets at least one magazine. The saws only cut what is close.
- Monsters fight back: bullets (8) miss if you fly or turn away while the gun is raised, fireballs fly to where you looked (20; turn away or shoot them in the second half of their flight), biters come closer (15). A kill gives 10 health. At 0: game over, after 4 s a new game.
- A killed monster leaves ammunition or health: hold the crosshair on it, or fly up to it.
- A weapon without any ammunition left makes way for the next one.
- Setting "Difficulty" (Easy, Normal, Hard): what a hit costs, how often monsters attack, how far you have to move to dodge a bullet, how much health a kill gives. Each has its own best score, shown at game over and kept on the goggles.
- Settings (tinkerglass → Mods → the mod): Difficulty, Predict movement, Display delay, Measure display delay, Late correction, Own display plane, Soft correction, Remember places, Two threads, Sound volume, Turning monsters, Music, Record game sound, Small gun, Largest monster, Coarse large monsters, Lens correction (leave 0, not measured).
- **Sound** needs a USB-C sound adapter (without one the game is silent). Turn the volume down before putting headphones on.
- **Music:** upload a WAV file (16 bit, mono or stereo, up to 40 MB) on the mod's page under "Music file", then switch the game on. No music is part of this repository. For a mono file: `ffmpeg -i song.mp3 -ac 1 -ar 22050 -c:a pcm_s16le music.wav`.
- **Download report** in the app (before restarting the goggles) includes the game's log of this run and the five before: every monster, kill, weapon change and hit, drawing times, sound card, memory and battery temperature.

## A video with sound
DJI's recorder films what the goggles show, but without sound. While it records, the mod keeps the game's sound (effects and music) as a WAV file on the same SD card: `FPV_INVADERS/DJI_0012.wav` belongs to `DJI_0012.MOV`. About 6 MB a minute, stereo music twice as much. It needs no sound adapter and does not depend on the volume.

1. SD card in the goggles, setting "Record game sound" on "With the DVR" (the start value). Start the game, then the recording.
2. A **white square** at the top right and "SOUND REC" show that the sound file begins. Note the time of the square in the video, for example 1.2 s.
3. Join both on a computer with [ffmpeg](https://ffmpeg.org); the picture is not changed:

       ffmpeg -i DJI_0012.MOV -itsoffset 1.2 -i DJI_0012.wav -map 0:v -map 1:a -c:v copy -c:a aac -shortest DJI_0012_sound.mov

   In a video editor: put the beep at the start of the sound file under the first picture with the square.

- No square? Then the mod has not noticed the recording. Set "Whole game", start the recording first and the game after it; the file is then called `GAME.wav`.
- Files are never overwritten (`DJI_0012_2.wav`). The sound stops when less than 100 MB are free on the card.
- **Not tried on goggles yet**, neither whether the recording is noticed there nor whether sound and picture stay together in long videos.

## Own display plane: what to know
- The living monster is shown on the display plane GFX1 instead of the overlay card. That is faster, and with "Late correction" it follows each camera picture.
- **This stops DJI's `dji_arhome` service while the game runs** (as tinkerglass PC Display does) and starts it again at the end. What else that service does is not documented. If you miss something of DJI's display meanwhile, switch "Own display plane" off: the monster is then drawn with the rest.
- DJI's readouts, the menu and the game's own readouts are one layer of the display. If that layer is where the plane has to go, the display would drop it. So the mod has it moved first (by tinkerglass, which is part of DJI's menu) and looks again every second; if it does not move, the plane is given back.
- If the plane is not to be had, the game does without it and says so in its log (`plane:` lines).
- After a crash the next start of the game starts the service again; a restart of the goggles does too.

## Public release (not done yet)
1. Repository → About → add the topic `tinkerglass-mod`.
2. Push a tag `v<version of mod.json>` (GitHub Desktop: History → Create Tag, then Push). Do not create the release by hand: `release.yml` creates it.
3. Built with tinkerglass SDK 1.9.0 (main), so it installs with `dev.tinkerglass.org` or a later tinkerglass release, not with 0.4.0.
4. Listed as trusted only after a review in [tinkerglass-mods](https://github.com/tinkerglass-org/tinkerglass-mods).

## Tests
    TG=<tinkerglass 0.4.0 checkout> ./test/run.sh

Needs gcc or clang and python3; `test/lint.sh` checks layout and does the static analysis. With node and the checkout's packages installed, `mod.json` is also checked by tinkerglass. Both run on every push and pull request. Everything runs on the computer: **no Android build and no goggles are tested by them.** New code comes with a test.

After a change that must not alter what is drawn or how the game plays:

    TG=<tinkerglass checkout> tools/compare_golden.sh <earlier commit>

## Credits and licences
- © 2026 Blunaa ([BlunaaEx](https://github.com/BlunaaEx)). AGPL-3.0-or-later (`LICENSE`) with an attribution term under section 7(b) (`NOTICE`): keep the name Blunaa and the GitHub user.
- Contributions: `CONTRIBUTING.md`.
- `src/drone.c`, `src/mdc.c`, `src/mdc.h`: unchanged from tinkerglass `mods/screencast`, AGPL-3.0-or-later
- `test/test_drone.c`: adapted from tinkerglass `mods/screencast/test/drone_test.c`, AGPL-3.0-or-later
- Pictures and sounds (`src/pack_data.c`): Freedoom (BSD-3-Clause) and weapon pictures of fr0gzero-Goggle (repository MIT) with art from Freedoom, Xonotic (GPL-2.0-or-later) and CC0 sources: `THIRD_PARTY.md`.
- Idea: fr0gOS Live AR by FR0GZERO. Not affiliated with fr0gzero, tinkerglass or DJI.
