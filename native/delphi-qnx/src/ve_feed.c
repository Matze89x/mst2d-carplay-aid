#ifdef DCC_VEFEED_HOST          /* the computer test (test/vefeed_host.c) uses the C library of the computer and calls the hook function directly */
#include <string.h>
#else
#include "dcc_qnx.h"
#include "dcc_runtime_hook.h"
#endif
#include "dcc_vefeed.h"
#include "dcc_feed.h"

/* VE_Encode of the NavigationServer of the EU firmware P0879D (statically linked, stripped; found by its trace texts): VE_Encode(ctx, req, rsp, timeout)
 * with req = { frame number, pointer into the mapped input buffer, bytes, output pointer, output size }. The encoder reads the buffer by DMA. */
#ifndef DCC_VEFEED_HOST
/* The decoder library names the C library's stderr in code that never runs (the decoder is silenced). A private, hidden symbol of this name keeps the
 * library from importing a data symbol of the radio's C library at load time, and cannot take the place of the real one for any other part. */
__attribute__((visibility("hidden"))) char _Stderr[512];
#endif
#define VE_ENCODE_ADDRESS 0x00252758u
#define PIC_MAX_W 1280u
#define PIC_MAX_H 720u
#define PIC_BYTES (PIC_MAX_W * PIC_MAX_H * 3u / 2u)

#ifndef DCC_VEFEED_HOST
static const uint32_t ve_words[8] = {0xe92d4010u, 0xe24dd030u, 0xe59f436cu, 0xe08f4004u, 0xe58d0014u, 0xe58d1010u, 0xe58d200cu, 0xe58d3008u};
#endif

#ifdef DCC_VEFEED_HOST
uint8_t *dcc_vefeed_host_base;   /* a computer has 64-bit pointers: the test passes an offset instead */
#define BUFFER_POINTER(value) (dcc_vefeed_host_base + (value))
#else
#define BUFFER_POINTER(value) ((uint8_t *)(uintptr_t)(value))
#endif
typedef int (*ve_encode_fn)(void *, uint32_t *, void *, uint32_t);
static ve_encode_fn real_ve_encode;
static uint32_t (*clock_fn)(void);
static struct dcc_vefeed_stats stats;
static volatile int feed_on;

/* Three picture buffers: the decoder side writes one that is neither the newest nor the one being read, so the hook never sees a half-written picture. */
static uint8_t pic[3][PIC_BYTES];
static uint32_t pic_w[3], pic_h[3];
static volatile int ready = -1, reading = -1;
static volatile uint32_t pic_ms;
static volatile int putting;

/* An iPhone sends full range (luma 0..255) and says so in its stream; the cluster is coded for limited range (16..235 luma, 16..240 chroma). Unchanged,
 * the dark and the light end would be cut off or shifted. Two tables, filled once by the decoder thread. */
static uint8_t limit_y[256], limit_c[256];
static int limit_ready;
static void limit_tables(void)
{
    uint32_t i;
    for (i = 0; i < 256u; ++i) { limit_y[i] = (uint8_t)(16u + (i * 219u + 127u) / 255u); limit_c[i] = (uint8_t)(16u + (i * 224u + 127u) / 255u); }
    limit_ready = 1;
}
static void row(uint8_t *to, const uint8_t *from, uint32_t n, const uint8_t *table)
{
    uint32_t x;
    if (!table) { memcpy(to, from, n); return; }
    for (x = 0; x < n; ++x) to[x] = table[from[x]];
}

static void try_put(uint32_t *req)
{
    uint32_t stride = 0, now = clock_fn ? clock_fn() : 0u;
    int idx = ready;
    enum dcc_feed_verdict verdict;
    if (!stats.first_bytes) { stats.first_bytes = req[2]; stats.first_stride = dcc_feed_stride(req[2], DCC_FEED_HEIGHT); }
    reading = idx;
    if (idx != ready) { idx = ready; reading = idx; }
    verdict = dcc_feed_decide(feed_on, idx >= 0, pic_ms, now, req[2], &stride);
    if (!clock_fn || !now) verdict = feed_on ? DCC_FEED_PASS_OLD : DCC_FEED_PASS_OFF;
    switch (verdict) {
    case DCC_FEED_PASS_OFF: ++stats.pass_off; break;
    case DCC_FEED_PASS_NO_PICTURE: ++stats.pass_no_picture; break;
    case DCC_FEED_PASS_OLD: ++stats.pass_old; break;
    case DCC_FEED_PASS_GEOMETRY: ++stats.pass_geometry; break;
    case DCC_FEED_PUT: {
        struct dcc_nv12_target t;
        struct dcc_i420_source s;
        uint32_t w = pic_w[idx], h = pic_h[idx];
        t.data = BUFFER_POINTER(req[1]); t.stride = stride; t.buffer_rows = DCC_FEED_HEIGHT; t.width = DCC_FEED_WIDTH; t.height = DCC_FEED_HEIGHT;
        s.y = pic[idx]; s.u = pic[idx] + (size_t)w * h; s.v = s.u + (size_t)(w / 2u) * (h / 2u);
        s.y_stride = w; s.u_stride = w / 2u; s.v_stride = w / 2u; s.width = w; s.height = h; s.full = 0;
        if (dcc_nv12_fit(&t, &s) == 0) ++stats.put; else ++stats.pass_geometry;
        break; }
    }
    reading = -1;
}

static int ve_encode_hook(void *ctx, uint32_t *req, void *rsp, uint32_t timeout)
{
    ++stats.calls;
    /* one thread at a time: a second caller that arrives meanwhile leaves its buffer as the factory wrote it */
    if (req && req[1] && req[2] && __sync_bool_compare_and_swap(&putting, 0, 1)) { try_put(req); __sync_synchronize(); putting = 0; }
    return real_ve_encode(ctx, req, rsp, timeout);
}

#ifdef DCC_VEFEED_HOST
int dcc_vefeed_host_attach(ve_encode_fn real, uint32_t (*clock_ms)(void)) { real_ve_encode = real; clock_fn = clock_ms; return 0; }
int dcc_vefeed_host_call(void *ctx, uint32_t *req, void *rsp, uint32_t timeout) { return ve_encode_hook(ctx, req, rsp, timeout); }
#else
int dcc_vefeed_install(uint32_t (*clock_ms)(void))
{
    struct dcc_hook_diag diag;
    const uint32_t *code = (const uint32_t *)(uintptr_t)VE_ENCODE_ADDRESS;
    unsigned i;
    clock_fn = clock_ms;
    for (i = 0; i < 8u; ++i) if (code[i] != ve_words[i]) { stats.install_step = 100u + i; return -1; }   /* another firmware: no hook */
    real_ve_encode = (ve_encode_fn)dcc_runtime_hook_install_ex(dcc_qnx_mem_ops(), (void *)(uintptr_t)VE_ENCODE_ADDRESS, (void *)ve_encode_hook, ve_words,
                                                               DCC_ARM32_COPY_TWO, 0u, 1, &diag);
    stats.install_step = diag.step; stats.install_err = diag.err;
    if (!real_ve_encode) { if (!stats.install_step) stats.install_step = 99u; return -2; }
    return 0;
}

#endif

void dcc_vefeed_enable(int on) { feed_on = on; }

void dcc_vefeed_publish(const struct dcc_i420_source *source, uint32_t now_ms)
{
    uint32_t w, h, y;
    const uint8_t *ty, *tc;
    int idx;
    if (!source || !source->y || !source->u || !source->v) return;
    w = source->width; h = source->height;
    if (!w || !h || (w | h) & 1u || w > PIC_MAX_W || h > PIC_MAX_H) return;
    for (idx = 0; idx < 3; ++idx) if (idx != ready && idx != reading) break;
    if (idx == 3) return;
    if (source->full && !limit_ready) limit_tables();
    ty = source->full ? limit_y : NULL; tc = source->full ? limit_c : NULL;
    for (y = 0; y < h; ++y) row(pic[idx] + (size_t)y * w, source->y + (size_t)y * source->y_stride, w, ty);
    for (y = 0; y < h / 2u; ++y) row(pic[idx] + (size_t)w * h + (size_t)y * (w / 2u), source->u + (size_t)y * source->u_stride, w / 2u, tc);
    for (y = 0; y < h / 2u; ++y) row(pic[idx] + (size_t)w * h + (size_t)(w / 2u) * (h / 2u) + (size_t)y * (w / 2u), source->v + (size_t)y * source->v_stride, w / 2u, tc);
    pic_w[idx] = w; pic_h[idx] = h;
    pic_ms = now_ms;
    __sync_synchronize();
    ready = idx;
    ++stats.published;
}

const struct dcc_vefeed_stats *dcc_vefeed_get_stats(void) { return &stats; }
