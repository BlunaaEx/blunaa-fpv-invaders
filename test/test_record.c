// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: noticing DJI's recorder, and the sound file written beside it. */
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <utime.h>
#define DVR_STILL_US 700000u
#define MIN_FREE     free_wanted
#define MOST_BYTES   most_bytes
static unsigned long long free_wanted;
static unsigned most_bytes = 2000000000u;
#include "record.c"
#include "dvr.c"
#include "wav.h"

static char logged[8000];
static pthread_mutex_t log_mu = PTHREAD_MUTEX_INITIALIZER;
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    pthread_mutex_lock(&log_mu);
    const size_t n = strlen(logged);
    vsnprintf(logged + n, sizeof logged - n, fmt, a);
    strncat(logged, "\n", sizeof logged - strlen(logged) - 1);
    pthread_mutex_unlock(&log_mu);
    va_end(a);
}
static bool said(const char *what) {
    pthread_mutex_lock(&log_mu);
    const bool yes = strstr(logged, what) != NULL;
    pthread_mutex_unlock(&log_mu);
    return yes;
}
static void forget_log(void) {
    pthread_mutex_lock(&log_mu);
    *logged = 0;
    pthread_mutex_unlock(&log_mu);
}
static uint32_t heard_at;
sound_stats sound_report(void) { return (sound_stats){ .music_at = heard_at }; }

/* the card */
static void folder(const char *path) { assert(mkdir(path, 0755) == 0); }
static void grow(const char *path) {
    FILE *f = fopen(path, "ab");
    assert(f && fwrite("more of the video", 1, 17, f) == 17);
    fclose(f);
}
static bool exists(const char *path) { return access(path, F_OK) == 0; }

static void test_dvr(void) {
    dvr d = { 0 };
    char stem[40];
    uint64_t t = 1000000;
    assert(dvr_look(&d, "nocard", t) == DVR_SAME && !d.card);
    folder("a");
    assert(dvr_look(&d, "a", t) == DVR_SAME && !d.card); /* no DCIM: not a card DJI has used */
    folder("a/DCIM");
    folder("a/DCIM/100MEDIA");
    put("a/DCIM/100MEDIA/DJI_0007.MOV", "x", 1);
    put("a/DCIM/100MEDIA/DJI_0009.WAV", "x", 1); /* not videos */
    put("a/DCIM/100MEDIA/PIC_0009.MOV", "x", 1);
    put("a/DCIM/DJI_0099.MOV", "x", 1);
    assert(dvr_look(&d, "a", t) == DVR_SAME && d.card && !d.running &&
           !strcmp(d.name, "100MEDIA/DJI_0007.MOV"));
    assert(dvr_look(&d, "a", t += 500000) == DVR_SAME && !d.running); /* an old one */
    /* a new one; the next, higher folder counts more than a higher number */
    folder("a/DCIM/101MEDIA");
    put("a/DCIM/101MEDIA/DJI_0001.mov", "", 0);
    assert(dvr_look(&d, "a", t += 500000) == DVR_STARTED && d.running);
    dvr_stem(&d, stem, sizeof stem);
    assert(!strcmp(stem, "DJI_0001"));
    /* it goes on while it grows, and a short stop is none */
    for (int i = 0; i < 5; i++) {
        grow("a/DCIM/101MEDIA/DJI_0001.mov");
        assert(dvr_look(&d, "a", t += 500000) == DVR_SAME && d.running && d.size == 17 * (i + 1));
    }
    assert(dvr_look(&d, "a", t += 500000) == DVR_SAME && d.running);
    assert(dvr_look(&d, "a", t += 500000) == DVR_STOPPED && !d.running);
    assert(dvr_look(&d, "a", t += 500000) == DVR_SAME);
    /* one that was running before the first look */
    dvr late = { 0 };
    assert(dvr_look(&late, "a", t) == DVR_SAME);
    grow("a/DCIM/101MEDIA/DJI_0001.mov");
    assert(dvr_look(&late, "a", t) == DVR_STARTED);
    /* written to without getting longer: room for it was set aside before */
    assert(dvr_look(&late, "a", t += 800000) == DVR_STOPPED);
    assert(utime("a/DCIM/101MEDIA/DJI_0001.mov", &(struct utimbuf){ 1000, 1000 }) == 0);
    assert(dvr_look(&late, "a", t) == DVR_STARTED);
    /* the recorder goes on in another file */
    put("a/DCIM/101MEDIA/DJI_0002.MOV", "x", 1);
    assert(dvr_look(&late, "a", t) == DVR_STARTED && strstr(late.name, "DJI_0002"));
    /* a deleted one uncovers an old one, which is not being recorded */
    unlink("a/DCIM/101MEDIA/DJI_0002.MOV");
    assert(dvr_look(&late, "a", t) == DVR_STOPPED && !late.running && strstr(late.name, "DJI_0001"));
    /* the card is taken out */
    grow("a/DCIM/101MEDIA/DJI_0001.mov");
    assert(dvr_look(&late, "a", t) == DVR_STARTED);
    assert(dvr_look(&late, "gone", t) == DVR_STOPPED && !late.card && !*late.name);
    assert(dvr_look(&late, "gone", t) == DVR_SAME);
    /* the first video ever on an empty card */
    folder("e");
    folder("e/DCIM");
    dvr fresh = { 0 };
    assert(dvr_look(&fresh, "e", t) == DVR_SAME && fresh.card && !*fresh.name);
    folder("e/DCIM/100MEDIA");
    put("e/DCIM/100MEDIA/DJI_0001.MOV", "", 0);
    assert(dvr_look(&fresh, "e", t) == DVR_STARTED);
}

/* what a finished file holds */
typedef struct {
    int channels;
    long pairs;
    int16_t *s;
} sound_file;
static sound_file load(const char *path) {
    uint8_t h[HEADER];
    FILE *f = fopen(path, "rb");
    assert(f && fread(h, 1, HEADER, f) == HEADER);
    fseek(f, 0, SEEK_END);
    const long bytes = ftell(f) - HEADER;
#define LE32(at) (long)(h[at] | h[(at) + 1] << 8 | h[(at) + 2] << 16 | (uint32_t)h[(at) + 3] << 24)
    assert(!memcmp(h, "RIFF", 4) && !memcmp(h + 8, "WAVEfmt ", 8) && !memcmp(h + 36, "data", 4));
    assert(LE32(4) == bytes + 36 && LE32(40) == bytes && LE32(24) == 48000);
    sound_file w = { .channels = h[22], .pairs = bytes / (2 * h[22]), .s = malloc((size_t)bytes + 1) };
    assert(h[20] == 1 && h[34] == 16 && h[32] == 2 * w.channels && LE32(28) == 96000L * w.channels);
    fseek(f, HEADER, SEEK_SET);
    assert(w.s && fread(w.s, 1, (size_t)bytes, f) == (size_t)bytes);
    fclose(f);
    return w;
}

/* The tape by itself: every sound begins at the sample its time says, whatever the steps. */
static void test_places(void) {
    static tape t;
    static int16_t whole[3 * RATE];
    const uint64_t zero = 5000000;
    card = "a";
    memset(&music, 0, sizeof music);
    for (int pass = 0; pass < 2; pass++) {
        assert(tape_open(&t, "PLACES") && t.channels == 1);
        assert(!strcmp(t.name, pass ? "PLACES_2.wav" : "PLACES.wav")); /* never over an earlier one */
        t.start = zero;
        t.todo[0] = (note){ PK_S_SHOTGUN, 0, zero - 5 }; /* counts as the beginning */
        t.todo[1] = (note){ PK_S_BOOM, 0, zero + 1000000 };
        t.todo[2] = (note){ PK_S_ITEM, 0, zero + 1000000 };
        t.todo[3] = (note){ PK_S_BOOM, 0, zero + 2345678 };
        t.waiting = 4;
        if (pass) /* in uneven steps */
            for (uint64_t to = 77; to < (uint64_t)3 * RATE; to += 3001) assert(tape_roll(&t, to));
        assert(tape_roll(&t, (uint64_t)3 * RATE) && !t.waiting && t.heard.played == 4);
        assert(save_header(&t));
        close(t.fd);
        const sound_file w = load(pass ? "a/FPV_INVADERS/PLACES_2.wav" : "a/FPV_INVADERS/PLACES.wav");
        assert(w.pairs == 3L * RATE);
        if (pass)
            assert(!memcmp(whole, w.s, sizeof whole)); /* the steps make no difference */
        else
            memcpy(whole, w.s, sizeof whole);
        free(w.s);
    }
    /* the same, put together by hand */
    static int32_t hand[2 * 3 * RATE];
    static const struct {
        int which;
        long at;
    } SHOULD[] = { { PK_S_SHOTGUN, 0 }, { PK_S_BOOM, 48000 }, { PK_S_ITEM, 48000 }, { PK_S_BOOM, 112592 } };
    for (int i = 0; i < 4; i++) {
        mix_effects one = { 0 };
        effects_start(&one, SHOULD[i].which, 0);
        effects_add(&one, hand + 2 * SHOULD[i].at, (int)(3L * RATE - SHOULD[i].at), RATE, EFFECT_GAIN);
    }
    for (int i = BEEP; i < 3 * RATE; i++)
        assert(whole[i] == (hand[2 * i] > 32767 ? 32767 : hand[2 * i] < -32767 ? -32767 : hand[2 * i]));
    /* and the beep: 1000 Hz for a tenth of a second */
    double in = 0, across = 0;
    for (int i = 0; i < BEEP; i++) {
        in += (whole[i] - hand[2 * i]) * sin(2 * M_PI * i / 48);
        across += (whole[i] - hand[2 * i]) * cos(2 * M_PI * i / 48);
    }
    assert(fabs(in / BEEP * 2 - 12000) < 200 && fabs(across / BEEP * 2) < 200);
}

/* stands in for the game: asks for the mark with every "picture" and plays a sound now and then */
static uint64_t begun_at;
static int marks;
static note played[NOTES]; /* since the last mark */
static int plays;
static void game_for(int ms, const char *video) {
    for (int i = 0; i < ms / 10; i++) {
        const uint64_t now = clock_us();
        if (record_mark(now)) {
            marks++;
            begun_at = now;
            plays = 0;
        }
        if (i % 25 == 0) {
            record_play(PK_S_BOOM, 0, now);
            played[plays++] = (note){ PK_S_BOOM, 0, now };
        }
        if (video && i % 10 == 0) grow(video);
        usleep(10000);
    }
}
static void until_said(const char *what) {
    for (int i = 0; i < 1000 && !said(what); i++) usleep(10000);
    assert(said(what));
}

static void test_thread(void) {
    folder("c");
    folder("c/DCIM");
    folder("c/DCIM/100MEDIA");
    const char *video = "c/DCIM/100MEDIA/DJI_0001.MOV";
    wav("m.wav", 1, 1, 16, 48000, 20000, 4000);
    heard_at = 0;
    record_play(PK_S_BOOM, 0, 1); /* before opening: ignored */
    assert(!record_mark(1));
    record_close();

    record_when(RECORD_DVR);
    record_open("c", "m.wav");
    game_for(700, NULL);
    assert(record_report().card && !record_report().filming && !exists("c/FPV_INVADERS") && !marks);
    record_play(-1, 0, 1);
    record_play(PK_SOUNDS, 0, 1);
    /* a video begins: so does the sound, with one picture; the video ends: so does the sound */
    game_for(1500, video);
    record_state s = record_report();
    assert(s.filming && s.when == RECORD_DVR && !strcmp(s.file, "DJI_0001.wav") && s.files == 1 &&
           marks == 1);
    assert(strstr(s.video, "DJI_0001.MOV") && s.video_size > 0 && s.seconds > 0.3f && !s.dropped);
    until_said("DJI_0001.wav: video ended");
    const double took = (double)(clock_us() - begun_at) / 1e6;
    const sound_file first = load("c/FPV_INVADERS/DJI_0001.wav");
    assert(first.channels == 1 && fabs((double)first.pairs / RATE - took) < 0.3); /* as long as it took */
    static tape again; /* the same put together at once, below */
    again.start = begun_at;
    again.waiting = plays;
    memcpy(again.todo, played, sizeof played);
    assert(!*record_report().file && marks == 1);
    /* the next video gets its own file, and the recorder's next one too */
    game_for(800, "c/DCIM/100MEDIA/DJI_0002.MOV");
    game_for(1200, "c/DCIM/100MEDIA/DJI_0003.MOV");
    assert(marks == 3 && said("DJI_0002.wav: video ended") && exists("c/FPV_INVADERS/DJI_0003.wav"));
    /* switched off and on again while the video goes on */
    record_when(RECORD_OFF);
    game_for(700, "c/DCIM/100MEDIA/DJI_0003.MOV");
    assert(said("DJI_0003.wav: setting changed") && !*record_report().file);
    record_when(RECORD_DVR);
    game_for(1700, "c/DCIM/100MEDIA/DJI_0003.MOV");
    assert(marks == 4 && !strcmp(record_report().file, "DJI_0003_2.wav"));
    /* the game ends first */
    record_close();
    assert(said("DJI_0003_2.wav: game ended"));
    sound_file w = load("c/FPV_INVADERS/DJI_0003_2.wav");
    assert(w.pairs > RATE / 2);
    free(w.s);

    /* what the thread wrote bit by bit is, to the sample, what the sounds and their times say */
    static int16_t block[BLOCK];
    assert(music_open(&music, "m.wav") == 1);
    for (int i = 0, left = 0; i < first.pairs; i++, left--) {
        if (!left) {
            again.fd = open("again.pcm", O_RDWR | O_CREAT | O_TRUNC, 0644);
            again.channels = 1;
            const long to = i + BLOCK > first.pairs ? first.pairs : i + BLOCK;
            assert(again.fd >= 0 && tape_roll(&again, (uint64_t)to));
            left = (int)(to - i);
            assert(pread(again.fd, block, (size_t)left * 2, 0) == left * 2);
            close(again.fd);
        }
        assert(first.s[i] == block[i % BLOCK]);
    }
    free(first.s);
    music_close(&music);

    /* a video without a picture of the game leaves no file; the card is taken out */
    forget_log();
    record_open("c", "m.wav");
    usleep(700000);
    grow("c/DCIM/100MEDIA/DJI_0004.MOV");
    until_said("sound goes to FPV_INVADERS/DJI_0004.wav");
    assert(rename("c", "drawer") == 0);
    until_said("DJI_0004.wav: SD card gone, no picture of the game in it");
    assert(rename("drawer", "c") == 0);
    record_close();
}

static void test_whole_game(void) {
    /* stereo music gives a stereo file; it begins where the headphones are: not in the silent half */
    static int16_t half[2 * 2 * 48000];
    for (int i = 0; i < 48000; i++) half[48000 * 2 + 2 * i] = 8000; /* left only */
    wav("s.wav", 1, 2, 16, 48000, 0, 0);
    FILE *f = fopen("s.wav", "r+b");
    const uint32_t bytes = sizeof half;
    fseek(f, -4, SEEK_END);
    fwrite(&bytes, 4, 1, f);
    fwrite(half, 1, sizeof half, f);
    fclose(f);
    heard_at = 48000 * 4;
    forget_log();
    marks = 0;
    record_when(RECORD_GAME);
    record_open("c", "s.wav");
    for (int i = 0; i < 60; i++) {
        marks += record_mark(clock_us());
        usleep(10000);
    }
    assert(marks == 1 && !strcmp(record_report().file, "GAME.wav"));
    record_music(false);
    usleep(400000);
    record_close();
    record_music(true);
    sound_file w = load("c/FPV_INVADERS/GAME.wav");
    assert(w.channels == 2 && w.pairs > RATE / 2);
    assert(w.s[2 * (BEEP + 10)] == 8000 * MUSIC_GAIN / 32768 && w.s[2 * (BEEP + 10) + 1] == 0);
    assert(w.s[2 * (w.pairs - 10)] == 0); /* music switched off */
    free(w.s);

    /* no room, a file that has become too long, and a card that takes nothing: said once, no more tries */
    forget_log();
    free_wanted = ~0ull;
    record_open("c", NULL);
    until_said("no sound for GAME: the SD card is nearly full");
    record_close();
    free_wanted = 0;
    most_bytes = 1000;
    record_open("c", NULL);
    for (int i = 0; i < 1000 && !said("as long as a file can be"); i++) {
        (void)record_mark(clock_us());
        usleep(10000);
    }
    assert(said("GAME_2.wav: ended, it is as long as a file can be"));
    record_close();
    most_bytes = 2000000000u;
    forget_log();
    folder("r");
    folder("r/DCIM");
    put("r/FPV_INVADERS", "a file in the way", 17);
    record_open("r", NULL);
    until_said("no sound for GAME, error: ");
    usleep(1200000);
    char *once = strstr(logged, "error: ");
    assert(once && !strstr(once + 1, "error: "));
    record_close();
    record_when(RECORD_OFF);
}

/* a slow thread: the notes that do not fit are counted, none is waited for */
static void test_notes(void) {
    armed = true;
    start = 0;
    noted = 0;
    state.dropped = 0;
    assert(record_mark(100) && !record_mark(200));
    for (int i = 0; i < NOTES + 3; i++) record_play(PK_S_ITEM, 0, 100);
    assert(noted == NOTES && record_report().dropped == 3);
    armed = false;
    start = 0;
    noted = 0;
}

int main(void) {
    test_dvr();
    test_places();
    test_thread();
    test_whole_game();
    test_notes();
    puts("record: DJI's recorder noticed, sounds in their places, files and their ends ok");
    return 0;
}
