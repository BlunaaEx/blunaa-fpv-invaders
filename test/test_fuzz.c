// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host test: whatever is in the files the game reads, it neither crashes nor believes nonsense: the
 * uploaded music, the settings, the best scores, the lists of the kernel, what the display says about
 * its picture, DJI's system log, the flight controller's OSD messages and the notes about them.
 *
 * Good files are damaged at random, the same way in every run; the sanitizers watch. The same check
 * works with libFuzzer, which looks for new paths by itself:
 *   TG=... FUZZ=60 sh test/fuzz.sh     for 60 seconds
 */
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "best.h"
#include "panel.h"
#include "settings.h"
#include "source.h"
#include "ui/osd_tap.h"
#include "report.h"
#include "layers.c"
#include "sound.c"

void vlog(const char *fmt, ...) { (void)fmt; }
int stopping(void) { return 1; }
uint64_t now_us(void) { return 1000000; }
source_state source_report(void) { return (source_state){ 0 }; }
int camera_tid(void) { return 0; }
void anchor_report(void) {}
const char *env_or(const char *name, const char *fallback) { return fallback; }
void probe_audio(const char *cards, const char *dir) {}

static const char FILE_NAME[] = "fuzz.bin";

static void music_file(void) {
    static mix_music m;
    static int32_t sum[2 * PERIOD];
    if (music_open(&m, FILE_NAME) != 1) {
        assert(!m.f);
        return;
    }
    assert(m.rate >= 8000 && m.rate <= 96000 && (m.channels == 1 || m.channels == 2) && m.len >= 4);
    (void)music_seconds(&m);
    for (int i = 0; i < 6 && m.f; i++) {
        memset(sum, 0, sizeof sum);
        (void)music_add(&m, sum, PERIOD, i % 2 ? 44100 : 48000, 32768);
        for (int k = 0; k < 2 * PERIOD; k++) assert(sum[k] >= -32768 && sum[k] <= 32767);
        assert(!m.f || music_at(&m) <= m.len);
        if (i == 3 && m.f) music_seek(&m, m.len / 3 * 2 + 1);
    }
    music_close(&m);
}

static void settings_file(void) {
    settings s;
    settings_read(&s, FILE_NAME);
    assert(s.lens >= -20 && s.lens <= 20 && s.display_delay >= 0 && s.display_delay <= 80);
    assert(s.volume >= 0 && s.volume <= 3 && s.difficulty >= 0 && s.difficulty <= 2);
    assert(s.record >= 0 && s.record <= 2 && (s.monster_size == 50 || s.monster_size == 100));
    assert(s.turning >= -1 && s.turning <= 1 && (s.calm == 0 || s.calm == 1));
    assert(s.camera_angle >= 0 && s.camera_angle <= 60 && (s.tilt == 0 || s.tilt == 1));
}

static void best_file(void) {
    unsigned best[G_LEVELS];
    best_read(FILE_NAME, best);
    for (int i = 0; i < G_LEVELS; i++) assert(best[i] <= 999999999u);
}

static void plane_list(void) {
    layers_start(".", FILE_NAME);
    assert(layers_ui() >= -1);
    unsigned long pictures = 7;
    if (report_shown(FILE_NAME, &pictures)) return;
}

static void card_list(void) { (void)usb_card(FILE_NAME); }

static void system_log(void) {
    int tenths = 0;
    (void)report_battery(FILE_NAME, &tenths);
}

/* messages one after the other, each with its length before it */
static void osd_messages(void) {
    static osd_grid g;
    uint8_t d[8192];
    FILE *f = fopen(FILE_NAME, "rb");
    assert(f);
    const size_t n = fread(d, 1, sizeof d, f);
    fclose(f);
    memset(&g, 0, sizeof g);
    uint64_t now = 1;
    for (size_t at = 0; at < n; now += 40000) {
        uint32_t len = d[at++];
        if (len > n - at) len = (uint32_t)(n - at);
        uint8_t *exact = malloc(len ? len : 1); /* so that a step too far is noticed */
        memcpy(exact, d + at, len);
        (void)osd_feed(&g, exact, len, now);
        free(exact);
        at += len;
        const tilt_note *t = &g.note;
        assert(t->pitch >= -1800 && t->pitch <= 1800 && t->roll >= -1800 && t->roll <= 1800);
        assert(t->heading >= 0 && t->heading < 360 && t->has < 2 * TILT_GUNS);
        assert(!t->messages || tilt_sane(t, now)); /* the game would believe it */
    }
}

/* any text for both: a picture comes out only if it can be one */
static void display_texts(void) {
    static char text[8192];
    FILE *f = fopen(FILE_NAME, "rb");
    assert(f);
    text[fread(text, 1, sizeof text - 1, f)] = 0;
    fclose(f);
    panel_video v;
    if (panel_parse(text, text, &v)) {
        assert(v.w >= 64 && v.w <= 4096 && v.h >= 64 && v.h <= 4096 && !(v.w & 1) && !(v.h & 1));
        assert(v.stride >= v.w && v.uv_stride >= v.w && v.stride <= 8192 && v.uv_stride <= 8192 && v.y &&
               v.uv);
        (void)panel_is_memory(text, v.y, (uint64_t)v.stride * (uint64_t)v.h);
    }
    if (panel_is_memory(text, 0x1000, 4096)) assert(strstr(text, " : System RAM"));
}

/* a datagram from anybody */
static void note_of_anybody(void) {
    tilt_note n;
    FILE *f = fopen(FILE_NAME, "rb");
    assert(f);
    const bool whole = fread(&n, 1, sizeof n, f) == sizeof n;
    fclose(f);
    if (!whole || !tilt_sane(&n, 1000000)) return;
    assert(n.pitch >= -1800 && n.pitch <= 1800 && n.roll >= -1800 && n.roll <= 1800);
    assert(n.heading >= 0 && n.heading < 360 && abs(n.trigger) <= 1250 && abs(n.guns) <= 1250);
}

typedef struct {
    void (*read)(void);
    const char *good; /* NULL: a short WAV file */
} target;
static const target TARGET[] = {
    { music_file, NULL },
    { settings_file,
      "predict=1\nlens=-7\ndisplay_delay=25\nvolume=High\ndifficulty=Hard\nrecord=With the DVR\n"
      "monster_size=Whole picture\nturning=Away\ncalm=true\nunknown=3\n" },
    { best_file, "easy 1200\nnormal 999999999\nhard 7\n" },
    { plane_list,
      "VOP 0 - vop_lcdc0:\n\tplane 5 - gfx0:\n\t\tstatus   : user enabled, actually enabled, src: "
      "offline\n\t\tframe cnt: 7,\n\t\ttotal repeat: 9\n\t\tblending : pos: 0-0, order: 2, alpha: "
      "pixel, alg: 0\n\tplane 6 - gfx1:\n" },
    { card_list, " 0 [board          ]: simple - board\n                      board\n 1 [Device         ]: "
                 "USB-Audio - USB Audio Device\n" },
    { osd_messages,
      "\x01\x02\x0A\x03\x08\x05\x01\x15 02.2\x0A\x03\x09\x05\x01\x14-10.1\x08\x03\x01\x19\x01\x62"
      "090\x05\x03\x08\x0A\x01"
      "7\x01\x04\x09\x03\x0C\x20\x01-1000\x09\x03\x0D\x20\x01-1000\x09\x03\x0E\x20\x01 1000"
      "\x09\x03\x0F\x20\x01 1000" },
    { display_texts,
      "=====vop_id: 0=====\n{\n\t\t\"video_res_vsize\" : 1080 ,\n\t\t\"video_res_hsize\" : 1440 ,\n"
      "\t\t\"video_rd_y_y_addr_addr\" : 51205888 ,\n\t\t\"video_rd_u_u_addr_addr\" : 51309568 ,\n"
      "\t\t\"video_y_stride_stride\" : 1536 ,\n\t\t\"video_uv_stride_stride\" : 1536 ,\n"
      "\t\t\"video_crop_en\" : 1 ,\n\t\t\"video_crop_hoffset\" : 100 ,\n\t\t\"video_crop_voffset\" : 60 ,\n"
      "\t\t\"video_crop_size_h\" : 1200 ,\n\t\t\"video_crop_size_v\" : 900 ,\n}\n"
      "VOP 0 - vop_lcdc0:\n\tplane 4 - video:\n\t\tstatus   : user enabled, actually enabled, src: offline\n"
      "\t\tframe    : res: 1440x1080, fmt: yuv420sp-8, idx: 1\n\tplane 5 - gfx0:\n"
      "00000000-3b9fffff : System RAM\n" },
    { note_of_anybody, "" }, /* see main */
    { system_log, "x\nbat: real_soc:97,volt:7900,temperature:250,cur:12\ny real_soc:96,temperature:-31,\n" },
};
#define TARGETS (int)(sizeof TARGET / sizeof *TARGET)

static void try_with(int which, const uint8_t *data, size_t n) {
    const int fd = open(FILE_NAME, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(fd >= 0 && write(fd, data, n) == (ssize_t)n);
    close(fd);
    TARGET[which].read();
}

#ifdef LIBFUZZER
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t n) {
    if (n) try_with(data[0] % TARGETS, data + 1, n - 1);
    return 0;
}
#else
static uint32_t rng = 20261231;
static uint32_t roll(uint32_t below) {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng % below;
}

static size_t wav(uint8_t *out) {
    static const uint8_t HEAD[] = { 'R', 'I', 'F', 'F', 0,   5,   0,   0,   'W', 'A', 'V',  'E',  'f', 'm',
                                    't', ' ', 16,  0,   0,   0,   1,   0,   2,   0,   0x22, 0x56, 0,   0,
                                    0,   0,   0,   0,   4,   0,   16,  0,   'L', 'I', 'S',  'T',  4,   0,
                                    0,   0,   'a', 'b', 'c', 'd', 'd', 'a', 't', 'a', 0xD0, 4,    0,   0 };
    memcpy(out, HEAD, sizeof HEAD);
    for (size_t i = 0; i < 1232; i++) out[sizeof HEAD + i] = (uint8_t)(i * 37);
    return sizeof HEAD + 1232;
}

/* one to four small damages, mostly near the beginning, where the headers are */
static size_t damage(uint8_t *d, size_t n, size_t room) {
    static const uint32_t NASTY[] = { 0,    1,          2,          3,          0x7F,      0x80,
                                      0xFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFFFFF0 };
    for (uint32_t k = roll(4) + 1; k && n > 4; k--) {
        const size_t at = roll(3) ? roll((uint32_t)(n < 64 ? n : 64)) : roll((uint32_t)n);
        switch (roll(7)) {
        case 0: d[at] ^= (uint8_t)(1u << roll(8)); break;
        case 1: d[at] = (uint8_t)roll(256); break;
        case 2: n = at + 1; break; /* cut off */
        case 3:                    /* a number that is a limit somewhere */
            if (at + 4 <= n) memcpy(d + at, &NASTY[roll(sizeof NASTY / sizeof *NASTY)], 4);
            break;
        case 4: /* a part left out */
        {
            const size_t len = roll(20) + 1;
            if (at + len < n) {
                memmove(d + at, d + at + len, n - at - len);
                n -= len;
            }
            break;
        }
        case 5: /* a part twice, or a very long line */
        {
            const size_t len = roll(8) ? roll(20) + 1 : roll(600) + 1;
            if (at + len <= n && n + len <= room) {
                memmove(d + at + len, d + at, n - at);
                n += len;
            } else if (n + len <= room) {
                memset(d + n, 'A' + (int)roll(26), len);
                n += len;
            }
            break;
        }
        default:
            for (size_t i = at; i < n && i < at + 9; i++) d[i] = (uint8_t) "0123456789-=\n\r ,:"[roll(17)];
        }
    }
    return n;
}

int main(int argc, char **argv) {
#ifndef SEEDS
    const int rounds = argc > 1 ? atoi(argv[1]) : 8000;
#endif
    static uint8_t good[TARGETS][4096], bad[8192];
    size_t len[TARGETS];
    for (int t = 0; t < TARGETS; t++) {
        len[t] = TARGET[t].good ? strlen(TARGET[t].good) : wav(good[t]);
        if (TARGET[t].good) memcpy(good[t], TARGET[t].good, len[t]);
        if (TARGET[t].read == note_of_anybody) { /* binary: a whole one */
            const tilt_note n = { .magic = TILT_MAGIC, .has = 31, .pitch = -17, .roll = 90, .at = 999 };
            memcpy(good[t], &n, len[t] = sizeof n);
        }
#ifdef SEEDS /* for fuzz.sh: the good files, to begin with */
        char path[300];
        snprintf(path, sizeof path, "%s/%d", argv[1], t);
        FILE *f = fopen(path, "wb");
        assert(f && fputc(t, f) == t && fwrite(good[t], 1, len[t], f) == len[t] && fclose(f) == 0);
        continue;
#endif
        try_with(t, good[t], len[t]); /* as it should be */
    }
#ifndef SEEDS
    static mix_music m;
    try_with(0, good[0], len[0]);
    assert(music_open(&m, FILE_NAME) == 1 && m.rate == 22050 && m.channels == 2 && m.len == 1232);
    music_close(&m);
    for (int i = 0; i < rounds; i++)
        for (int t = 0; t < TARGETS; t++) {
            memcpy(bad, good[t], len[t]);
            try_with(t, bad, damage(bad, len[t], sizeof bad));
        }
    remove(FILE_NAME);
    printf("damaged files: %d of each of %d kinds read without harm\n", rounds, TARGETS);
#endif
    return 0;
}
#endif
