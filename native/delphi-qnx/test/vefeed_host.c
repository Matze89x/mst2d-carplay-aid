/* Computer test of the factory-encoder feed: the real decoder source (host build of the same FFmpeg), the real feed module with its hook function
 * called directly, and a stand-in for VE_Encode. Checks that the phone picture lands in the buffer exactly as the fitting routine makes it, and that
 * in every doubtful case the buffer stays as the factory wrote it. Usage: vefeed_host <annexb.h264> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dcc_vefeed.h"
#include "dcc_feed.h"

int dcc_dec_open(void);
void dcc_dec_close(void);
int dcc_dec_decode(const uint8_t *au, size_t length, struct dcc_i420_source *out);
int dcc_vefeed_host_attach(int (*real)(void *, uint32_t *, void *, uint32_t), uint32_t (*clock_ms)(void));
extern uint8_t *dcc_vefeed_host_base;
int dcc_vefeed_host_call(void *ctx, uint32_t *req, void *rsp, uint32_t timeout);

static uint32_t clk = 5000u;
static uint32_t clock_now(void) { return clk; }
static int real_calls;
static int real_ve(void *c, uint32_t *r, void *p, uint32_t t) { (void)c; (void)r; (void)p; (void)t; ++real_calls; return 0; }

/* splits the Annex B file into access units at the start of every picture NAL (types 1 and 5 whose first_mb is 0 -> first byte after the header >= 0x80) */
static size_t next_au(const uint8_t *d, size_t n, size_t from)
{
    size_t i;
    for (i = from + 4; i + 5 < n; ++i)
        if (d[i] == 0 && d[i + 1] == 0 && d[i + 2] == 1) {
            unsigned t = d[i + 3] & 0x1fu;
            if ((t == 1u || t == 5u) && (d[i + 4] & 0x80u)) return i > from && d[i - 1] == 0 ? i - 1 : i;
        }
    return n;
}

int main(int argc, char **argv)
{
    enum { STRIDE = 1024, ROWS = 376 };
    FILE *f;
    uint8_t *d, *buf, *want, *orig;
    size_t n, pos = 0, bytes = (size_t)STRIDE * ROWS * 3 / 2;
    struct dcc_i420_source src;
    uint32_t req[5];
    int rc = 0, published = 0;
    if (argc < 2 || !(f = fopen(argv[1], "rb"))) return 2;
    fseek(f, 0, SEEK_END); n = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
    d = malloc(n); if (!d || fread(d, 1, n, f) != n) return 2; fclose(f);
    buf = malloc(bytes); want = malloc(bytes); orig = malloc(bytes);
    dcc_vefeed_host_attach(real_ve, clock_now);
    if (dcc_dec_open() != 0) { printf("decoder open failed\n"); return 1; }
    memset(orig, 0x77, bytes);
    req[0] = 1; dcc_vefeed_host_base = buf - 16; req[1] = 16; req[2] = (uint32_t)bytes; req[3] = 0; req[4] = 0;
    /* before any picture, and switched off: the factory buffer is untouched */
    memcpy(buf, orig, bytes); dcc_vefeed_enable(0); dcc_vefeed_host_call(0, req, 0, 0);
    if (memcmp(buf, orig, bytes)) { printf("off: buffer changed\n"); rc = 1; }
    dcc_vefeed_enable(1); dcc_vefeed_host_call(0, req, 0, 0);
    if (memcmp(buf, orig, bytes)) { printf("no picture: buffer changed\n"); rc = 1; }
    while (pos < n) {
        size_t end = next_au(d, n, pos);
        int r = dcc_dec_decode(d + pos, end - pos, &src);
        pos = end;
        if (r > 0) {
            struct dcc_nv12_target t = {want, STRIDE, ROWS, 1010, 376};
            src.full = 0;      /* the range change has its own test (vefeed_range_host.c) */
            dcc_vefeed_publish(&src, clk);
            memcpy(buf, orig, bytes); dcc_vefeed_host_call(0, req, 0, 0);
            memcpy(want, orig, bytes);
            if (dcc_nv12_fit(&t, &src) != 0 || memcmp(buf, want, bytes)) { printf("picture %d: buffer differs from the fitted phone picture\n", published); rc = 1; break; }
            ++published;
            clk += 200u;
        }
    }
    if (published < 100) { printf("only %d pictures decoded\n", published); rc = 1; }
    /* a buffer that does not fit the window: the factory buffer stays */
    clk -= 100u; req[2] = 12346u; memcpy(buf, orig, bytes); dcc_vefeed_host_call(0, req, 0, 0);
    if (memcmp(buf, orig, bytes) || dcc_vefeed_get_stats()->pass_geometry < 1u) { printf("odd size: buffer changed\n"); rc = 1; }
    req[2] = (uint32_t)bytes;
    /* a picture that is too old: the factory buffer stays */
    clk += DCC_FEED_MAX_AGE_MS + 300u; memcpy(buf, orig, bytes); dcc_dec_close();
    dcc_vefeed_host_call(0, req, 0, 0);
    if (memcmp(buf, orig, bytes) || dcc_vefeed_get_stats()->pass_old < 1u) { printf("old picture: buffer changed\n"); rc = 1; }
    if (real_calls < 1) { printf("original VE_Encode not called\n"); rc = 1; }
    if (!rc) printf("vefeed ok: %d pictures, original called %d times, stats put=%u\n", published, real_calls, (unsigned)dcc_vefeed_get_stats()->put);
    return rc;
}
