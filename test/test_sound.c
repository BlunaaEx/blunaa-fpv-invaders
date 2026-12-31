// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the card search, the volume and the PCM calls against a stand-in device. */
#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>
static int fake_ioctl(int fd, unsigned long req, void *arg);
#define SND_IOCTL(fd, req, arg) fake_ioctl(fd, req, (void *)(uintptr_t)(arg))
#include "sound.c"
#include "wav.h"

static int only_rate, refuse, no_short, configured, prepared, drained, written, gap, unplug, loud;
static char logged[4000];
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    const size_t n = strlen(logged);
    vsnprintf(logged + n, sizeof logged - n, fmt, a);
    va_end(a);
}

static int get(int *v) { return __atomic_load_n(v, __ATOMIC_SEQ_CST); }
static void set(int *v, int x) { __atomic_store_n(v, x, __ATOMIC_SEQ_CST); }

static int fake_ioctl(int fd, unsigned long req, void *arg) {
    (void)fd;
    if (req == SNDRV_PCM_IOCTL_HW_PARAMS) {
        struct snd_pcm_hw_params *p = arg;
        const unsigned rate = p->intervals[SNDRV_PCM_HW_PARAM_RATE - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].min;
        const unsigned period =
            p->intervals[SNDRV_PCM_HW_PARAM_PERIOD_SIZE - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].max;
        assert(p->masks[SNDRV_PCM_HW_PARAM_FORMAT - SNDRV_PCM_HW_PARAM_FIRST_MASK].bits[0] ==
               1u << SNDRV_PCM_FORMAT_S16_LE);
        if (refuse || (only_rate && rate != (unsigned)only_rate) || (no_short && period == 2 * PERIOD)) {
            errno = EINVAL;
            return -1;
        }
        set(&configured, (int)rate);
    } else if (req == SNDRV_PCM_IOCTL_PREPARE)
        __atomic_add_fetch(&prepared, 1, __ATOMIC_SEQ_CST);
    else if (req == SNDRV_PCM_IOCTL_WRITEI_FRAMES) {
        const struct snd_xferi *x = arg;
        const int16_t *s = x->buf;
        if (get(&unplug)) {
            errno = ENODEV;
            return -1;
        }
        if (get(&gap)) {
            set(&gap, 0);
            errno = EPIPE;
            return -1;
        }
        for (unsigned long i = 0; i < x->frames; i++)
            if (abs(s[i]) > get(&loud)) set(&loud, abs(s[i]));
        __atomic_add_fetch(&written, 1, __ATOMIC_SEQ_CST);
        usleep(1000); /* a card takes its time */
    } else if (req == SNDRV_PCM_IOCTL_DRAIN)
        __atomic_add_fetch(&drained, 1, __ATOMIC_SEQ_CST);
    return 0;
}

static void text(const char *path, const char *t) { put(path, t, strlen(t)); }

static void wait_for(int *v, int at_least) {
    for (int i = 0; i < 3000 && get(v) < at_least; i++) usleep(2000);
    assert(get(v) >= at_least);
}

static void test_volume(void) {
    static int32_t sum[PERIOD * 2];
    memset(&effects, 0, sizeof effects);
    stats = (sound_stats){ .card = -1 };
    assert(!audible());
    wav("m.wav", 1, 1, 16, 24000, 100, 16000);
    assert((stats.music = music_open(&music, "m.wav")) == 1);
    sound_volume(2);
    assert(audible());
    add_music(sum, PERIOD, 48000);
    assert(sum[2] == 16000 * 4000 / 32768 && stats.loops >= 4 && stats.music_at > 0 && stats.music_at <= 200);
    memset(sum, 0, sizeof sum);
    sound_music(false);
    assert(!audible());
    add_music(sum, PERIOD, 48000);
    assert(sum[2] == 0);
    effects_start(&effects, PK_S_BOOM, 0);
    assert(audible());
    sound_volume(0);
    assert(!audible());
    sound_volume(2);
    sound_music(true);
    music_close(&music);
}

int main(void) {
    text("cards",
         " 0 [Board          ]: E3T_ZV902_Board - E3T ZV902 Board\n                      E3T ZV902 Board\n");
    assert(usb_card("cards") == -1 && usb_card("nothing") == -1);
    text("cards", " 0 [Board          ]: E3T - Board\n                      Board\n 1 [Device         ]: "
                  "USB-Audio - USB Audio Device\n");
    assert(usb_card("cards") == 1);
    test_volume();

    /* the card: the short buffer first, then whatever it takes */
    put("pcmC1D0p", "", 0);
    cards_path = "cards";
    dev_dir = ".";
    stats = (sound_stats){ .card = -1 };
    int rate, channels, fd = device_open(&rate, &channels);
    assert(fd >= 0 && rate == 48000 && channels == 2 && stats.card == 1 &&
           strstr(logged, "playing on card 1") && strstr(logged, "short buffer"));
    close(fd);
    only_rate = 44100;
    no_short = 1;
    logged[0] = 0;
    stats.opens = 0;
    fd = device_open(&rate, &channels);
    assert(fd >= 0 && rate == 44100 && strstr(logged, "own buffer"));
    close(fd);
    only_rate = 0;
    no_short = 0;
    refuse = 1;
    logged[0] = 0;
    assert(device_open(&rate, &channels) == -1 && stats.errors == 1 && strstr(logged, "cannot be used"));
    refuse = 0;

    /* the thread */
    sound_play(PK_S_BOOM, 0); /* before opening: ignored */
    sound_close();
    set(&written, 0);
    set(&loud, 0);
    logged[0] = 0;
    sound_open("cards", ".", "nothing.wav");
    assert(strstr(logged, "no music file at nothing.wav"));
    sound_play(PK_S_BOOM, 0);
    sound_play(-1, 0);
    sound_play(PK_SOUNDS, 0);
    wait_for(&written, 3);
    assert(get(&loud) > 0);
    set(&gap, 1);          /* the card ran dry: prepared again */
    wait_for(&drained, 1); /* two seconds of silence: given up */
    sound_stats s = sound_report();
    assert(s.played == 1 && s.opens == 1 && s.underruns == 1 && s.errors == 0);
    const int before = get(&written);
    sound_play(PK_S_ITEM, 0); /* and taken again for the next */
    wait_for(&written, before + 2);
    set(&unplug, 1);
    for (int i = 0; i < 3000 && !sound_report().errors; i++) usleep(2000);
    assert(sound_report().errors == 1);
    set(&unplug, 0);
    text("cards", ""); /* no card: silent */
    const int now = get(&written);
    sound_play(PK_S_ITEM, 0);
    usleep(50000);
    assert(get(&written) == now);
    sound_close();

    /* music alone keeps the card busy */
    text("cards", " 1 [Device         ]: USB-Audio - USB Audio Device\n");
    wav("m.wav", 1, 2, 16, 48000, 4000, 8000);
    set(&written, 0);
    set(&loud, 0);
    logged[0] = 0;
    sound_open("cards", ".", "m.wav");
    assert(strstr(logged, "music m.wav, 48000 Hz, 2 channels") && sound_report().music == 1);
    wait_for(&written, 8);
    assert(get(&loud) == 8000 * 4000 / 32768);
    sound_volume(0);
    wait_for(&drained, 2);
    sound_volume(2);
    sound_music(false);
    sound_music(true);
    wait_for(&written, get(&written) + 3);
    sound_close();
    puts("sound: card search, volume, PCM calls and thread ok");
    return 0;
}
