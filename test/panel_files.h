// SPDX-License-Identifier: AGPL-3.0-or-later
/*
 * Host stand-in for the display: the texts of /proc/display and /proc/iomem as the goggles print them
 * (cut down from the samples in tinkerglass, host/core/test/screen.test.ts, and Whoop Gates,
 * test/support/display.ts), and a file in the place of the memory.
 */
#include <assert.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define IOMEM                                                                                             \
    "00000000-3b9fffff : System RAM\n  00080000-00edffff : Kernel code\n  1fed0000-3b9fffff : reserved\n" \
    "f0586000-f0586fff : ff211000.illegal_address_monitor illegal_address_monitor@ff211000\n"             \
    "f9000000-f9007fff : usb@f9000000\n"

typedef struct {
    int w, h, stride;
    unsigned long long y; /* address; the colours follow the brightness */
    int crop[4];          /* x, y, w, h; w 0: none */
    const char *format;   /* NULL: the usual one */
    bool off;
} fake_video;

static inline void regcfg_text(char *out, size_t n, const fake_video *v) {
    snprintf(
        out, n,
        "================vop_id: 0===============\n{\n\t\"lcdc\" : {\n\t\t\"frame_fmt0_vactive\" : 1080 ,\n"
        "\t\t\"video_res_vsize\" : %d ,\n\t\t\"video_res_hsize\" : %d ,\n\t\t\"video_rd_y_y_addr_addr\" : "
        "%llu ,\n"
        "\t\t\"video_rd_u_u_addr_addr\" : %llu ,\n\t\t\"video_y_stride_stride\" : %d ,\n"
        "\t\t\"video_uv_stride_stride\" : %d ,\n\t\t\"video_crop_en\" : %d ,\n\t\t\"video_crop_hoffset\" : "
        "%d ,\n"
        "\t\t\"video_crop_voffset\" : %d ,\n\t\t\"video_crop_size_h\" : %d ,\n\t\t\"video_crop_size_v\" : %d "
        ",\n"
        "\t\t\"gfx_rd_y_y_addr_addr\" : [ 50947328,48323840] ,\n\t}\n}\n"
        "================vop_id: 1===============\n{\n\t\"lcdc\" : {\n\t\t\"video_res_hsize\" : 640 "
        ",\n\t}\n}\n",
        v->h, v->w, v->y / 16, (v->y + (unsigned long long)v->stride * (unsigned)v->h) / 16, v->stride,
        v->stride, v->crop[2] > 0, v->crop[0], v->crop[1], v->crop[2], v->crop[3]);
}

static inline void plane_text(char *out, size_t n, const fake_video *v) {
    snprintf(
        out, n,
        "VOP 0 - vop_lcdc0:\n\tplane 4 - video:\n\t\tstatus   : user enabled, actually %s, src: offline\n"
        "\t\tframe    : res: %dx%d, fmt: %s, idx: 32427, phy: 0x23554000\n"
        "\t\tblending : pos: 0-0, order: 0, alpha: 255, alg: 0\n"
        "\tplane 5 - gfx0:\n\t\tstatus   : user enabled, actually enabled, src: offline\n"
        "\t\tframe    : res: 1920x1080, fmt: argb8888, idx: 0, phy: 0x30965000\n\t\tframe cnt: 7,\n"
        "\t\ttotal repeat: 9\n\t\tblending : pos: 0-0, order: 2, alpha: pixel, alg: 0\n"
        "\tplane 6 - gfx1:\n\t\tstatus   : user disabled, actually disabled, src: offline\n"
        "VOP 1 - vop_lcdc1:\n\tplane 4 - video:\n\t\tstatus   : user enabled, actually enabled, src: "
        "offline\n\t\tframe    : res: 640x480, fmt: yuv420sp-8, idx: 1\n",
        v->off ? "disabled" : "enabled", v->w, v->h, v->format ? v->format : "yuv420sp-8");
}

/* in one step, as a reader sees it */
static inline void put_text(const char *path, const char *text) {
    char part[300];
    snprintf(part, sizeof part, "%s.part", path);
    FILE *f = fopen(part, "w");
    assert(f && fputs(text, f) >= 0 && fclose(f) == 0 && rename(part, path) == 0);
}

/* a file with a hole up to the address, as large as the memory */
static inline int fake_memory(const char *path) {
    const int fd = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    assert(fd >= 0 && ftruncate(fd, 0x3ba00000) == 0);
    return fd;
}

/* the picture into the "memory", then the texts that name it */
static inline void show_video(int fd, const fake_video *v, const unsigned char *y, const unsigned char *uv) {
    for (int r = 0; r < v->h; r++)
        assert(pwrite(fd, y + (size_t)r * (size_t)v->w, (size_t)v->w,
                      (off_t)(v->y + (unsigned long long)r * (unsigned)v->stride)) == v->w);
    const unsigned long long c = v->y + (unsigned long long)v->stride * (unsigned)v->h;
    for (int r = 0; r < v->h / 2; r++)
        assert(pwrite(fd, uv + (size_t)r * (size_t)v->w, (size_t)v->w,
                      (off_t)(c + (unsigned long long)r * (unsigned)v->stride)) == v->w);
    char text[4096];
    regcfg_text(text, sizeof text, v);
    put_text("regcfg", text);
}
