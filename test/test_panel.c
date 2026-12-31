// SPDX-License-Identifier: AGPL-3.0-or-later
/* Host test: the drone's picture read where the display has it (panel.h). */
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "panel.h"
#include "panel_files.h"

static uint64_t clock_at = 1000000;
uint64_t now_us(void) { return clock_at; }
static int logged;
void vlog(const char *fmt, ...) { logged += fmt[0] != 0; }
const char *env_or(const char *name, const char *fallback) {
    const char *v = getenv(name);
    return v && *v ? v : fallback;
}

static const fake_video O4 = { .w = 1440, .h = 1080, .stride = 1536, .y = 0x30d4f000 };

static bool parse(const fake_video *f, panel_video *v) {
    char r[4096], p[4096];
    regcfg_text(r, sizeof r, f);
    plane_text(p, sizeof p, f);
    return panel_parse(r, p, v);
}

static void test_texts(void) {
    panel_video v;
    assert(parse(&O4, &v) && v.w == 1440 && v.h == 1080 && v.stride == 1536 && v.uv_stride == 1536);
    assert(v.y == 0x30d4f000 && v.uv == 0x30d4f000 + 1536 * 1080);
    /* only a part of it is shown */
    fake_video f = O4;
    memcpy(f.crop, (int[4]){ 101, 51, 1200, 901 }, sizeof f.crop);
    assert(parse(&f, &v) && v.w == 1200 && v.h == 900);
    assert(v.y == 0x30d4f000 + 50 * 1536 + 100 && v.uv == 0x30d4f000 + 1536 * 1080 + 25 * 1536 + 100);
    /* what is not to be read */
    f.crop[0] = 300; /* beyond the right edge */
    assert(!parse(&f, &v));
    f = O4;
    f.off = true;
    assert(!parse(&f, &v));
    f.off = false;
    f.format = "yuv420sp-10";
    assert(!parse(&f, &v));
    static const struct {
        int w, h, stride;
        unsigned long long y;
    } BAD[] = { { 5000, 1080, 5000, 4096 }, { 1440, 5000, 1536, 4096 }, { 1440, 1080, 1439, 4096 },
                { 1440, 1080, 9000, 4096 }, { 1440, 1080, 1536, 0 },    { 32, 1080, 1536, 4096 } };
    for (size_t i = 0; i < sizeof BAD / sizeof *BAD; i++) {
        f = (fake_video){ .w = BAD[i].w, .h = BAD[i].h, .stride = BAD[i].stride, .y = BAD[i].y };
        assert(!parse(&f, &v));
    }
    /* only the goggles' own panel counts, and every number has to be there */
    char r[4096], p[4096];
    regcfg_text(r, sizeof r, &O4);
    plane_text(p, sizeof p, &O4);
    assert(!panel_parse("", p, &v) && !panel_parse(r, "", &v));
    char *second = strstr(p, "VOP 1");
    assert(!panel_parse(r, second, &v));
    static const char *const NEEDED[] = { "video_res_hsize",       "video_res_vsize",
                                          "video_y_stride_stride", "video_uv_stride_stride",
                                          "video_rd_y_y",          "video_rd_u_u" };
    for (size_t i = 0; i < sizeof NEEDED / sizeof *NEEDED; i++) {
        regcfg_text(r, sizeof r, &O4);
        *strstr(r, NEEDED[i]) = 'X';
        assert(!panel_parse(r, p, &v));
    }
    regcfg_text(r, sizeof r, &O4);
    memcpy(strstr(r, "1440"), "99999999999999999999", 20);
    assert(!panel_parse(r, p, &v));
}

static void test_memory(void) {
    const uint64_t size = 1536 * 1080;
    assert(panel_is_memory(IOMEM, 0x30d4f000, size) && panel_is_memory(IOMEM, 0x3ba00000 - size, size));
    assert(!panel_is_memory(IOMEM, 0x3ba00000 - size + 1, size)); /* to the last byte */
    assert(!panel_is_memory(IOMEM, 0xf0586000, 4096) && !panel_is_memory(IOMEM, 0xf9000000, 1)); /* devices */
    assert(!panel_is_memory(IOMEM, 0x1000, UINT64_MAX) && !panel_is_memory(IOMEM, 0x1000, 0));
    assert(!panel_is_memory("", 0, 1) && !panel_is_memory("rubbish\n : System RAM\n", 0, 1));
    assert(!panel_is_memory("00000000-00000000 : System RAM\n", 0, 1)); /* as who may not see them is told */
    assert(!panel_is_memory("00000000-3b9fffff : System RAM (old)\n", 0x1000, 1));
    assert(!panel_is_memory("00000000-3b9fffff : Not System RAM\n", 0x1000, 1));
    const char *two =
        "00000000-0fffffff : System RAM\n10000000-1fffffff : usb\n20000000-2fffffff : System RAM";
    assert(panel_is_memory(two, 0x20000000, 4096) && !panel_is_memory(two, 0x0fffffff, 2));
}

/* a picture whose every pixel says where it is */
static uint8_t luma(int x, int y, int n) { return (uint8_t)(x * 7 + y * 13 + n * 31); }
static void paint(uint8_t *y, uint8_t *uv, int w, int h, int n) {
    for (int r = 0; r < h; r++)
        for (int x = 0; x < w; x++) y[r * w + x] = luma(x, r, n);
    for (int r = 0; r < h / 2; r++)
        for (int x = 0; x < w; x++) uv[r * w + x] = (uint8_t)(x * 3 + r * 5 + n);
}

static void test_read(void) {
    char why[100], text[4096];
    static uint8_t y[1440 * 1080], uv[1440 * 540];
    panel_video v;
    dframe_t f;
    static const char *const FILES[] = { "iomem", "mem", "regcfg", "planes" };
    for (int i = 0; i < 4; i++) remove(FILES[i]); /* other tests use some of these names too */
    /* missing files are said, and nothing is read */
    assert(!panel_look(&v));
    setenv("FPV_IOMEM", "iomem", 1);
    setenv("FPV_MEM", "mem", 1);
    setenv("FPV_REGCFG", "regcfg", 1);
    setenv("FPV_DISPLAY", "planes", 1);
    assert(!panel_open(why, sizeof why) && strstr(why, "iomem is not to be read"));
    put_text("iomem", "00000000-00000000 : System RAM\n");
    assert(!panel_open(why, sizeof why) && strstr(why, "does not say what is memory"));
    put_text("iomem", IOMEM);
    assert(!panel_open(why, sizeof why) && strstr(why, "/dev/mem: No such file"));
    const int mem = fake_memory("mem");
    assert(panel_open(why, sizeof why) && panel_open(why, sizeof why));
    assert(!panel_look(&v));

    fake_video o4 = O4;
    paint(y, uv, 1440, 1080, 0);
    show_video(mem, &o4, y, uv);
    assert(!panel_look(&v)); /* the list of layers is still missing */
    plane_text(text, sizeof text, &o4);
    put_text("planes", text);
    assert(panel_look(&v) && v.y == O4.y);
    /* as drone.c hands a picture over: every second pixel of every second row, colours in pairs */
    assert(panel_copy(&v, 2, &f) && f.w == 720 && f.h == 540 && f.len == 720 * 540 * 3 / 2);
    for (int r = 0; r < 540; r++)
        for (int x = 0; x < 720; x++) assert(f.data[r * 720 + x] == luma(2 * x, 2 * r, 0));
    const uint8_t *c = f.data + 720 * 540;
    for (int r = 0; r < 270; r++)
        for (int x = 0; x < 720; x += 2)
            assert(c[r * 720 + x] == uv[2 * r * 1440 + 2 * x] &&
                   c[r * 720 + x + 1] == uv[2 * r * 1440 + 2 * x + 1]);
    /* the same picture has the same sign on both ways, the next one another */
    panel_sign a, b;
    panel_sign_frame(&f, &a);
    assert(panel_sign_of(&v, 2, &b) && panel_sign_apart(&a, &b) == 0);
    free(f.data);
    for (int n = 1; n < 12; n++) { /* more places than are kept mapped */
        o4.y = O4.y + (unsigned long long)(n % 10) * 0x300000;
        paint(y, uv, 1440, 1080, n);
        show_video(mem, &o4, y, uv);
        assert(panel_look(&v) && v.y == o4.y && panel_sign_of(&v, 2, &b) && panel_sign_apart(&a, &b) > 1000);
        assert(panel_copy(&v, 1, &f) && f.w == 1440 && f.data[5 * 1440 + 9] == luma(9, 5, n));
        free(f.data);
    }
    /* signs and copies in any order, from more places than are kept: none is taken away while it is read */
    unsigned dice = 7;
    for (int n = 0; n < 400; n++) {
        dice = dice * 1103515245u + 12345u;
        const unsigned which = dice >> 16;
        v = (panel_video){ .w = 1440, .h = 1080, .stride = 1536, .uv_stride = 1536 };
        v.y = 0x30d4f000 + (unsigned long long)(which % 10) * 0x300000;
        v.uv = v.y + 1536 * 1080;
        if (which & 64)
            assert(panel_sign_of(&v, 2, &b));
        else {
            assert(panel_copy(&v, 8, &f) && f.w == 180 && f.h == 134);
            free(f.data);
        }
    }
    /* a picture outside the memory is not touched, and that is said once */
    logged = 0;
    o4.y = 0xf9000000;
    regcfg_text(text, sizeof text, &o4);
    put_text("regcfg", text);
    assert(!panel_look(&v) && !panel_look(&v) && logged == 1);
    o4.y = 0x3b9ff000; /* it begins inside */
    regcfg_text(text, sizeof text, &o4);
    put_text("regcfg", text);
    assert(!panel_look(&v));
    /* a text longer than what is read: the display controller asked for comes first in it */
    o4 = O4;
    regcfg_text(text, sizeof text, &o4);
    static char longer[200000];
    memset(longer, '.', sizeof longer - 1);
    memcpy(longer, text, strlen(text));
    put_text("regcfg", longer);
    assert(panel_look(&v) && v.y == O4.y);
    /* the layer goes off: seen within a tenth of a second */
    put_text("regcfg", text);
    assert(panel_look(&v));
    o4.off = true;
    plane_text(text, sizeof text, &o4);
    put_text("planes", text);
    clock_at += 100000;
    assert(!panel_look(&v));
    panel_close();
    panel_close();
    assert(!panel_look(&v));
    close(mem);
    for (int i = 0; i < 4; i++) remove(FILES[i]);
}

int main(void) {
    test_texts();
    test_memory();
    test_read();
    puts("panel: the display's texts, what is memory, copies and signs ok");
    return 0;
}
