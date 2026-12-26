// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the card search, the tones, and the PCM calls against a stand-in device. */
#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/ioctl.h>
static int fake_ioctl(int fd, unsigned long req, void *arg);
#define SND_IOCTL(fd, req, arg) fake_ioctl(fd, req, (void *)(uintptr_t)(arg))
#include <stdint.h>
#include "sound.c"

static int only_rate, refuse, configured, prepared, drained;
static unsigned long frames;
static int peak;
static char logged[300];
void vlog(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(logged, sizeof logged, fmt, a);
    va_end(a);
}

static int fake_ioctl(int fd, unsigned long req, void *arg) {
    (void)fd;
    if (req == SNDRV_PCM_IOCTL_HW_PARAMS) {
        struct snd_pcm_hw_params *p = arg;
        const unsigned rate = p->intervals[SNDRV_PCM_HW_PARAM_RATE - SNDRV_PCM_HW_PARAM_FIRST_INTERVAL].min;
        assert(p->masks[SNDRV_PCM_HW_PARAM_FORMAT - SNDRV_PCM_HW_PARAM_FIRST_MASK].bits[0] == 1u << SNDRV_PCM_FORMAT_S16_LE);
        if (refuse || (only_rate && rate != (unsigned)only_rate)) { errno = EINVAL; return -1; }
        configured = (int)rate;
    } else if (req == SNDRV_PCM_IOCTL_PREPARE) prepared++;
    else if (req == SNDRV_PCM_IOCTL_WRITEI_FRAMES) {
        const struct snd_xferi *x = arg;
        const int16_t *s = x->buf;
        frames = x->frames;
        peak = 0;
        for (unsigned long i = 0; i < frames * 2; i++) {
            const int v = abs(s[i]);
            if (v > peak) peak = v;
        }
    } else if (req == SNDRV_PCM_IOCTL_DRAIN) drained++;
    return 0;
}

static void put(const char *path, const char *text) {
    FILE *f = fopen(path, "w");
    assert(f);
    fputs(text, f);
    fclose(f);
}

int main(void) {
    put("cards", " 0 [Board          ]: E3T_ZV902_Board - E3T ZV902 Board\n                      E3T ZV902 Board\n");
    assert(usb_card("cards") == -1 && usb_card("nothing") == -1);
    put("cards", " 0 [Board          ]: E3T - Board\n                      Board\n 1 [Device         ]: USB-Audio - USB Audio Device\n");
    assert(usb_card("cards") == 1);

    static int16_t buf[MAX_FRAMES * 2], other[MAX_FRAMES * 2];
    for (int w = -1; w <= SOUND_COUNT; w++) {
        const int n = synth(w, 48000, 2, buf);
        assert(n > 0 && n <= MAX_FRAMES && buf[0] == 0 && abs(buf[2 * n - 1]) < 100);    /* no click at either end */
        int top = 0;
        for (int i = 0; i < 2 * n; i++) top = abs(buf[i]) > top ? abs(buf[i]) : top;
        assert(top <= PEAK && top >= PEAK - 2);
    }
    for (int w = 1; w < SOUND_COUNT; w++) {          /* they differ */
        synth(0, 48000, 1, buf), synth(w, 48000, 1, other);
        assert(memcmp(buf, other, 2000));
    }
    for (int step = 0; step <= 3; step++) {          /* the volume steps */
        static const int want[] = { 0, PEAK / 2, PEAK, PEAK * 2 };
        sound_volume(step);
        const int n = synth(0, 44100, 1, buf);
        int top = 0;
        for (int i = 0; i < n; i++) top = abs(buf[i]) > top ? abs(buf[i]) : top;
        assert(top <= want[step] && top >= want[step] - 2);
    }
    sound_volume(2);

    put("pcmC1D0p", "");
    cards_path = "cards", dev_dir = ".";
    play(0);
    assert(configured == 48000 && prepared == 1 && drained == 1 && frames == 48 * 130 && peak > PEAK / 2 && peak <= PEAK);
    assert(strstr(logged, "playing on card 1"));
    only_rate = 44100;
    play(2);
    assert(configured == 44100 && drained == 2);
    only_rate = 0, refuse = 1;
    play(1);
    assert(drained == 2 && strstr(logged, "cannot be used"));
    refuse = 0;

    sound_volume(0);                                 /* off: the device is not even opened */
    play(0);
    assert(drained == 2);
    sound_volume(2);

    sound_play(0);                                   /* before opening: ignored */
    sound_close();
    sound_open("cards", ".");
    sound_play(0);
    sound_play(SOUND_RELOAD);                        /* both are played, one after the other */
    for (int i = 0; i < 500 && __atomic_load_n(&drained, __ATOMIC_SEQ_CST) < 4; i++) usleep(10000);
    assert(drained == 4);
    sound_close();
    put("cards", "");
    play(0);                                         /* unplugged: silent */
    assert(drained == 4);
    running = 1;                                     /* a full queue drops the oldest */
    queued = 0;
    for (int i = 0; i < 5; i++) sound_play(i);
    assert(queued == QUEUE && queue[0] == 2 && queue[2] == 4);
    running = 0;
    puts("sound: card search, tones, PCM calls and thread ok");
    return 0;
}
