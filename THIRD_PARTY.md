# Material of others in this repository

Blunaa's own code is AGPL-3.0-or-later with the term in `NOTICE`. The files below carry material of others, which stays under its own licence. Written 29.12.2026, last changed 01.01.2027; not legal advice.

`src/pack_data.c` and `src/pack.h` are written by `tools/pack_assets.py` from these sources:

| What | From | Licence |
|---|---|---|
| 18 monsters, effects, pick-ups, four "FD" weapons, all sounds | [Freedoom](https://github.com/freedoom/freedoom), commit 78d68a1 | BSD-3-Clause (below) |
| Pictures of nine weapons as prepared for fr0gOS Live AR | [fr0gzero-Goggle](https://github.com/fr0gzero/fr0gzero-Goggle), branch `fr0g-ar`, commit 794e892 | the repository: MIT (below); the art keeps its own licences (next rows) |
| within those: shotguns, minigun, missile launcher, polaric weapon, SKAG 1337 | Freedoom | BSD-3-Clause |
| within those: lightning gun, railgun | [Xonotic](https://github.com/xonotic/xonotic-data.pk3dir), © the Xonotic contributors, rendered and recoloured by fr0gOS | GPL-2.0-or-later (`LICENSES/XONOTIC.txt`), used here as GPL-3.0 (`LICENSES/GPL-3.0.txt`) |
| within those: chainsaw | "Chainsaw" by loafbrr_1, [OpenGameArt](https://opengameart.org/content/chainsaw) | CC0 |

Code: `src/ui/osd_tap.c` and `src/ui/osd_grid.c` are written here, after the [HUD mod](https://github.com/evan-zubov/tinkerglass-mod-hud) of evan-zubov (AGPL-3.0-or-later), which is based on Pitch Ladder of [tinkerglass](https://github.com/tinkerglass-org/tinkerglass), © 2026 Zuim and contributors (AGPL-3.0-or-later): where in the goggles the messages pass, how they are laid out and how to get in between.

`src/panel.c` (the display's picture) and `src/core.c` (the processor) are written here after [Whoop Gates](https://github.com/Quintin-Online/tinkerglass-mod-whoopgates) by Quintin, version 1.0.0 (AGPL-3.0-or-later), its folders see/picture and fly/run; the names of the display's registers also after tinkerglass, screen.ts of host/core (AGPL-3.0-or-later). The switches in `src/ui/osd_grid.c` and `src/trigger.c`, and the idea of `src/motion.c`, are after fr0g_trigger.c and fr0g_ar_show.c of [fr0gzero-Goggle](https://github.com/fr0gzero/fr0gzero-Goggle), commit 8f0c2c7 (MIT, below).

Ideas, written here without their code: aiming by turning only, the ring that closes, a hit that puts off an attack and kills in a row (`src/game.c`) after the game Lockdown, and `src/check.c` after the quad check, both of [fpvOS ModKit](https://github.com/gehee/fpvOS_modkit), commit 1c2d180 (games MIT, the rest GPL-3.0); `tools/replay.c` after g3ar_replay.c of [g3ar](https://github.com/hambats/g3ar), commit fafe9e5 (MIT). How likely a hit puts a monster off its attack: the numbers are Doom's.

Changes made here: monsters scaled to at most 48 pixels and drawn as cubes; sounds cut to 1.6 s and faded out there, some made louder or quieter; pictures re-coded.

Names of monsters and weapons are those of the Freedoom manual; "sailor" is from its DeHackEd file, "lightning gun" and "railgun" are plain words.

The frog of fr0gOS and its marks are not used. The frame order of the monsters follows `ar_doom.inc` of fr0gOS.

The Xonotic pictures allow GPL version 3; GPL-3.0 and AGPL-3.0 may be combined under section 13 of either licence: the GPL parts stay GPL, the combined program carries the AGPL's network clause.

The names Freedoom, fr0gOS, Xonotic, tinkerglass and DJI are not used to endorse this mod; it is not affiliated with any of them.

## Freedoom licence

```
Copyright © 2001-2027
Contributors to the Freedoom project.  All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

  * Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
  * Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.
  * Neither the name of the Freedoom project nor the names of its
    contributors may be used to endorse or promote products derived from
    this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## fr0gzero-Goggle licence

```
MIT License

Copyright (c) 2022 The HDZero Goggle Project

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
