// SPDX-License-Identifier: AGPL-3.0-or-later
/* Shot and reload sounds on a USB sound card (headphones on the goggles' USB-C). Silent without one. */
#ifndef FPV_INVADERS_SOUND_H
#define FPV_INVADERS_SOUND_H

/* starts the player thread; cards: /proc/asound/cards, dir: /dev/snd */
void sound_open(const char *cards, const char *dir);
/* what can be played: 0..2 the shot of weapon 0..2 */
enum { SOUND_RELOAD = 3, SOUND_READY, SOUND_COUNT };
/* never blocks; sounds wait their turn, at most three, then the oldest is dropped */
void sound_play(int which);
/* 0 off, 1 low, 2 medium (the start value), 3 high */
void sound_volume(int step);
void sound_close(void);
#endif
