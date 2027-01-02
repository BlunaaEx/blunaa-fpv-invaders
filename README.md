# Blunaa - FPV Invaders 4.1.0 (alpha)

AR monster shooter for DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) 0.4.0 mod: monsters appear in the drone's live picture and stay where they are while you fly.

| ![A hovering drone: the sight has gone down to a serpentipede, a ring says that it is about to attack](docs/images/aim.jpg) | ![A fireball is on its way, the drone rolls and the monster leans with the ground](docs/images/fireball.jpg) |
|---|---|
| ![A trilobite bursts, ammunition lies beside it](docs/images/hit.jpg) | ![Game over with score and results](docs/images/game_over.jpg) |

*Drawn by the game's own renderer over a made-up landscape (`tools/make_pictures.py`), not photographed through the goggles.*

**State:** 3.2.1 ran on goggles, but the goggles' whole display could vanish while the game ran. That is corrected since 3.2.2, **but no version after 3.2.1 has been tested on goggles yet.** What changed: `CHANGELOG.md`. Mod and documents carry the same version.

**Before you start**
- DJI Goggles 3 with firmware **01.00.1600**. Leave the goggles on it: tinkerglass 0.4.0 does not support 01.00.1700.
- tinkerglass and this mod are experimental, not made or supported by DJI, and may void your warranty. The goggles have no known way to be reflashed ([tinkerglass: safety](https://github.com/tinkerglass-org/tinkerglass/blob/main/docs/safety.md)). Use at your own risk.
- The game covers part of the picture and draws your eyes away from flying. First try it on the table without propellers. In flight: only where nobody can be hurt, with a spotter, and as your local rules allow. If DJI's readouts are missing, land and switch the game off.
- **Flashing pictures:** muzzle flashes and hits flash, with the fast weapons more often than three times a second. They can trigger seizures in people with photosensitive epilepsy. Anyone who has ever had a seizure or lost consciousness from flickering light should not play, or ask a doctor first. The setting "Fewer flashes" takes most of it away; it is not a medical safeguard.
- The mod sends nothing to the drone.
- Since 3.5.0 a small part of the mod runs inside the goggles' own user interface, also while the game is off ([Drone tilt](#drone-tilt-monsters-that-stand-on-the-ground)). A mistake there could end that interface. tinkerglass starts it again, and after three crashes in two minutes it goes back to DJI's own.

| You want to | Look at |
|---|---|
| play | [Install](#install) and [Play](#play) below |
| understand the code | `docs/ARCHITECTURE.md` |
| change something | `CONTRIBUTING.md` |
| report a weakness | [SECURITY.md](SECURITY.md) |
| know what a release contains | [Releases](https://github.com/BlunaaEx/blunaa-fpv-invaders/releases), `docs/RELEASE_NOTES.md` |

The workflow builds tinkerglass 0.4.0 with this mod and publishes its web app with GitHub Pages
(Settings → Pages → Source: GitHub Actions). Source of the published app: tinkerglass tag `v0.4.0` plus this repository.

## Install
### Try it (gone after a restart): always first
1. Open **https://blunaaex.github.io/blunaa-fpv-invaders/app/** in Chrome or Edge, goggles on USB, **Connect**.
2. More → Developer mode on. Mods → Add or remove mods, tick **Blunaa - FPV Invaders**. The version is in the name.
3. **Just try it (until restart)**. In the goggles: menu → **Blunaa - FPV Invaders**; the same entry switches it off.

### Keep it on the goggles
Only after a version has run well as a try: the readouts and the menu are there after every start, and a game of ten minutes goes through without trouble.

1. The same page, the same ticks. The list you tick **replaces** the mods that are installed, so tick the others you want to keep too.
2. **Install** instead of "Just try it". The files go to tinkerglass's own directory; no file of DJI is changed.
3. "Start at power-on" stays as it was. It starts tinkerglass with its menu, never the game: that only starts from the menu.

Good to know:
- The official tinkerglass web app does not know this mod. **An update there removes it**; settings, music and best scores stay. Update from the page above instead.
- Goggles do not start as they should: tap BACK repeatedly from power-on for about 25 s, and DJI's own menu comes up. After two failed starts tinkerglass stops starting by itself.
- To remove it: web app → Overview → Uninstall, or install again without the tick. Uninstall tinkerglass before any firmware update of the goggles.
- tinkerglass is about to change this (its changelog, "Unreleased", as of 2026-12-31). From its next version on there is no "Just try it": every install stays on the goggles, with start at power-on off after the first one. The mod then no longer needs a page of its own: in tinkerglass's web app, Developer mode → "Show and install untrusted mods" → choose the file `tinkerglass-mod.zip` of a [release](https://github.com/BlunaaEx/blunaa-fpv-invaders/releases). An [automatic check](https://github.com/BlunaaEx/blunaa-fpv-invaders/actions/workflows/tinkerglass_main.yml) tries the mod against tinkerglass's newest state every week.

## Play
- Small test card for 3 seconds, then the game. No markers needed.
- One monster at a time, 18 kinds from easy to hard, each with sounds of its own (seen, hurt, attacking, killed); a pause of 3–6 s before the next. What walks appears with its feet below the horizon, the three kinds that fly appear above it; all have a shadow on the ground. Now and then they walk a few steps.
- Their place is kept by following distinctive corners in the picture and the piece of ground right under them. They **can drift**; dark or plain surroundings and very fast turns lose it.
- **Aim by turning.** Turn the drone until a monster is above, below or in the crosshair; the sight goes to its height by itself. So you can hover and shoot, although the camera points up and the monsters stand on the ground. If the crosshair should have to be on the monster: setting **Aim → Turning and height**.
- Shooting is automatic while a monster is aimed at; a magazine is reloaded by itself. If you would rather shoot yourself: [with a switch of your radio](#shooting-with-a-switch-of-your-radio).
- **Every kill brings the next of 13 weapons** (nine from fr0gOS Live AR, four from Freedoom), so that all can be tried. After all 18 kinds a new round begins ("ROUND 2"): the monsters take more hits (up to three times as many from the fifth round on), attack a little sooner and are worth more. The new weapon gets at least one magazine. The saws only cut what is close.
- Monsters fight back. **A ring closes on one that is about to:** amber while it takes aim, red when the gun is up. Shoot it meanwhile: a hit can stop the attack, with small monsters more often than with large ones. Bullets (8) miss if you fly or turn away while the ring is red, fireballs fly to where you looked (20; turn away or shoot them in the second half of their flight), biters come closer (15). A kill gives 10 health. At 0: game over with score, kills, round, dodged shots and time; after 6 s a new game.
- **Kills in a row without being hit count more:** twice from the third on, three times from the sixth, up to five times from the twelfth ("X2" to "X5" beside the score). A hit taken ends that.
- At the start, and when the video comes back, a list says for a few seconds which flight data the game gets ([Drone tilt](#drone-tilt-monsters-that-stand-on-the-ground)). It waits 3 s before it calls something missing. It does not appear with "Use drone tilt" off and Trigger on Automatic.
- While "LOST" is shown the game cannot follow the picture. Nothing attacks you then, fireballs stop in the air, and for 1.5 s after that you are left alone.
- A killed monster leaves ammunition or health: aim at it for a moment, or fly up to it.
- A weapon without any ammunition left makes way for the next one.
- Setting "Difficulty" (Easy, Normal, Hard): what a hit costs, how often monsters attack, how far you have to move to dodge a bullet, how much health a kill gives. Each has its own best score, shown at game over and kept on the goggles.
- Settings (tinkerglass → Mods → the mod): Difficulty, Aim, Trigger, Picture from, Come first, Keep the movement, Predict movement, Display delay, Measure display delay, Late correction, Own display plane, Soft correction, Remember places, Two threads, Sound volume, Turning monsters, Walking monsters, Follow the ground, Match the light, Use drone tilt, Camera angle, Show horizon, Music, Record game sound, Small gun, Fewer flashes, Largest monster, Coarse large monsters, Lens correction (leave 0, not measured).
- A strong hit stops the monster for a blink (0.04 to 0.11 s), so that it is felt.
- **Sound** comes from the side where the monster is. It needs a USB-C sound adapter (without one the game is silent). Turn the volume down before putting headphones on.
- **Music:** upload a WAV file (16 bit, mono or stereo, up to 40 MB) on the mod's page under "Music file", then switch the game on. No music is part of this repository. For a mono file: `ffmpeg -i song.mp3 -ac 1 -ar 22050 -c:a pcm_s16le music.wav`.
- **Download report** in the app (before restarting the goggles) includes the game's log of this run and the five before: every monster, kill, weapon change and hit, drawing times, sound card, memory, battery temperature and, if it crashed, where. `tools/read_report.py <report.json>` sums it up. How the picture moved in the last three minutes is in it too, as numbers without picture or place; `tools/read_motion.py` says how well the look-ahead fitted, and `tools/replay_flight.py` plays the flight again on a PC, through the game itself: how far the monsters were from their places and when, with pictures (`--at 12.5`) or a film (`--video`). It needs a C compiler and a tinkerglass checkout.

## Shooting with a switch of your radio
Needs Betaflight 4.2 or newer, whose OSD comes to the goggles as text (as below). It writes two switches of the radio into the OSD, and the game reads them there. Nothing changes on the radio or its link. **Not tried on goggles yet.**

1. Choose two switches that do **nothing else** on your drone: not arming, not a flight mode (Betaflight Configurator, tab Modes). For the trigger best one that springs back.
2. Props off. In Betaflight's CLI, for AUX 5 as the trigger and AUX 6 for the weapon (counted from 0 with the four sticks first, so AUX 1 is 4):

       set osd_rcchannels = 8,8,9,9
       set osd_framerate_hz = 30
       save

   Each is there twice so that a number still being written is not taken for a switch that moved. Without a switch for the weapon: `8,8,8,8`. The second line makes the trigger quicker (12 is usual); leave it out if your Betaflight does not know it.
3. Tab OSD: switch on **RC channels** and put the four numbers, one under the other, at an edge where nothing touches them. They stay visible.
4. In the mod's settings: **Trigger → Radio switch**. Trigger let go is about -1000, pulled about 1000; reverse the channel on the radio if it is the other way round.

- Hold it to keep shooting. You can miss now, and ammunition counts. Moving the weapon's switch brings the next weapon each time; then a kill does not change it.
- While the numbers are not there, the game shoots by itself. The log says what it sees (`trigger:` line).
- The switches come after the video link and the OSD, so there is a small delay.

## Drone tilt: monsters that stand on the ground
The game takes the horizon to be where it is when the drone hovers. With the drone's pitch and roll it knows better: monsters lean with the ground in a curve, keep their height when the nose goes up or down, and stay on the ground while the picture is lost. The flight controller already sends these numbers to the goggles, if its OSD shows them; the mod only reads along.

**Needs a flight controller with Betaflight**, whose OSD comes to the goggles as text (MSP DisplayPort, the usual way with DJI's O3 and O4 air units). DJI's own drones send none, there the fixed horizon stays. **Not tried on goggles yet.**

1. Betaflight Configurator, tab OSD: switch on **Pitch angle** and **Roll angle**, and **Numerical heading** too, if you want fast turns to be followed better. Anywhere on the screen, but not on top of one another. Save.
2. The accelerometer has to be on (tab Configuration) and calibrated with the drone level (tab Setup).
3. In the mod's settings switch **Show horizon** on, start the game and hold the drone level. The line should lie on the real horizon: if it is too high, set a larger **Camera angle**, if it is too low, a smaller one. Blue: the readings arrive. Yellow: they do not, the horizon is assumed.
4. Switch "Show horizon" off again.

- Climbing, sinking and flying sideways are not in these numbers. There the game goes by the ground it sees under the monster ("Follow the ground").
- Without the readings nothing is lost: everything works as before. "Use drone tilt" off: the readings are not used.
- Whether they arrive is shown at the start ("FLIGHT DATA") and in the log (`check:`, `tilt:` and `horizon:` lines). "NO OSD FROM THE DRONE": no text has come at all: the OSD does not go over MSP DisplayPort, or the part of the mod inside the goggles' user interface does not run.

## Where the picture comes from
DJI's media service hands the drone's pictures to the game. The same pictures are in the display's memory while they are shown. Which of the two has them earlier is not documented, so the game measures it in the first seconds ("Picture from: Automatic") and takes the earlier one; the log says what came out (`source:` lines). If the display shows nothing new for three seconds, the service is asked again. The memory (`/dev/mem`) is opened for reading only, and only addresses that the kernel lists as memory are read. **Not tried on goggles yet**; Whoop Gates reads the picture this way in flight. If something looks wrong: "Media service".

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

## Releases
To make one: [Actions → Start a release](https://github.com/BlunaaEx/blunaa-fpv-invaders/actions/workflows/start_release.yml) → **Run workflow**. It tags the newest state with `v<version of mod.json>` if all checks have passed (pushing such a tag yourself does the same). Do not create the release by hand. `release.yml` then

1. has tinkerglass's own workflow build the archive `tinkerglass-mod.zip`, sign where it was built (GitHub attestation) and create the release,
2. adds the text of `docs/RELEASE_NOTES.md` and the licence texts (`licences.zip`).

- The archive is built with tinkerglass SDK 1.9.0. It is for `dev.tinkerglass.org` and tinkerglass versions **after** 0.4.0, which install mods from their repositories. With 0.4.0 use the page under [Install](#install).
- The mod is **not in tinkerglass's public catalogue yet.** For that: Repository → About → topic `tinkerglass-mod`, and take the line `mod-proxy: ""` out of `release.yml`. It is shown there as untrusted until it has been reviewed in [tinkerglass-mods](https://github.com/tinkerglass-org/tinkerglass-mods).

## Tests
    TG=<tinkerglass 0.4.0 checkout> ./test/run.sh

Needs gcc or clang and python3; `test/lint.sh` checks layout and does the static analysis. With node and the checkout's packages installed, `mod.json` is also checked by tinkerglass. Both run on every push and pull request. Everything runs on the computer: **no Android build and no goggles are tested by them.** New code comes with a test.

After a change that must not alter what is drawn or how the game plays:

    TG=<tinkerglass checkout> tools/compare_golden.sh <earlier commit>

Whether memory, open files or the log grow in a long game (not part of the tests above, it takes as long as you say):

    TG=<tinkerglass checkout> test/soak.sh <minutes>

More of the damaged files that the tests feed to the game (it reads music, settings and system files from outside), found by [libFuzzer](https://llvm.org/docs/LibFuzzer.html) itself; needs clang:

    TG=<tinkerglass checkout> FUZZ=<seconds> test/fuzz.sh

## Credits and licences
- © 2026 Blunaa ([BlunaaEx](https://github.com/BlunaaEx)). AGPL-3.0-or-later (`LICENSE`) with an attribution term under section 7(b) (`NOTICE`): keep the name Blunaa and the GitHub user.
- Contributions: `CONTRIBUTING.md`. A weakness found: `SECURITY.md`.
- `src/drone.c`, `src/mdc.c`, `src/mdc.h`: unchanged from tinkerglass `mods/screencast`, AGPL-3.0-or-later
- `test/test_drone.c`: adapted from tinkerglass `mods/screencast/test/drone_test.c`, AGPL-3.0-or-later
- Pictures and 72 sounds (`src/pack_data.c`): Freedoom (BSD-3-Clause) and weapon pictures of fr0gzero-Goggle (repository MIT) with art from Freedoom, Xonotic (GPL-2.0-or-later) and CC0 sources: `THIRD_PARTY.md`.
- `src/ui/osd_tap.c`: how to read the flight controller's numbers in the goggles comes from the [HUD mod](https://github.com/evan-zubov/tinkerglass-mod-hud) of evan-zubov, AGPL-3.0-or-later, itself based on tinkerglass's Pitch Ladder, © 2026 Zuim and contributors.
- Aiming by turning, the ring, kills in a row and the list of flight data are after Lockdown and the quad check of [fpvOS ModKit](https://github.com/gehee/fpvOS_modkit); playing a flight again is after [g3ar](https://github.com/hambats/g3ar). Ideas, no code: `THIRD_PARTY.md`.
- Idea: fr0gOS Live AR by FR0GZERO. Not affiliated with fr0gzero, tinkerglass or DJI.
