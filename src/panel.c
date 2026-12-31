// SPDX-License-Identifier: AGPL-3.0-or-later
/* See panel.h. */
#include "panel.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "host.h"

#define TEXT     65536 /* longest text of /proc that is read */
#define MAPS     24    /* the pictures come from a few places in turn: each is mapped once, in two pieces */
#define SIZE     4096  /* largest width and height */
#define STRIDE   8192
#define UNIT     16u     /* the registers count addresses in this */
#define RANGES   8       /* pieces of memory */
#define PLANE_US 100000u /* which layers are on is asked so often; where the picture is, each time */

/* ---- the texts --------------------------------------------------------------------------------- */

/* A register's number in the part of one display controller, which ends where the next one begins. */
static bool number_of(const char *text, const char *name, long long *out) {
    char key[64];
    const int n = snprintf(key, sizeof key, "\"%s\"", name);
    const char *at = strstr(text, key), *next = strstr(text + 1, "vop_id: ");
    if (!at || (next && at > next)) return false;
    at += n + (int)strspn(at + n, " ");
    if (*at++ != ':') return false;
    char *end;
    errno = 0;
    *out = strtoll(at, &end, 10);
    return end != at && !errno && *out >= 0;
}

/* the goggles' own panel shows the video, in the one format known here: NV12, 8 bit */
static bool shown(const char *plane) {
    const char *vop = strstr(plane, "VOP 0"), *next = vop ? strstr(vop + 1, "VOP ") : NULL;
    const char *at = vop ? strstr(vop, "plane 4 -") : NULL;
    if (!at || (next && at > next)) return false;
    const char *end = strstr(at + 1, "plane ");
    const char *on = strstr(at, "actually enabled"), *format = strstr(at, "fmt: yuv420sp-8,");
    return on && format && (!end || (on < end && format < end));
}

bool panel_parse(const char *regcfg, const char *plane, panel_video *v) {
    static const char *const NAMES[] = { "video_res_hsize",        "video_res_vsize",
                                         "video_y_stride_stride",  "video_uv_stride_stride",
                                         "video_rd_y_y_addr_addr", "video_rd_u_u_addr_addr" };
    long long r[6], crop = 0, area[4] = { 0 }; /* area: x, y, w, h */
    const char *vop = strstr(regcfg, "vop_id: 0");
    if (!vop || !shown(plane)) return false;
    for (int i = 0; i < 6; i++)
        if (!number_of(vop, NAMES[i], &r[i])) return false;
    area[2] = r[0];
    area[3] = r[1];
    if (number_of(vop, "video_crop_en", &crop) && crop &&
        (!number_of(vop, "video_crop_hoffset", &area[0]) || !number_of(vop, "video_crop_voffset", &area[1]) ||
         !number_of(vop, "video_crop_size_h", &area[2]) || !number_of(vop, "video_crop_size_v", &area[3])))
        return false;
    if (r[0] > SIZE || r[1] > SIZE || r[2] < r[0] || r[2] > STRIDE || r[3] < r[0] || r[3] > STRIDE || !r[4] ||
        !r[5] || r[4] > INT64_MAX / UNIT - STRIDE * SIZE || r[5] > INT64_MAX / UNIT - STRIDE * SIZE)
        return false;
    if (area[2] < 64 || area[3] < 64 || area[0] > r[0] - area[2] || area[1] > r[1] - area[3]) return false;
    const uint64_t x = (uint64_t)area[0] & ~1u, y = (uint64_t)area[1] & ~1u; /* a colour is of 2 x 2 pixels */
    v->w = (int)area[2] & ~1;
    v->h = (int)area[3] & ~1;
    v->stride = (int)r[2];
    v->uv_stride = (int)r[3];
    v->y = (uint64_t)r[4] * UNIT + y * (uint64_t)r[2] + x;
    v->uv = (uint64_t)r[5] * UNIT + y / 2 * (uint64_t)r[3] + x;
    return true;
}

typedef struct {
    int n;
    struct {
        uint64_t from, to; /* to: the last byte */
    } part[RANGES];
} memory;

/* a line "from-to : System RAM" */
static bool range_of(const char *line, uint64_t *from, uint64_t *to) {
    static const char NAME[] = " : System RAM";
    char *end;
    *from = strtoull(line, &end, 16);
    if (end == line || *end != '-') return false;
    const char *second = end + 1;
    *to = strtoull(second, &end, 16);
    if (end == second || *to <= *from || strncmp(end, NAME, sizeof NAME - 1) != 0) return false;
    return end[sizeof NAME - 1] == '\n' || !end[sizeof NAME - 1];
}

static memory memory_of(const char *iomem) {
    memory m = { 0 };
    for (const char *line = iomem; line && m.n < RANGES; line = strchr(line, '\n')) {
        line += *line == '\n';
        if (*line != '-' && *line != '+' && range_of(line, &m.part[m.n].from, &m.part[m.n].to)) m.n++;
    }
    return m;
}

static bool holds(const memory *m, uint64_t from, uint64_t bytes) {
    for (int i = 0; i < m->n && bytes; i++)
        if (from >= m->part[i].from && from <= m->part[i].to && bytes - 1 <= m->part[i].to - from)
            return true;
    return false;
}

bool panel_is_memory(const char *iomem, uint64_t from, uint64_t bytes) {
    const memory m = memory_of(iomem);
    return holds(&m, from, bytes);
}

/* ---- the memory -------------------------------------------------------------------------------- */

static int mem = -1;
static memory ram;
static struct {
    uint64_t from;
    size_t size;
    uint8_t *at;
    unsigned used; /* when last, by `uses` */
} map[MAPS];
static unsigned uses;
static bool told; /* of a picture that is not in the memory */

/* the file as a text; what is beyond TEXT is left out: what is wanted stands at the beginning. false: not to
 * be read, or empty */
static bool read_text(const char *path, char *out) {
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    size_t n = 0;
    ssize_t got = 0;
    while (n < TEXT - 1 && (got = read(fd, out + n, TEXT - 1 - n)) > 0) n += (size_t)got;
    close(fd);
    out[n] = 0;
    return got >= 0 && n > 0;
}

bool panel_open(char *why, size_t n) {
    static char text[TEXT];
    if (mem >= 0) return true;
    const char *path = env_or("FPV_IOMEM", "/proc/iomem");
    if (!read_text(path, text)) {
        snprintf(why, n, "%s is not to be read", path);
        return false;
    }
    ram = memory_of(text);
    if (!ram.n) { /* who may not see the addresses is told only zeros */
        snprintf(why, n, "%s does not say what is memory", path);
        return false;
    }
    mem = open(env_or("FPV_MEM", "/dev/mem"), O_RDONLY | O_CLOEXEC);
    if (mem < 0) snprintf(why, n, "/dev/mem: %s", strerror(errno));
    told = false;
    return mem >= 0;
}

static void unmap(int i) {
    if (map[i].at) munmap(map[i].at, map[i].size);
    map[i].at = NULL;
}

void panel_close(void) {
    for (int i = 0; i < MAPS; i++) unmap(i);
    if (mem >= 0) close(mem);
    mem = -1;
}

/* The memory from `from` on, of which `bytes` are read. It stays mapped at least until MAPS - 1 other places
 * have been asked for: the one that was used longest ago makes way. */
static const uint8_t *mapped(uint64_t from, uint64_t bytes) {
    const uint64_t page = (uint64_t)sysconf(_SC_PAGESIZE), in = from % page;
    const size_t size = (size_t)((in + bytes + page - 1) / page * page);
    int i = 0;
    uses++;
    for (int k = 0; k < MAPS; k++) {
        if (map[k].at && map[k].from == from - in && map[k].size == size) {
            map[k].used = uses;
            return map[k].at + in;
        }
        if (!map[k].at || (map[i].at && uses - map[k].used > uses - map[i].used)) i = k;
    }
    void *at = mmap(NULL, size, PROT_READ, MAP_SHARED, mem, (off_t)(from - in));
    if (at == MAP_FAILED) return NULL;
    unmap(i);
    map[i].used = uses;
    map[i].from = from - in;
    map[i].size = size;
    map[i].at = at;
    return map[i].at + in;
}

/* The decoder writes past the processor's cache: what the cache still has of these bytes is dropped before
 * they are read. Arm allows it to programs on Linux (DC CIVAC); nothing of ours is in these lines. */
static void drop(const uint8_t *at, size_t n) {
#ifdef __aarch64__
    for (uintptr_t p = (uintptr_t)at & ~(uintptr_t)63; p < (uintptr_t)at + n; p += 64)
        __asm__ volatile("dc civac, %0" ::"r"(p) : "memory");
#else
    (void)at;
    (void)n;
#endif
}
static void dropped(void) {
#ifdef __aarch64__
    __asm__ volatile("dsb sy" ::: "memory");
#endif
}

static uint64_t y_bytes(const panel_video *v) { return (uint64_t)v->stride * (uint64_t)v->h; }
static uint64_t uv_bytes(const panel_video *v) { return (uint64_t)v->uv_stride * (uint64_t)(v->h / 2); }

bool panel_look(panel_video *v) {
    static char regcfg[TEXT], plane[TEXT];
    static uint64_t asked;
    if (mem < 0 || !read_text(env_or("FPV_REGCFG", "/proc/display/regcfg"), regcfg)) return false;
    const uint64_t now = now_us();
    if (!asked || now - asked >= PLANE_US) {
        asked = read_text(env_or("FPV_DISPLAY", "/proc/display/plane"), plane) ? now : 0;
        if (!asked) return false;
    }
    if (!panel_parse(regcfg, plane, v)) return false;
    if (holds(&ram, v->y, y_bytes(v)) && holds(&ram, v->uv, uv_bytes(v))) return true;
    if (!told) vlog("panel: the picture is not in the memory: %llx", (unsigned long long)v->y);
    told = true;
    return false;
}

bool panel_copy(const panel_video *v, int scale, dframe_t *out) {
    const uint8_t *y = mapped(v->y, y_bytes(v)), *uv = mapped(v->uv, uv_bytes(v));
    const int w = v->w / scale & ~1, h = v->h / scale & ~1;
    const size_t len = (size_t)w * (size_t)h * 3 / 2, wide = (size_t)v->w;
    uint8_t *data = y && uv && w && h ? malloc(len) : NULL;
    if (!data) return false;
    for (int r = 0; r < h; r++) drop(y + (size_t)(r * scale) * (size_t)v->stride, wide);
    for (int r = 0; r < h / 2; r++) drop(uv + (size_t)(r * scale) * (size_t)v->uv_stride, wide);
    dropped();
    uint8_t *d = data;
    for (int r = 0; r < h; r++, d += w) {
        const uint8_t *from = y + (size_t)(r * scale) * (size_t)v->stride;
        for (int x = 0; x < w; x++) d[x] = from[x * scale];
    }
    for (int r = 0; r < h / 2; r++, d += w) {
        const uint8_t *from = uv + (size_t)(r * scale) * (size_t)v->uv_stride;
        for (int x = 0; x < w; x += 2) {
            d[x] = from[x * scale];
            d[x + 1] = from[x * scale + 1];
        }
    }
    *out = (dframe_t){ .data = data, .len = len, .w = w, .h = h };
    return true;
}

/* ---- telling pictures apart ---------------------------------------------------------------------- */

/* the i-th of n places over a length */
static int place(int i, int n, int length) { return (2 * i + 1) * length / (2 * n); }

bool panel_sign_of(const panel_video *v, int scale, panel_sign *s) {
    const uint8_t *y = mapped(v->y, y_bytes(v));
    if (!y) return false;
    const int w = v->w / scale & ~1, h = v->h / scale & ~1; /* as panel_copy */
    for (int j = 0; j < PANEL_SIGN_H; j++) {
        const uint8_t *row = y + (size_t)(place(j, PANEL_SIGN_H, h) * scale) * (size_t)v->stride;
        drop(row, (size_t)v->w);
        dropped();
        for (int i = 0; i < PANEL_SIGN_W; i++) s->px[j][i] = row[place(i, PANEL_SIGN_W, w) * scale];
    }
    return true;
}

void panel_sign_frame(const dframe_t *f, panel_sign *s) {
    for (int j = 0; j < PANEL_SIGN_H; j++)
        for (int i = 0; i < PANEL_SIGN_W; i++)
            s->px[j][i] = f->data[place(j, PANEL_SIGN_H, f->h) * f->w + place(i, PANEL_SIGN_W, f->w)];
}

unsigned panel_sign_apart(const panel_sign *a, const panel_sign *b) {
    unsigned sum = 0;
    for (int j = 0; j < PANEL_SIGN_H; j++)
        for (int i = 0; i < PANEL_SIGN_W; i++) sum += (unsigned)abs(a->px[j][i] - b->px[j][i]);
    return sum;
}
