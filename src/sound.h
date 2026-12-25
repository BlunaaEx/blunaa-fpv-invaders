// SPDX-License-Identifier: AGPL-3.0-or-later
/* Shot tones on a USB sound card (headphones on the goggles' USB-C). Silent without one. */
#ifndef FPV_INVADERS_SOUND_H
#define FPV_INVADERS_SOUND_H

/* starts the player thread; cards: /proc/asound/cards, dir: /dev/snd */
void sound_open(const char *cards, const char *dir);
/* never blocks; a shot while one still plays replaces the waiting one */
void sound_shot(int weapon);
void sound_close(void);
#endif
