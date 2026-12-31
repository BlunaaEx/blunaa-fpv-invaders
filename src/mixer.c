// SPDX-License-Identifier: AGPL-3.0-or-later
/* See mixer.h. */
#include "mixer.h"
#include <string.h>

/* ---- effects ----------------------------------------------------------------------------------- */

/* The voice for one more `which`: a free one. With all in use a fast gun, which fires again long
 * before its sound has ended, takes its own oldest voice, so that it does not cut off the others. */
static int voice_for(const mix_effects *e, int which) {
    int oldest = 0, own = -1, owned = 0;
    for (int i = 0; i < MIX_VOICES; i++) {
        if (!e->v[i].used) return i;
        if (e->v[i].age < e->v[oldest].age) oldest = i;
        if (e->v[i].sound != which) continue;
        owned++;
        if (own < 0 || e->v[i].age < e->v[own].age) own = i;
    }
    return owned >= 2 ? own : oldest;
}

#define FAR_EAR 160 /* of 256: how much less it hears of a sound all the way on the other side */

void effects_start(mix_effects *e, int which, int side) {
    const int slot = voice_for(e, which);
    if (e->v[slot].used) e->stolen++;
    e->v[slot].sound = which;
    e->v[slot].left = 256 - (side > 0 ? FAR_EAR * side / 100 : 0);
    e->v[slot].right = 256 - (side < 0 ? FAR_EAR * -side / 100 : 0);
    e->v[slot].pos = 0;
    e->v[slot].used = true;
    e->v[slot].age = ++e->age;
    e->played++;
}

void effects_stop(mix_effects *e) { memset(e->v, 0, sizeof e->v); }

bool effects_heard(const mix_effects *e) {
    for (int i = 0; i < MIX_VOICES; i++)
        if (e->v[i].used) return true;
    return false;
}

void effects_add(mix_effects *e, int32_t *sum, int n, int rate, int gain) {
    for (int v = 0; v < MIX_VOICES; v++) {
        if (!e->v[v].used) continue;
        const pk_clip *c = &PK_CLIPS[e->v[v].sound];
        const uint64_t by = ((uint64_t)c->rate << 32) / (unsigned)rate;
        for (int i = 0; i < n; i++, e->v[v].pos += by) {
            const uint32_t at = (uint32_t)(e->v[v].pos >> 32);
            if (at >= c->len) {
                e->v[v].used = false;
                break;
            }
            const int x = (PK_PCM[c->at + at] - 128) * gain;
            sum[2 * i] += x * e->v[v].left / 256;
            sum[2 * i + 1] += x * e->v[v].right / 256;
        }
    }
}

/* ---- the music file ---------------------------------------------------------------------------- */

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

void music_close(mix_music *m) {
    if (m->f) fclose(m->f);
    memset(m, 0, sizeof *m);
}

int music_open(mix_music *m, const char *path) {
    music_close(m);
    FILE *f = path ? fopen(path, "rb") : NULL;
    if (!f) return 0;
    uint8_t h[12], fmt[16];
    int ok = fread(h, 1, 12, f) == 12 && !memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVE", 4), known = 0;
    while (ok && fread(h, 1, 8, f) == 8) {
        const uint32_t len = le32(h + 4);
        if (!memcmp(h, "fmt ", 4) && len >= 16) {
            if (fread(fmt, 1, 16, f) != 16) break;
            const int kind = fmt[0] | fmt[1] << 8, bits = fmt[14] | fmt[15] << 8;
            m->channels = fmt[2] | fmt[3] << 8;
            m->rate = (int)le32(fmt + 4);
            known = kind == 1 && bits == 16 && (m->channels == 1 || m->channels == 2) && m->rate >= 8000 &&
                    m->rate <= 96000;
            if (fseek(f, (long)len - 16 + (long)(len & 1), SEEK_CUR)) break;
        } else if (!memcmp(h, "data", 4)) {
            if (!known || len < 4) break;
            m->f = f;
            m->from = ftell(f);
            m->len = m->left = len;
            return 1;
        } else if (fseek(f, (long)len + (long)(len & 1), SEEK_CUR))
            break;
    }
    fclose(f);
    memset(m, 0, sizeof *m);
    return -1;
}

unsigned music_seconds(const mix_music *m) {
    return m->f ? m->len / ((unsigned)m->rate * (unsigned)m->channels * 2u) : 0;
}

uint32_t music_at(const mix_music *m) { return m->len - m->left; }

void music_seek(mix_music *m, uint32_t at) {
    if (!m->f) return;
    const uint32_t pair = (uint32_t)m->channels * 2;
    at = at < m->len ? at - at % pair : 0;
    /* a position that cannot be reached shows at the next reading */
    (void)fseek(m->f, m->from + (long)at, SEEK_SET);
    m->left = m->len - at;
    m->at = m->have = 0;
    m->frac = 0;
    m->primed = false;
}

/* The next sample pair of the file, again from the start at its end; false: it cannot be read. */
static bool pair_next(mix_music *m, int16_t out[2]) {
    const uint32_t n = (uint32_t)m->channels * 2;
    if (m->have - m->at < n) {
        const size_t whole = sizeof m->chunk - sizeof m->chunk % n;
        m->at = 0;
        m->have = m->left < n ? 0 : fread(m->chunk, 1, m->left < whole ? m->left : whole, m->f);
        if (m->have < n) { /* the end, or a file shorter than its header says */
            if (fseek(m->f, m->from, SEEK_SET)) return false;
            m->left = m->len;
            m->have = fread(m->chunk, 1, m->left < whole ? m->left : whole, m->f);
            if (m->have < n) return false;
            m->loops++;
        }
    }
    const uint8_t *b = m->chunk + m->at;
    out[0] = (int16_t)(b[0] | b[1] << 8);
    out[1] = n == 4 ? (int16_t)(b[2] | b[3] << 8) : out[0];
    m->at += n;
    m->left -= n;
    return true;
}

bool music_add(mix_music *m, int32_t *sum, int n, int rate, int gain) {
    if (!m->f) return true;
    const uint32_t by = (uint32_t)(((uint64_t)m->rate << 16) / (unsigned)rate);
    bool ok = m->primed || (pair_next(m, m->now) && pair_next(m, m->next));
    m->primed = true;
    for (int i = 0; ok && i < n; i++) {
        for (int c = 0; c < 2; c++) { /* on the straight line between the two samples */
            const int x = m->now[c] + (m->next[c] - m->now[c]) * (int)(m->frac >> 1) / 32768;
            sum[2 * i + c] += x * gain / 32768;
        }
        for (m->frac += by; ok && m->frac >= 65536; m->frac -= 65536) {
            memcpy(m->now, m->next, sizeof m->now);
            ok = pair_next(m, m->next);
        }
    }
    if (!ok) music_close(m);
    return ok;
}

/* ---- out --------------------------------------------------------------------------------------- */

void mix_limit(const int32_t *sum, int16_t *out, int n, int channels, int most) {
    for (int i = 0; i < n; i++) {
        for (int c = 0; c < channels; c++) {
            const int x = channels == 1 ? (sum[2 * i] + sum[2 * i + 1]) / 2 : sum[2 * i + c];
            out[i * channels + c] = (int16_t)(x > most ? most : x < -most ? -most : x);
        }
    }
}
