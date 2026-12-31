// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the music file, its conversion to another rate, the effects, the limit. */
#include <math.h>
#include <stdlib.h>
#include <unistd.h>
#include "mixer.c"
#include "wav.h"

#define N 1024

static mix_music music;
static int32_t sum[2 * N];
static int16_t out[2 * N];

static void mix(int rate, int gain) {
    memset(sum, 0, sizeof sum);
    assert(music_add(&music, sum, N, rate, gain));
    mix_limit(sum, out, N, 2, 32767);
}

static void test_files(void) {
    assert(music_open(&music, NULL) == 0 && music_open(&music, "nothing.wav") == 0);
    assert(!music_seconds(&music) && music_add(&music, sum, N, 48000, 100)); /* no file: silence */
    put("bad.wav", "this is no sound at all", 23);
    assert(music_open(&music, "bad.wav") == -1 && !music.f);
    wav("bad.wav", 3, 2, 16, 44100, 10, 1);
    assert(music_open(&music, "bad.wav") == -1);
    wav("bad.wav", 1, 6, 16, 44100, 10, 1);
    assert(music_open(&music, "bad.wav") == -1);
    wav("bad.wav", 1, 2, 24, 44100, 10, 1);
    assert(music_open(&music, "bad.wav") == -1);
    wav("m.wav", 1, 2, 16, 8000, 12000, 5);
    assert(music_open(&music, "m.wav") == 1 && music_seconds(&music) == 1);
    /* mixed at twice the rate, over and over */
    wav("m.wav", 1, 1, 16, 24000, 100, 16000);
    assert(music_open(&music, "m.wav") == 1 && music.rate == 24000 && music.channels == 1 &&
           music.len == 200);
    mix(48000, 4000);
    for (int i = 0; i < 2 * N; i++) assert(out[i] == 16000 * 4000 / 32768);
    assert(music.loops == 5);
    music_close(&music);
}

/* a file shorter than its header says is played as far as it goes; one that is gone ends */
static void test_short(void) {
    wav("m.wav", 1, 1, 16, 48000, 3000, 1000);
    assert(truncate("m.wav", 2000) == 0);
    assert(music_open(&music, "m.wav") == 1 && music.len == 6000);
    for (int i = 0; i < 5; i++) mix(48000, 32768);
    assert(out[0] == 1000 && out[2 * N - 1] == 1000 && music.loops >= 4);
    assert(truncate("m.wav", 57) == 0);
    memset(sum, 0, sizeof sum);
    bool ok = true;
    for (int i = 0; i < 10 && ok; i++) ok = music_add(&music, sum, N, 48000, 32768);
    assert(!ok && !music.f);
}

/* A tone keeps its pitch and shape at another rate, also across the seam of the loop and the ends of
 * what is read ahead. */
static void test_rate(void) {
    enum { LEN = 44100 }; /* one second: 441 whole turns */
    static int16_t tone[LEN * 2];
    for (int channels = 1; channels <= 2; channels++) {
        wav("tone.wav", 1, channels, 16, 44100, 0, 0);
        FILE *f = fopen("tone.wav", "r+b");
        for (int i = 0; i < LEN; i++)
            for (int c = 0; c < channels; c++)
                tone[i * channels + c] =
                    (int16_t)lrint((c ? -1 : 1) * 20000 * sin(2 * M_PI * 441 * i / 44100.));
        const uint32_t bytes = (uint32_t)(LEN * channels * 2);
        fseek(f, -4, SEEK_END);
        fwrite(&bytes, 4, 1, f);
        fwrite(tone, 1, bytes, f);
        fclose(f);
        assert(music_open(&music, "tone.wav") == 1 && music.channels == channels);
        const double step = floor(44100 * 65536. / 48000) / 65536; /* 3 millionths too slow */
        double worst = 0;
        long at = 0;
        for (int k = 0; k < 100; k++) { /* over two seconds */
            mix(48000, 32768);
            for (int i = 0; i < N; i++, at++) {
                const double should = 20000 * sin(2 * M_PI * 441 * (double)at * step / 44100.);
                worst = fmax(worst, fabs(out[2 * i] - should));
                assert(out[2 * i + 1] == out[2 * i] ||
                       (channels == 2 && abs(out[2 * i + 1] + out[2 * i]) <= 2));
            }
        }
        assert(music.loops == 2);
        assert(worst < 200); /* 1 %; holding each sample instead would give 1260 */
        /* going to a place, as the recording does */
        music_seek(&music, (uint32_t)(channels * 2 * 25 + 1));
        assert(music_at(&music) == (uint32_t)(channels * 2 * 25));
        mix(44100, 32768);
        assert(abs(out[0] - 20000) <= 1); /* the top of the wave */
        music_seek(&music, bytes + 100);
        assert(music_at(&music) == 0);
    }
    music_close(&music);
    music_seek(&music, 5); /* no file: nothing happens */
}

static void test_effects(void) {
    static mix_effects e;
    static int16_t half[2 * N];
    assert(!effects_heard(&e));
    for (int gain = 20; gain <= 40; gain *= 2) {
        effects_stop(&e);
        effects_start(&e, PK_S_SHOTGUN, 0);
        assert(effects_heard(&e));
        memset(sum, 0, sizeof sum);
        effects_add(&e, sum, N, 48000, gain);
        mix_limit(sum, out, N, 1, 32767);
        int top = 0;
        for (int i = 0; i < N; i++) top = abs(out[i]) > top ? abs(out[i]) : top;
        assert(top > 0 && top <= 128 * gain);
        if (gain == 20)
            memcpy(half, out, sizeof out);
        else
            for (int i = 0; i < N; i++) assert(out[i] == 2 * half[i]);
    }
    /* from the side: the near ear hears it as from the middle, the far ear less but never nothing */
    static int32_t middle[2 * N];
    for (int side = 0; side <= 100; side += 25)
        for (int way = -1; way <= 1; way += 2) {
            effects_stop(&e);
            effects_start(&e, PK_S_SHOTGUN, side * way);
            memset(sum, 0, sizeof sum);
            effects_add(&e, sum, N, 48000, 60);
            if (!side) memcpy(middle, sum, sizeof middle);
            const int far = way > 0 ? 0 : 1;
            double full = 0, less = 0;
            for (int i = 0; i < N; i++) {
                assert(sum[2 * i + !far] == middle[2 * i]);
                full += abs(middle[2 * i]);
                less += abs(sum[2 * i + far]);
            }
            assert(fabs(less / full - (1 - .625 * side / 100)) < .01);
        }
    /* a voice ends with its clip */
    for (int i = 0; i < 200; i++) effects_add(&e, sum, N, 48000, 1);
    assert(!effects_heard(&e));
    /* more sounds than voices: the oldest makes way */
    const unsigned before = e.played;
    for (int i = 0; i < MIX_VOICES + 2; i++) effects_start(&e, i, 0);
    assert(e.stolen == 2 && e.played == before + MIX_VOICES + 2);
    for (int i = 0; i < MIX_VOICES; i++) assert(e.v[i].sound >= 2);
    /* but a fast gun only cuts off itself, never the older cry of a monster */
    effects_stop(&e);
    effects_start(&e, PK_S_SEE_BARON, 0);
    for (int i = 0; i < 5 * MIX_VOICES; i++) effects_start(&e, PK_S_LIGHTNING, 0);
    int cries = 0;
    for (int i = 0; i < MIX_VOICES; i++) cries += e.v[i].used && e.v[i].sound == PK_S_SEE_BARON;
    assert(cries == 1);
    effects_start(&e, PK_S_DIE_BARON, 0); /* and makes room for the next one */
    for (int i = 0; i < 5 * MIX_VOICES; i++) effects_start(&e, PK_S_LIGHTNING, 0);
    for (int i = 0; i < MIX_VOICES; i++) cries += e.v[i].used && e.v[i].sound == PK_S_DIE_BARON;
    assert(cries == 2);
    effects_stop(&e);
    for (int i = 0; i < MIX_VOICES; i++) effects_start(&e, PK_S_BOOM, 0);
    /* loud ones together stay within the limit */
    memset(sum, 0, sizeof sum);
    effects_add(&e, sum, N, 48000, 80);
    mix_limit(sum, out, N, 2, 14000);
    int top = 0;
    for (int i = 0; i < 2 * N; i++) top = abs(out[i]) > top ? abs(out[i]) : top;
    assert(top == 14000);
    /* every clip is short and can be heard, does not begin or break off with a bang, and none is so
     * much louder than the others that it hurts in headphones */
    for (int i = 0; i < PK_SOUNDS; i++) {
        const pk_clip *c = &PK_CLIPS[i];
        assert(c->rate >= 8000 && c->len > 0 && c->len <= c->rate * 2);
        const uint32_t part = c->rate / 20;
        double loudest = 0;
        for (uint32_t at = 0; at < c->len; at += part) {
            double power = 0;
            for (uint32_t k = at; k < at + part && k < c->len; k++)
                power += (PK_PCM[c->at + k] - 128.0) * (PK_PCM[c->at + k] - 128.0);
            if (sqrt(power / part) > loudest) loudest = sqrt(power / part);
        }
        assert(loudest >= 24 && loudest < 105);
        /* cut to the longest length allowed: faded out */
        if (c->len == (uint32_t)(c->rate * 1.6))
            for (uint32_t k = c->len - 3; k < c->len; k++) assert(abs(PK_PCM[c->at + k] - 128) <= 2);
    }
}

int main(void) {
    test_files();
    test_short();
    test_rate();
    test_effects();
    puts("mixer: music file, change of rate, loop, effects and limit ok");
    return 0;
}
