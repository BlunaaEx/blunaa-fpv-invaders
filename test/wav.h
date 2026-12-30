// SPDX-License-Identifier: AGPL-3.0-or-later
/* For the sound tests: writes files, among them WAV files of one value. */
#ifndef TEST_WAV_H
#define TEST_WAV_H
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static inline void put(const char *path, const void *data, size_t n) {
    FILE *f = fopen(path, "wb");
    assert(f);
    assert(fwrite(data, 1, n, f) == n);
    fclose(f);
}

/* a WAV file of `n` sample pairs, all of value v, with a chunk of odd length before the data */
static inline void wav(const char *path, int kind, int channels, int bits, int rate, int n, int16_t v) {
    static uint8_t b[60000];
    const int bytes = n * channels * 2;
    size_t at = 0;
#define W16(x) (b[at++] = (uint8_t)(x), b[at++] = (uint8_t)((x) >> 8))
#define W32(x) (W16((x) & 0xFFFF), W16((uint32_t)(x) >> 16))
#define TAG(t) (memcpy(b + at, t, 4), at += 4)
    TAG("RIFF");
    W32(36 + 12 + bytes);
    TAG("WAVE");
    TAG("LIST");
    W32(3);
    b[at++] = 1;
    b[at++] = 2;
    b[at++] = 3;
    b[at++] = 0;
    TAG("fmt ");
    W32(16);
    W16(kind);
    W16(channels);
    W32(rate);
    W32(rate * channels * 2);
    W16(channels * 2);
    W16(bits);
    TAG("data");
    W32(bytes);
    for (int i = 0; i < n * channels; i++) W16(v);
    put(path, b, at);
}
#undef W16
#undef W32
#undef TAG
#endif
