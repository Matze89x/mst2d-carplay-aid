/* Computer test of the range change in src/ve_feed.c: a full-range picture (0..255) arrives in the factory buffer as limited range, a limited one
 * unchanged, and a second caller during a hand-over cannot happen in one thread (the guard is released: two calls in a row both put). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dcc_vefeed.h"
int dcc_vefeed_host_attach(int (*real)(void *, uint32_t *, void *, uint32_t), uint32_t (*clock_ms)(void));
extern uint8_t *dcc_vefeed_host_base;
int dcc_vefeed_host_call(void *ctx, uint32_t *req, void *rsp, uint32_t timeout);
static uint32_t clock_now(void) { return 5000u; }
static int real_ve(void *c, uint32_t *r, void *p, uint32_t t) { (void)c; (void)r; (void)p; (void)t; return 0; }
enum { W = 800, H = 480, STRIDE = 1024 };
static uint8_t y[W * H], u[W * H / 4], v[W * H / 4];
static int run(uint8_t luma, uint8_t cb, uint8_t cr, uint32_t full, uint8_t want_y, uint8_t want_u, uint8_t want_v)
{
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes);
    struct dcc_i420_source s = {y, u, v, W, W / 2, W / 2, W, H, 0};
    uint32_t req[5] = {1, 16, 0, 0, 0};
    int bad;
    s.full = full; req[2] = (uint32_t)bytes;
    memset(y, luma, sizeof y); memset(u, cb, sizeof u); memset(v, cr, sizeof v); memset(buf, 0x77, bytes);
    dcc_vefeed_host_base = buf - 16;
    dcc_vefeed_publish(&s, 5000u);
    dcc_vefeed_host_call(0, req, 0, 0);
    bad = buf[STRIDE * 200 + 400] != want_y || buf[STRIDE * H + STRIDE * 100 + 400] != want_u || buf[STRIDE * H + STRIDE * 100 + 401] != want_v;
    if (bad) printf("luma %u full %u: got %u %u %u\n", luma, (unsigned)full, buf[STRIDE * 200 + 400], buf[STRIDE * H + STRIDE * 100 + 400], buf[STRIDE * H + STRIDE * 100 + 401]);
    free(buf);
    return bad;
}
int main(void)
{
    int bad = 0;
    uint32_t before;
    dcc_vefeed_host_attach(real_ve, clock_now);
    dcc_vefeed_enable(1);
    bad += run(0, 128, 128, 1, 16, 128, 128);
    bad += run(255, 0, 255, 1, 235, 16, 240);
    bad += run(128, 128, 128, 1, 126, 128, 128);
    bad += run(0, 128, 128, 0, 0, 128, 128);
    bad += run(255, 0, 255, 0, 255, 0, 255);
    before = dcc_vefeed_get_stats()->put;
    bad += run(90, 128, 128, 1, 93, 128, 128);
    if (dcc_vefeed_get_stats()->put != before + 1u) { printf("guard not released\n"); ++bad; }
    printf(bad ? "vefeed range FAILED: %d\n" : "vefeed range ok\n", bad);
    return bad ? 1 : 0;
}
