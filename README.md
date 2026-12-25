# Blunaa - FPV Invaders 0.2.1 (alpha)

AR alien shooter for DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) 0.4.0 mod. **Not tested on goggles.**

The workflow builds tinkerglass 0.4.0 with this mod and publishes its web app with GitHub Pages
(Settings → Pages → Source: GitHub Actions). Source of the published app: tinkerglass tag `v0.4.0` plus this repository.

Setup and risks: `docs/`.

## Install (try only, gone after a restart)
1. Open the published app in Chrome or Edge, goggles on USB, **Connect**.
2. More → Developer mode on. Mods → Add or remove mods, tick **Blunaa - FPV Invaders**.
3. **Just try it (until restart)**. Do not press Install.

## Play
- Small test card for 3 seconds, then the game. No markers, no remote control.
- Up to three aliens appear at random. Their place is kept by estimating the camera's movement from the picture, so they **can drift**; after flips or in dark or plain surroundings the place is lost.
- Shooting is automatic when the crosshair rests on an alien. 8 shots, then it reloads by itself.
- HUD: tracking light (green TRACK, red LOST), aliens, weapon and score, ammunition. Red marks at the edge point to aliens outside the picture.
- **Download report** in the app (before restarting the goggles) includes the game's log: frames, tracked frames, time per frame, and which sound devices the goggles show (for a later sound feature; no sound yet).

The marker mode of 0.1.3 is in the git history (commit "0.1.3: ...").

## Public release (not done yet)
1. Repository → About → add the topic `tinkerglass-mod`.
2. Push a tag `v<version of mod.json>` (GitHub Desktop: History → Create Tag, then Push). Do not create the release by hand: `release.yml` creates it.
3. Built with tinkerglass SDK 1.9.0 (main), so it installs with `dev.tinkerglass.org` or a later tinkerglass release, not with 0.4.0.
4. Listed as trusted only after a review in [tinkerglass-mods](https://github.com/tinkerglass-org/tinkerglass-mods).

## Tests
    TG=<tinkerglass 0.4.0 checkout> ./test/run.sh

Needs gcc or clang, python3 and `pdftoppm`; with node and the checkout's packages installed, `mod.json` is also checked by tinkerglass. They run on every push and pull request. Everything runs on the computer: **no Android build and no goggles are tested by them.** New code comes with a test.

## Credits and licences
- © 2026 Blunaa ([BlunaaEx](https://github.com/BlunaaEx)). AGPL-3.0-or-later (`LICENSE`) with an attribution term under section 7(b) (`NOTICE`): keep the name Blunaa and the GitHub user.
- Contributions: `CONTRIBUTING.md`.
- `src/drone.c`, `src/mdc.c`, `src/mdc.h`: unchanged from tinkerglass `mods/screencast`, AGPL-3.0-or-later
- `test/test_drone.c`: adapted from tinkerglass `mods/screencast/test/drone_test.c`, AGPL-3.0-or-later
- `src/ar_tags.*`, `src/ar_codes.inc` (not used since 0.2.1): unchanged from [fr0gzero-Goggle](https://github.com/fr0gzero/fr0gzero-Goggle/tree/fr0g-ar), MIT (`LICENSE-MIT-hdzero`)
- `docs/marker_A4.pdf` (not used since 0.2.1): from [fr0gOS](https://github.com/fr0gzero/fr0gOS) (GPL-3.0)
- Idea: fr0gOS Live AR by FR0GZERO. Not affiliated with fr0gzero, tinkerglass or DJI.
