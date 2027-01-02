# Changelog

All notable changes of the mod. The layout follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
the numbers [Semantic Versioning](https://semver.org/): a new first number when something works
differently for the player, the second for new functions, the third for corrections.
Mod, README and release notes carry the same version.

## 4.1.0 - 2027-01-02
Not tested on goggles yet.

### Added
- Setting "Aim", "Turning only" unless you choose otherwise: only left and right count when aiming. Nose up or down is flying forward or back, and the camera points up. So since 3.5.0, where monsters stand on the ground, a hovering drone could hardly aim at one: of 3334 that walk 255 were in reach by turning (camera angle 15 degrees, 4:3), now all are. The sight goes to the monster's height, the gun stays in the middle and goes down a little with it. After Lockdown of fpvOS.
- A ring closes on a monster that is about to attack: amber while it takes aim, red while the gun is raised. Until it attacks there are 1.5, 1 or 0.6 s more than before (Easy, Normal, Hard); the pauses are shorter by as much. After Lockdown of fpvOS.
- A hit can put a monster off its attack. How likely that is depends on its kind, as in Doom, and not on how fast the gun is.
- Kills in a row without being hit count more: twice from the third on, up to five times from the twelfth.
- At the start, and whenever the video comes back, the game says for a few seconds which flight data it gets from the flight controller's OSD and which are missing. After the quad check of fpvOS.
- `tools/replay_flight.py` plays a flight from a report again on a PC, through the game itself, and writes pictures or a film. After g3ar.

### Changed
- The highest scores begin anew, as kills in a row count more now. The old ones stay on the goggles in `best.txt`.
- A monster does not walk while it takes aim, and gives up if you turn away from it.

### Fixed
- What the ground added to the movement was rounded so coarsely in the movement file that little was left of it.

## 4.0.0 - 2027-01-01
Not tested on goggles yet.

### Added
- Setting "Trigger": shoot with a switch of your radio instead of automatically, and change the weapon with a second one. Betaflight writes both into the OSD (element RC channels), where the game reads them; nothing has to be changed on the radio or its link. Without them the game shoots by itself, as before. After fr0gOS.
- Setting "Picture from": the game can take the drone's pictures from the display's memory, where they are shown, instead of DJI's media service. "Automatic" measures at the start which of the two has them earlier. The memory is only read, and only where the kernel says that it is memory. After Whoop Gates.
- Setting "Come first": following and drawing get their turn on the processor before the goggles' ordinary programs and behind DJI's real-time ones. They rest after every picture; if one ever takes more than half a second, this ends for the rest of the run. After Whoop Gates.
- Setting "Keep the movement": how the picture moved in the last three minutes goes into the report, as numbers only. `tools/read_motion.py` compares rules for the look-ahead on it. After fr0gOS.
- The log tells where the pictures come from, how old they are, and how long the two threads worked and waited for the processor.

### Changed
- The look-ahead counts from the moment the display began to show a picture, as far as that is known. Until now the time a picture had waited before it was taken over was missing.
- If you choose the weapon yourself, a kill does not bring the next one, and what is dropped fits the one in your hands.
- Working papers are no longer part of the repository.

### Security
- What the game is told about the drone is believed only if it comes from a program of the system and can be true. Before, any program on the goggles could have made the monsters lean.

## 3.6.0 - 2026-12-31
Not tested on goggles yet.

### Added
- Setting "Follow the ground": the game watches three small patches of ground right under the monster and keeps it on them. That shows what the movement of the whole picture cannot: flying sideways, forward and up. The size follows too, from the distance between the patches. In made-up flights the monsters are shown half as far from their place on average (42 instead of 87 pixels of 1080), flying sideways a fifth (32 instead of 158).
- What flies has a shadow on the ground, below it and at its distance.
- Two more views of every monster, from the sides, for fast sideways flight; monsters turn step by step instead of in one jump.
- Setting "Walking monsters": they walk a few steps to one side and back now and then, and stand still in between instead of marching on the spot.
- Setting "Match the light": monsters get darker or brighter with the video around them and take on a little of its colour. Their soles fade into the ground.
- The log tells how often the ground was found and what light the monster is in.

### Changed
- Monsters and weapons have Freedoom's own names instead of Doom's, in the goggles, the log and the documents: Trilobite, Pain Lord, Assault Tripod, Minigun, Missile Launcher, Polaric Weapon, SKAG 1337 and others.
- The look-ahead goes by the monster's own movement, not by that of the whole picture.
- Climbing no longer moves the monsters as described for 3.5.0, where the ground can be followed.

## 3.5.0 - 2026-12-31
Not tested on goggles yet.

### Added
- The ground. What walks appears with its feet below the horizon, the nearer the lower; the three kinds that fly appear above it. Walking monsters have a soft shadow under their feet and no longer float up and down.
- Setting "Use drone tilt": the game takes pitch and roll from the flight controller's OSD (Betaflight). Monsters and their shadows lean with the ground when the drone rolls, and keep their height against the horizon when it tilts, also while the picture is lost. With the heading in the OSD they are carried on through turns that are too fast to follow. Without these numbers the horizon is where it is when the drone hovers.
- Settings "Camera angle" and "Show horizon", to put the horizon where it belongs.
- For that, a small part of the mod runs inside the goggles' user interface. It reads the OSD messages and passes them on unchanged.
- The log tells whether the numbers arrive, how late they are and how far the tracker is off.
- Tests: made-up flights through a garden, filmed for the real tracker; the OSD messages as older and newer Betaflight versions send them.

### Changed
- A monster that comes closer also comes down the picture, as something on the ground does. Pick-ups of walking monsters lie at their feet.

### Known
- Climbing and sinking are not in the numbers. With them the monsters slide more than before in a climb: in the test 133 instead of 97 pixels of 1080 for a climb of 1.6 m. In curves, tilting and lost pictures they are clearly better.

## 3.4.0 - 2026-12-31
Not tested on goggles yet.

### Added
- Setting "Fewer flashes": no white flash on a hit monster, the muzzle flame of the fast weapons no longer flickers, slower blinking, at most two shown hits a second. A test measures what flashes more than three times a second: without the setting up to 9 % of the picture, with it up to 3 % and below the limit of the web accessibility guidelines (a quarter of any 10 degree field). README and release notes warn of flashing pictures.
- Results at game over: kills, round, dodged shots, time.
- Rounds: once all 18 kinds have been there, they come again stronger, up to the fifth round. "ROUND 2" announces it.
- Sounds come from the side where the monster is, on the headphones and in the recording.
- A hit monster stands still for a blink, longer after a strong shot, and bursts after that.
- If the program crashes, its log says why, in which thread and where. `tools/read_report.py` sums up a support report.
- Tests with thousands of damaged music, settings and system files, a weekly check against tinkerglass's newest state, pictures in the README, a form for problems, `SECURITY.md`.

### Changed
- While the picture is lost, or after a gap in the video, nothing can hit you: attacks are broken off, fireballs stop in the air, and for 1.5 seconds after that no monster attacks.
- Game over is shown for 6 instead of 4 seconds.
- The word HEALTH is as large as the weapon's name.
- `tools/patch_report.py` also knows the report of tinkerglass's next version.

## 3.3.0 - 2026-12-31
First official release on GitHub. Not tested on goggles when it was released. Pictures and rules are those of 3.2.2.

### Added
- 34 more sounds of Freedoom. Every kind of monster now has a voice of its own when it appears and when it is killed (soldiers share three, imps two, which change from round to round). Monsters cry out when they are hit, at most every 0.9 seconds, and five kinds are heard before they attack.
- Shots and hits fit the monster: rockets for the cyberdemon, plasma for the arachnotron, flames for the archvile, shotguns for sergeant, gunner and spider.
- The super shotgun is heard being opened, loaded and shut; the chainsaw starts up; an empty weapon clicks; bursting monsters, a violent end of your own and a new best score have their sounds.
- `test/soak.sh`, a long run that watches memory, open files and the log. A test for the goggles' battery going empty in the middle of a game.
- Releases: a button that starts one (Actions, "Start a release"), notes (`docs/RELEASE_NOTES.md`) and the licence texts.

### Changed
- The game's log stays below about 330 KB, however long the game: its middle is taken out. After ten minutes the regular lines come every 20 instead of every 5 seconds. Both spare the goggles' flash.
- Quiet and loud sounds among the new ones were brought closer together.

### Fixed
- Sounds longer than 1.6 seconds broke off; they fade out now.
- Fast weapons took all eight voices and cut off the monsters. Now they give up their own oldest sound first.

## 3.2.2 - 2026-12-31
Not tested on goggles yet.

### Added
- The mod waits up to three minutes for the drone's video and shows a card meanwhile, instead of giving up after six seconds.
- The logs of five earlier runs are kept and are in the support report. Each log begins with version and time.
- The log tells where the goggles' UI lies in the display, and which part of the slowest picture took how long.

### Changed
- Sound effects are a quarter quieter, on the headphones and in the recording, so that the music comes out more.
- The overlay card is kept in memory instead of in tinkerglass's run directory, which is on the goggles' flash: 6 MB that change with every picture. Pictures that took up to 690 ms are probably due to that.

### Fixed
- DJI's readouts, the menu and the game's readouts could all vanish while the game ran; only the monster was left over the video. The game's display plane and the goggles' UI were at the same place in the display's stack of layers, and the display drops one of two. The UI is moved out of the way now. tinkerglass had the same defect with PC Display (its commit 67a73519).
- The log said "SD card 0" when the recording was switched off and nobody had looked for a card.

## 3.2.1 - 2026-12-30
Ran on goggles for a short test on 2026-12-31.

### Added
- The game's sound is kept as a WAV file on the goggles' SD card while DJI's recorder films, whose videos have no sound (setting "Record game sound", on). A white square in the picture and a beep in the file mark the same moment, to line both up. How to: README, "A video with sound".
- Log line `recording:` with what the mod sees of DJI's recorder.

### Changed
- Internal: mixing is a module of its own (`mixer.c`), used for the headphones and for the file.

### Fixed
- Music was converted to the sound card's rate by repeating samples, which added a faint hiss and roughness. It is interpolated now.
- Log lines of two threads could run into each other.

## 3.2.0 - 2026-12-30
Not tested on goggles yet.

### Added
- Bullets can be dodged: they miss if you fly or turn far enough while the gun is raised ("DODGED").
- Setting "Difficulty": Easy, Normal, Hard.
- The best score of each difficulty is kept and shown at game over.
- The time to the screen is measured on the display plane and used for the look-ahead (setting "Measure display delay", on). The log names it and the screen's pictures per second.

### Changed
- Fast movement: when the picture is too smeared or dark for corners, its shift as a whole is followed. Afterwards a view seen before is looked for sooner.
- Large monsters are drawn with the processor's vector unit; colours differ by at most 2 of 255.
- The look-ahead that is left at a late correction reaches exactly to the moment on the screen.
- Saws show "MELEE" instead of "NO AMMO".

### Fixed
- A score of five or more digits ran into the word "SCORE".

### Removed
- `lab/mod.json`, the manifest of the former Lab variant.

## 3.1.0 - 2026-12-30

One version instead of two: what was tried in the Lab is now part of the mod.
Not tested on goggles yet.

### Added
- Late correction: just before a picture goes out it is moved by what the camera has seen meanwhile (setting "Late correction", on).
- Own display plane: the living monster is shown on a hardware layer and only moved, not drawn again (setting "Own display plane", on). Stops DJI's `dji_arhome` service while the game runs.
- The log names the goggles' battery temperature (from DJI's system log).
- `test/lint.sh`, code rules in `CONTRIBUTING.md`, this changelog.

### Changed
- Each readout is drawn again on its own and only when it changes.
- "LOST" is shown only after half a second without tracking.
- The status on the Home page shows kills and score and is written only when it changes (it is kept on flash).
- Internal: `lab.c` is now `anchor.c`, the log has its own module `report.c`, settings are one table in `settings.c`, `main.c` consists of short functions.

### Fixed
- A game could get stuck with an empty weapon: no ammunition, so no kill, so no pick-up. Now the next weapon comes up.
- Switching off could take more than 3 s with the display plane in use; tinkerglass then kills the program before everything is given back.
- When the media service died, the last picture stayed on the screen while the display plane was given back, and the cause was logged last.
- A display plane that was refused again and again was taken and given back every second.
- After a loss of video the monster could be missing on the display plane until its picture changed.
- With the display plane in use, target lock, fireballs and pick-ups did not follow the late correction.
- Fireballs and pick-ups were shown and hit without the look-ahead that monsters have, so they trailed in fast movement.
- A monster that had come closer jumped back to its old size when an earlier view was recognised.
- Sound: two threads used the counters without a lock, and the game could wait for the music file to be read.
- Regular log lines no longer look like errors in tinkerglass.
- Tests: one that did not compile could be skipped without a message; `tools/compare_golden.sh` did not build since 3.0.0.

### Removed
- The Lab variant and its test tag on the screen; the display planes are no longer listed in the log.
- The search for temperature sensors, which found none on the goggles.

## 3.0.0 - 2026-12-29
- 18 Freedoom monsters built of little cubes, 13 weapons, one after each kill.
- Health, attacking monsters, fireballs, pick-ups, game over and a new game.
- Recorded sounds and music from a file of your own.

## 2.5.1, 2.5.0 - 2026-12-28
- Lab variant with late correction and own display plane, both off by default.

## 2.4.4 - 2026-12-28
- Settings "Display delay", "Soft correction" and "Coarse large monsters"; built for the goggles' processor.

## 2.4.3 - 2026-12-27
- Fixed two timing errors; the log of the previous run is kept.

## 2.4.2 - 2026-12-27
- A newer picture replaces one that waits; the size of monsters is limited; the log names outliers.

## 2.4.1 - 2026-12-27
- Another program's overlay is left alone; the picture is removed at once after a fatal error.

## 2.4.0 - 2026-12-26
- The code is split into modules and documented; behaviour unchanged.

## 2.3.0 - 2026-12-26
- Monsters turn while the drone flies sideways.

## 2.2.0 - 2026-12-26
- Layered sounds with a volume setting; one monster at a time.

## 2.1.0 - 2026-12-26
- Corner tracking, remembered views, look-ahead, a thread for the camera.

## 2.0.0 - 2026-12-25
- Several weapons and stronger monsters, sound on USB audio; one version number for mod and documents.

## 0.2.1, 0.2.0 - 2026-12-25
- Game without markers: the movement is estimated from the camera picture.

## 0.1.0 to 0.1.3 - 2026-12-24 and 2026-12-25
- First versions with printed markers.
