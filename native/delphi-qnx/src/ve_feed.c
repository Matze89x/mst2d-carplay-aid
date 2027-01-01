#ifdef DCC_VEFEED_HOST          /* the computer test (test/vefeed_host.c) uses the C library of the computer and calls the hook function directly */
#include <string.h>
#else
#include "dcc_qnx.h"
#include "dcc_runtime_hook.h"
#endif
#include "dcc_vefeed.h"
#include "dcc_feed.h"
#include "dcc_decshare.h"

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
/* The window of the cluster in this car (dcc_feed.h): it starts with what the video part names (the kind seen at an earlier start, else the 12.3" one) and
 * follows the size of the encoder's input buffer as soon as a known one is seen. Written by the encoder thread only. */
static struct dcc_feed_window win = { 1u, DCC_FEED_WIDTH, DCC_FEED_HEIGHT, DCC_FEED_WIDTH };

/* Three picture buffers: the decoder side writes one that is neither the newest nor the one being read, so the hook never sees a half-written picture. */
static uint8_t pic[3][PIC_BYTES];
static uint32_t pic_w[3], pic_h[3];
static uint8_t pic_fitted[3];      /* 1 = the buffer already holds the window picture (NV12, the window size, rows without padding), 0 = the phone picture as decoded */
static volatile int ready = -1, reading = -1, held = -1;
/* Options (dcc_vefeed_options): fit the picture on the decoder side so that the encoder thread only copies; limit for the coded data to the cluster. */
static volatile int opt_prescale = 1;
static volatile uint32_t opt_limit_kbit;
static int32_t credit;             /* bytes the encoder may still produce before a new picture has to wait (may go below zero) */
static uint32_t credit_ms;
static int last_put_new;
static volatile uint32_t pic_ms;
static volatile int putting;
/* The decoder as a program of its own (dcc_decshare.h): when set, the pictures come out of its shared block instead of pic[]. */
static struct dcc_decshare *volatile share;
static uint32_t share_seen, share_ms;
static uint32_t last_new_ms;
static volatile uint32_t luma_want, luma_have;   /* beta.50: the measurement asks for the brightness of the next picture put (dcc_vefeed_ask_luma); luma_have = value + 1, 0 = none */
static volatile uint32_t gap_peak, delay_peak;   /* the largest values since the measurement took them last (dcc_vefeed_take_*) */
static volatile uint32_t alive_ms;      /* the phone said "I am here, nothing has changed" (0 = never) */
static uint32_t fresh(uint32_t picture_ms)
{
    uint32_t alive = alive_ms;
    return alive && picture_ms && (int32_t)(alive - picture_ms) > 0 ? alive : picture_ms;
}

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

/* 1 = a new picture may be shown: no limit set, or credit left. The credit fills with the limit's rate (at most 0.4 s worth) and is drawn down by what
 * the encoder produced (count()); the debt is bounded at one second, so a picture never waits longer than that. */
static int room(uint32_t now)
{
    uint32_t limit = opt_limit_kbit, passed;
    int32_t most;
    if (!limit || limit > 100000u || !now) return 1;
    passed = credit_ms ? now - credit_ms : 0u;
    if (passed > 2000u) passed = 2000u;
    credit_ms = now;
    most = (int32_t)(limit / 8u * 400u);
    credit += (int32_t)(limit / 8u * passed);
    if (credit > most) credit = most;
    return credit > 0;
}

/* What the encoder answered: { picture number, bytes taken, bytes produced }. Counted only when the answer fits the request. */
static void count(const uint32_t *req, const uint32_t *rsp)
{
    uint32_t n, limit = opt_limit_kbit;
    int32_t least;
    if (!rsp || rsp[0] != req[0] || rsp[1] != req[2]) return;
    n = rsp[2];
    if (!n || n > 1048576u) return;
    ++stats.out_frames; stats.out_bytes += n;
    if (n > stats.out_max) stats.out_max = n;
    if (!limit || limit > 100000u) return;
    least = -(int32_t)(limit / 8u * 1000u);
    credit -= (int32_t)n;
    if (credit < least) credit = least;
}

/* A new picture went to the encoder: the time since the one before. Pauses of more than 3 s are not counted (the phone sends nothing while its picture stands). */
static void gap(uint32_t now, int idx, uint32_t in_ms)
{
    static int last_idx = -1;
    static uint32_t last_pub;
    uint32_t pub = share ? share->published : stats.published, took;
    if (idx == last_idx && pub == last_pub) return;          /* the same picture again */
    last_idx = idx; last_pub = pub;
    /* beta.44: the delay of this project's own part: from the unit of the phone taken by the video part (in_ms) to its picture in the encoder buffer */
    if (in_ms && now && (uint32_t)(now - in_ms) < 10000u) {
        uint32_t late = now - in_ms;
        ++stats.delay_count; stats.delay_sum += late;
        if (late > stats.delay_max) stats.delay_max = late;
        if (late > delay_peak) delay_peak = late;
    }
    took = last_new_ms && now ? now - last_new_ms : 0u;
    last_new_ms = now;
    if (!took || took > 3000u) return;
    ++stats.gap_count; stats.gap_sum += took;
    if (took > stats.gap_max) stats.gap_max = took;
    if (took > gap_peak) gap_peak = took;
    if (took > 200u) ++stats.gap_over_200;
}

/* The same as below with the pictures of the decoder program: always fitted (800 x 480), only copied here. */
static void try_put_share(uint32_t *req, struct dcc_decshare *s)
{
    uint32_t stride = 0, now = clock_fn ? clock_fn() : 0u, y;
    int idx = s->ready, on_show = s->held;
    enum dcc_feed_verdict verdict;
    if (s->published != share_seen) { share_seen = s->published; share_ms = now; }
    if (idx >= 0 && on_show >= 0 && on_show != idx && !room(now)) { idx = on_show; ++stats.held; }
    else {
        s->reading = idx;
        __sync_synchronize();
        if (idx != s->ready) { idx = s->ready; s->reading = idx; __sync_synchronize(); }
    }
    if (idx < 0 || idx > 2) idx = -1;
    verdict = dcc_feed_decide(feed_on, idx >= 0, fresh(share_ms), now, req[2], &stride);
    if (!clock_fn || !now) verdict = feed_on ? DCC_FEED_PASS_OLD : DCC_FEED_PASS_OFF;
    /* a picture fitted to the other window (only right after the cluster was recognised): the factory map stays until the next picture */
    if (verdict == DCC_FEED_PUT && (s->pic_w[idx] != win.width || s->pic_h[idx] != win.height)) verdict = DCC_FEED_PASS_GEOMETRY;
    switch (verdict) {
    case DCC_FEED_PASS_OFF: ++stats.pass_off; break;
    case DCC_FEED_PASS_NO_PICTURE: ++stats.pass_no_picture; break;
    case DCC_FEED_PASS_OLD: ++stats.pass_old; break;
    case DCC_FEED_PASS_GEOMETRY: ++stats.pass_geometry; break;
    case DCC_FEED_PUT: {
        uint8_t *to = BUFFER_POINTER(req[1]);
        for (y = 0; y < win.height * 3u / 2u; ++y) memcpy(to + (size_t)y * stride, s->pic[idx] + (size_t)y * win.width, win.width);
        ++stats.put; ++stats.put_fitted; ++stats.put_extern; s->held = idx;
        gap(now, idx, s->pic_in_ms[idx]);
        if (luma_want) { luma_have = dcc_nv12_mean(to, stride, win.width, win.height) + 1u; luma_want = 0; }
        break; }
    }
    s->reading = -1;
}

/* The size of the encoder's input buffer names the cluster. A change (at most once after a start, when the kind kept from before was the other one, or
 * none was kept) is passed on to the decoder program; pictures fitted to the other window are not shown. */
static void window_look(uint32_t bytes)
{
    struct dcc_feed_window seen;
    int known = dcc_feed_window(bytes, &seen);
    struct dcc_decshare *ext = share;
    if (!stats.first_bytes) { stats.first_bytes = bytes; stats.first_stride = known ? seen.stride : 0u; }
    if (!known) return;
    stats.window_kind = seen.kind;
    if (seen.kind == win.kind) return;
    win = seen;
    ++stats.window_changes;
    if (ext) { ext->width = seen.width; ext->height = seen.height; __sync_synchronize(); }
}

static void try_put(uint32_t *req)
{
    uint32_t stride = 0, now = clock_fn ? clock_fn() : 0u;
    int idx = ready;
    enum dcc_feed_verdict verdict;
    struct dcc_decshare *ext = share;
    window_look(req[2]);
    if (ext) { try_put_share(req, ext); return; }
    /* limit used up: the picture already on show is handed over again (it costs the encoder next to nothing), the newer one waits */
    if (idx >= 0 && held >= 0 && held != idx && !room(now)) { idx = held; ++stats.held; last_put_new = 0; }
    else {
        reading = idx;
        if (idx != ready) { idx = ready; reading = idx; }
        last_put_new = 1;
    }
    verdict = dcc_feed_decide(feed_on, idx >= 0, fresh(pic_ms), now, req[2], &stride);
    if (!clock_fn || !now) verdict = feed_on ? DCC_FEED_PASS_OLD : DCC_FEED_PASS_OFF;
    switch (verdict) {
    case DCC_FEED_PASS_OFF: ++stats.pass_off; break;
    case DCC_FEED_PASS_NO_PICTURE: ++stats.pass_no_picture; break;
    case DCC_FEED_PASS_OLD: ++stats.pass_old; break;
    case DCC_FEED_PASS_GEOMETRY: ++stats.pass_geometry; break;
    case DCC_FEED_PUT: {
        struct dcc_nv12_target t;
        struct dcc_i420_source s;
        uint32_t w = pic_w[idx], h = pic_h[idx], y;
        if (pic_fitted[idx]) {
            uint8_t *to = BUFFER_POINTER(req[1]);
            if (w != win.width || h != win.height) { ++stats.pass_geometry; break; }   /* fitted to the other window: wait for the next picture */
            for (y = 0; y < win.height * 3u / 2u; ++y) memcpy(to + (size_t)y * stride, pic[idx] + (size_t)y * win.width, win.width);
            ++stats.put; ++stats.put_fitted; held = idx;
            gap(now, idx, pic_ms);
            if (luma_want) { luma_have = dcc_nv12_mean(to, stride, win.width, win.height) + 1u; luma_want = 0; }
            break;
        }
        t.data = BUFFER_POINTER(req[1]); t.stride = stride; t.buffer_rows = win.height; t.width = win.width; t.height = win.height;
        s.y = pic[idx]; s.u = pic[idx] + (size_t)w * h; s.v = s.u + (size_t)(w / 2u) * (h / 2u);
        s.y_stride = w; s.u_stride = w / 2u; s.v_stride = w / 2u; s.width = w; s.height = h; s.full = 0;
        if (dcc_nv12_fit(&t, &s) == 0) {
            ++stats.put; held = idx; gap(now, idx, pic_ms);
            if (luma_want) { luma_have = dcc_nv12_mean(t.data, stride, win.width, win.height) + 1u; luma_want = 0; }
        } else ++stats.pass_geometry;
        break; }
    }
    reading = -1;
}

/* Eight colour bars in limited range and one white stripe that moves with every picture. It needs neither a phone nor the decoder: when it is seen in the
 * cluster, everything from the factory encoder on works with pictures of this project. 1 = drawn. */
static volatile int test_on;
static int put_test(uint32_t *req)
{
    static const uint8_t bar[8][3] = { {235, 128, 128}, {210, 16, 146}, {170, 166, 16}, {145, 54, 34}, {106, 202, 222}, {81, 90, 240}, {41, 240, 110}, {16, 128, 128} };
    static uint8_t luma[DCC_FEED_MAX_WIDTH], chroma[DCC_FEED_MAX_WIDTH];
    static uint32_t at;
    struct dcc_feed_window w;
    uint32_t stride, x, y, b = 0, edge;
    uint8_t *to;
    window_look(req[2]);
    if (!dcc_feed_window(req[2], &w)) return 0;
    stride = w.stride; edge = w.width / 8u;
    for (x = 0; x < w.width; x += 2u) {
        const uint8_t *c;
        if (x >= edge && b < 7u) { ++b; edge += w.width / 8u; }
        c = x - at < 16u ? bar[0] : bar[b];
        luma[x] = c[0]; luma[x + 1u] = c[0]; chroma[x] = c[1]; chroma[x + 1u] = c[2];
    }
    at += 8u;
    if (at + 16u > w.width) at = 0;
    to = BUFFER_POINTER(req[1]);
    for (y = 0; y < w.height; ++y) memcpy(to + (size_t)y * stride, luma, w.width);
    for (; y < w.height * 3u / 2u; ++y) memcpy(to + (size_t)y * stride, chroma, w.width);
    ++stats.put_test;
    return 1;
}

static int ve_encode_hook(void *ctx, uint32_t *req, void *rsp, uint32_t timeout)
{
    int mine, rc;
    uint32_t before;
    ++stats.calls;
    /* one thread at a time: a second caller that arrives meanwhile leaves its buffer as the factory wrote it */
    mine = req && req[1] && req[2] && __sync_bool_compare_and_swap(&putting, 0, 1);
    before = stats.put;
    if (mine && !(test_on && put_test(req))) try_put(req);
    rc = real_ve_encode(ctx, req, rsp, timeout);
    if (mine) { if (!rc && stats.put != before) count(req, (const uint32_t *)rsp); __sync_synchronize(); putting = 0; }
    return rc;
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

void dcc_vefeed_enable(int on) { feed_on = on; if (!on) held = -1; }
void dcc_vefeed_test(int on) { test_on = on; }
void dcc_vefeed_alive(uint32_t now_ms) { alive_ms = now_ms; }
/* NULL = the decoder inside this process (pic[]); otherwise the shared block of the decoder program. Set by the video part's worker only. */
void dcc_vefeed_share(struct dcc_decshare *block)
{
    if (block) { block->width = win.width; block->height = win.height; }
    share = block; share_seen = block ? block->published : 0u; share_ms = 0u;
}
/* The kind of cluster seen at an earlier start (1 or 2; anything else = the 12.3" one). Called once, before the hook is installed. */
void dcc_vefeed_window(uint32_t kind) { dcc_feed_window_of(kind, &win); }
void dcc_vefeed_options(int prescale, uint32_t limit_kbit)
{
    opt_prescale = prescale ? 1 : 0;
    if (limit_kbit != opt_limit_kbit && limit_kbit <= 100000u) { credit = (int32_t)(limit_kbit / 8u * 400u); credit_ms = 0; }   /* a new limit starts with full credit */
    opt_limit_kbit = limit_kbit; 
    stats.limit_kbit = limit_kbit; stats.prescale = (uint32_t)(prescale ? 1 : 0);
}

void dcc_vefeed_publish(const struct dcc_i420_source *source, uint32_t now_ms)
{
    uint32_t w, h, y;
    const uint8_t *ty, *tc;
    int idx;
    if (!source || !source->y || !source->u || !source->v) return;
    w = source->width; h = source->height;
    if (!w || !h || (w | h) & 1u || w > PIC_MAX_W || h > PIC_MAX_H) return;
    for (idx = 0; idx < 3; ++idx) if (idx != ready && idx != reading && idx != held) break;
    if (idx == 3) return;
    if (opt_prescale) {
        /* fitted here, on the decoder's thread: the encoder thread of the factory then only copies 800 x 480 */
        struct dcc_nv12_target t;
        const uint32_t ww = win.width, wh = win.height;      /* one reading: the encoder thread may change the window meanwhile */
        size_t i, n = (size_t)ww * wh;
        t.data = pic[idx]; t.stride = ww; t.buffer_rows = wh; t.width = ww; t.height = wh;
        if (dcc_nv12_fit(&t, source) != 0) return;
        if (source->full) {
            if (!limit_ready) limit_tables();
            for (i = 0; i < n; ++i) pic[idx][i] = limit_y[pic[idx][i]];
            for (i = n; i < n + n / 2u; ++i) pic[idx][i] = limit_c[pic[idx][i]];
        }
        pic_fitted[idx] = 1; pic_w[idx] = ww; pic_h[idx] = wh;
        pic_ms = now_ms;
        __sync_synchronize();
        ready = idx;
        ++stats.published;
        return;
    }
    pic_fitted[idx] = 0;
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
/* The largest gap / delay since the last call, then it starts again at 0 (for the lines of the measurement over time, dcc_measure.h). */
uint32_t dcc_vefeed_take_gap_peak(void) { uint32_t v = gap_peak; gap_peak = 0; return v; }
uint32_t dcc_vefeed_take_delay_peak(void) { uint32_t v = delay_peak; delay_peak = 0; return v; }
/* beta.50: the brightness of one picture for the measurement (only asked with the debug file): ask, and take the answer at a later turn. */
void dcc_vefeed_ask_luma(void) { luma_want = 1; }
uint32_t dcc_vefeed_peek_luma(void) { return luma_have; }
uint32_t dcc_vefeed_take_luma(void) { uint32_t v = luma_have; luma_have = 0; return v; }
