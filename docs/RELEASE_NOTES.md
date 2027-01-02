**Blunaa - FPV Invaders 4.1.0**: an AR monster shooter for DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod. Monsters appear in the drone's live picture and stay where they are while you fly.

> [!WARNING]
> **Alpha. This version has passed its tests on the computer but has not run on goggles yet.** In 3.2.1, which did, the goggles' readouts and menu could vanish while the game ran. That is corrected since 3.2.2, but not yet confirmed on goggles. Use it first as a try, on the table, without propellers.

> [!CAUTION]
> **Flashing pictures.** They can trigger seizures in people with photosensitive epilepsy. Anyone who has ever had one from flickering light should not play, or ask a doctor first. The setting "Fewer flashes" takes most of it away; it is not a medical safeguard.

## What you need
- DJI Goggles 3 with firmware **01.00.1600**. Do not update them: 01.00.1700 is not supported by tinkerglass 0.4.0.
- A drone that sends video (tried with a DJI O4 air unit).
- A computer with Chrome or Edge and a USB cable. For sound in the goggles: a USB-C sound adapter.

## Install
**With tinkerglass 0.4.0, the current version:** nothing from the list of files below. Open **https://blunaaex.github.io/blunaa-fpv-invaders/app/**, connect the goggles, switch Developer mode on, tick *Blunaa - FPV Invaders v4.1.0* and choose **Just try it (until restart)**. How to keep it on the goggles, and what to know before: [README](https://github.com/BlunaaEx/blunaa-fpv-invaders/tree/v4.1.0#install).

**`tinkerglass-mod.zip`** is for `dev.tinkerglass.org` and for tinkerglass versions after 0.4.0. **Those install for good, there is no try any more.**

The page above always has the newest state of the repository, which can be newer than this release. The version is in the mod's name.

## What is in it
- 18 kinds of monsters from easy to hard, 13 weapons, three levels of difficulty with a best score each.
- New in 4.1.0:
  - Aim by turning only, so that you can shoot while hovering. The sight finds the height by itself (setting "Aim").
  - A ring shows when a monster is about to attack, and a hit can stop it.
  - Kills in a row without being hit count up to five times. The highest scores begin anew.
  - At the start the game says which flight data are missing in the flight controller's OSD.
- New in 4.0.0:
  - Shoot and change the weapon with switches of your radio, if you like: [README](https://github.com/BlunaaEx/blunaa-fpv-invaders/tree/v4.1.0#shooting-with-a-switch-of-your-radio).
  - The game measures whether DJI's media service or the display has a picture earlier, and takes that one. Following and drawing come first on the processor. Both are meant to keep the monsters closer to their place in fast movement.
- New in 3.6.0:
  - Monsters keep to the piece of ground they stand on, also when the drone flies sideways, forward or up.
  - They walk a few steps, turn step by step, are seen from the side, and are in the light of the video. What flies has a shadow too.
- New in 3.5.0:
  - Monsters stand on the ground: feet below the horizon, with a shadow. The three kinds that fly are above it.
  - They lean with the ground when the drone rolls and keep their height when it tilts, if the flight controller's OSD (Betaflight) shows pitch and roll. How to switch that on: [README](https://github.com/BlunaaEx/blunaa-fpv-invaders/tree/v4.1.0#drone-tilt-monsters-that-stand-on-the-ground).
- New in 3.4.0:
  - Rounds that get harder, results at game over, sounds from the side where the monster is, hits that are felt.
  - Nothing can hit you while the game has lost the picture.
  - The setting "Fewer flashes".
  - After a crash the log says where it happened.
- Music of your own (WAV file, uploaded in the app). None is included.
- The game's sound as a WAV file beside DJI's video recording, to be joined afterwards.

All changes: [CHANGELOG](https://github.com/BlunaaEx/blunaa-fpv-invaders/blob/v4.1.0/CHANGELOG.md).

## Safety
- The game covers part of the picture and draws your eyes away from flying. In flight only where nobody can be hurt, with a spotter, and as your local rules allow.
- If DJI's readouts are missing: land, switch the game off, and switch "Own display plane" off in its settings.
- Since 3.5.0 a small part of the mod runs inside the goggles' user interface, also while the game is off. If it made that crash, tinkerglass would start it again and, after three crashes in two minutes, go back to DJI's own.
- The switches for shooting must do nothing else on your drone: no arming, no flight mode.
- The mod sends nothing to the drone. While it runs it stops DJI's service `dji_arhome` and uses its display plane; it starts the service again at the end. What else that service does is not documented.
- tinkerglass and this mod are not made or supported by DJI and may void your warranty. The goggles have no known way to be reflashed. No liability, see sections 15 and 16 of the licence.
- Turn the volume down before putting headphones on.

## Not known yet
- Whether the recording with sound works on goggles, and whether sound and picture stay together in long videos.
- How warm the goggles get in a long game.
- Whether the display's picture and the turn on the processor work there as they do in Whoop Gates, which they come from. Both have a setting ("Picture from", "Come first").
- Whether the radio's switches arrive.
- Whether pitch and roll arrive there, and how much better the monsters keep their place with them.
- Monsters can drift, above all in the dark, before plain walls and in very fast turns.

## Licences
AGPL-3.0-or-later with an attribution term (`NOTICE`). Pictures and sounds come from Freedoom (BSD-3-Clause), fr0gzero-Goggle (MIT), Xonotic (GPL-2.0-or-later) and loafbrr_1 (CC0). All texts are in **`licences.zip`**; the source code is this repository at the tag `v4.1.0`. Not affiliated with DJI, tinkerglass, fr0gzero, Freedoom or Xonotic.

Something does not work? In the app: **Download report** before restarting the goggles, and open an [issue](https://github.com/BlunaaEx/blunaa-fpv-invaders/issues). The report also holds logs of tinkerglass and other mods; look through it before you attach it.
