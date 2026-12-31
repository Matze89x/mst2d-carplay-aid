/* Computer test of the range change in src/ve_feed.c: a full-range picture (0..255) arrives in the factory buffer as limited range, a limited one
 * unchanged, and a second caller during a hand-over cannot happen in one thread (the guard is released: two calls in a row both put). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dcc_vefeed.h"
#include "dcc_decshare.h"
#include "dcc_feed.h"
int dcc_vefeed_host_attach(int (*real)(void *, uint32_t *, void *, uint32_t), uint32_t (*clock_ms)(void));
extern uint8_t *dcc_vefeed_host_base;
int dcc_vefeed_host_call(void *ctx, uint32_t *req, void *rsp, uint32_t timeout);
static uint32_t clk = 5000u, produce;
static uint32_t clock_now(void) { return clk; }
/* stands in for the factory encoder: answers { picture number, bytes taken, bytes produced } */
static int real_ve(void *c, uint32_t *r, void *p, uint32_t t) { uint32_t *rsp = p; (void)c; (void)t; if (rsp) { rsp[0] = r[0]; rsp[1] = r[2]; rsp[2] = produce; } return 0; }
/* the window of the build: 800 x 480 in rows of 800 bytes (12.3" cluster), or 1010 x 376 in rows of 1024 (10.25" cluster) */
enum { W = DCC_FEED_WIDTH, H = DCC_FEED_HEIGHT, STRIDE = W == 1010 ? 1024 : W, B = W / 8 };
static uint8_t y[W * H], u[W * H / 4], v[W * H / 4];
static int run(uint8_t luma, uint8_t cb, uint8_t cr, uint32_t full, uint8_t want_y, uint8_t want_u, uint8_t want_v)
{
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes);
    struct dcc_i420_source s = {y, u, v, W, W / 2, W / 2, W, H, 0};
    uint32_t req[5] = {1, 16, 0, 0, 0}, rsp[3] = {0, 0, 0};
    int bad;
    s.full = full; req[2] = (uint32_t)bytes;
    memset(y, luma, sizeof y); memset(u, cb, sizeof u); memset(v, cr, sizeof v); memset(buf, 0x77, bytes);
    dcc_vefeed_host_base = buf - 16;
    dcc_vefeed_publish(&s, clk);
    dcc_vefeed_host_call(0, req, rsp, 0);
    bad = buf[STRIDE * 200 + 400] != want_y || buf[STRIDE * H + STRIDE * 100 + 400] != want_u || buf[STRIDE * H + STRIDE * 100 + 401] != want_v;
    if (bad) printf("luma %u full %u: got %u %u %u\n", luma, (unsigned)full, buf[STRIDE * 200 + 400], buf[STRIDE * H + STRIDE * 100 + 400], buf[STRIDE * H + STRIDE * 100 + 401]);
    free(buf);
    return bad;
}
/* The decoder program's shared block: its newest picture is copied, marked as on show, and the block is left alone again afterwards. */
static struct dcc_decshare block;
static int from_program(void)
{
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes);
    uint32_t req[5] = {1, 16, 0, 0, 0}, rsp[3] = {0, 0, 0}, before = dcc_vefeed_get_stats()->put_extern;
    int bad = 0;
    req[2] = (uint32_t)bytes; memset(buf, 0x77, bytes);
    dcc_vefeed_host_base = buf - 16;
    block.ready = -1; block.reading = -1; block.held = -1;
    dcc_vefeed_share(&block);
    dcc_vefeed_host_call(0, req, rsp, 0);                                   /* no picture yet: the factory buffer stays */
    if (buf[STRIDE * 200 + 400] != 0x77) { printf("program: buffer touched without a picture\n"); ++bad; }
    memset(block.pic[1], 99, sizeof block.pic[1]); block.pic_w[1] = W; block.pic_h[1] = H; block.ready = 1; block.published = 1;
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (buf[STRIDE * 200 + 400] != 99 || buf[STRIDE * 200 + W - 1] != 99 || (STRIDE > W && buf[STRIDE * 200 + W] != 0x77)) { printf("program: picture not copied row by row\n"); ++bad; }
    if (block.held != 1 || block.reading != -1 || dcc_vefeed_get_stats()->put_extern != before + 1u) { printf("program: marks wrong\n"); ++bad; }
    block.ready = 7;                                                          /* a broken index is never used */
    memset(buf, 0x77, bytes);
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (buf[STRIDE * 200 + 400] != 0x77) { printf("program: broken index used\n"); ++bad; }
    dcc_vefeed_share(NULL);
    free(buf);
    return bad;
}
/* the test picture: bars without any phone picture, nothing written beside the window, off again on demand */
static int test_picture(void)
{
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes + 64);
    uint32_t req[5] = {1, 16, 0, 0, 0};
    int bad = 0, i;
    req[2] = (uint32_t)bytes; memset(buf, 0x77, bytes + 64); dcc_vefeed_host_base = buf - 16;
    dcc_vefeed_enable(0); dcc_vefeed_test(1);
    for (i = 0; i < 300; ++i) dcc_vefeed_host_call(0, req, 0, 0);
    for (i = 0; i < 8; ++i) if (buf[STRIDE * 100 + B * i + B / 2] == 0x77 || (i && buf[STRIDE * 300 + B * i + B / 2] == buf[STRIDE * 300 + B * i - B / 2])) { printf("test picture: bar %d\n", i); ++bad; }
    if ((STRIDE > W && (buf[STRIDE * (H - 1) + W] != 0x77 || buf[STRIDE * (H * 3 / 2 - 1) + W] != 0x77)) || buf[bytes] != 0x77 || buf[STRIDE * (H * 3 / 2 - 1) + W - 1] != 128) { printf("test picture: edges\n"); ++bad; }
    if (dcc_vefeed_get_stats()->put_test != 300u) { printf("test picture: count\n"); ++bad; }
    dcc_vefeed_test(0); memset(buf, 0x77, bytes); dcc_vefeed_host_call(0, req, 0, 0);
    if (buf[STRIDE * 100 + 100] != 0x77) { printf("test picture: does not go off\n"); ++bad; }
    dcc_vefeed_enable(1); free(buf);
    return bad;
}
/* a picture that stands: sign of life keeps it, silence gives the map back */
static int standing(void)
{
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes);
    uint32_t req[5] = {1, 16, 0, 0, 0};
    int bad, i;
    bad = run(70, 128, 128, 0, 70, 128, 128);
    req[2] = (uint32_t)bytes; dcc_vefeed_host_base = buf - 16;
    for (i = 0; i < 20; ++i) { clk += 1000u; dcc_vefeed_alive(clk); clk += 900u; memset(buf, 0x77, bytes); dcc_vefeed_host_call(0, req, 0, 0); if (buf[STRIDE * 200 + 400] != 70) { printf("standing picture lost\n"); ++bad; break; } }
    clk += 5000u; memset(buf, 0x77, bytes); dcc_vefeed_host_call(0, req, 0, 0);
    if (buf[STRIDE * 200 + 400] != 0x77) { printf("dead phone: picture stays\n"); ++bad; }
    free(buf);
    return bad;
}
/* beta.44: a picture whose time is not known (0) is not counted. Run first, while the clock is below 10 s: later the rule "a delay of 10 s or more
 * cannot be right" would hide a missing check for 0. It puts one picture of the program (counted in main). */
static int unknown_time_early(void)
{
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes);
    uint32_t req[5] = {1, 16, 0, 0, 0}, rsp[3] = {0, 0, 0};
    int bad = 0;
    req[2] = (uint32_t)bytes; dcc_vefeed_host_base = buf - 16;
    block.ready = -1; block.reading = -1; block.held = -1; block.published = 0;
    dcc_vefeed_share(&block);
    block.pic_w[0] = W; block.pic_h[0] = H; block.pic_in_ms[0] = 0u; block.ready = 0; block.published = 1;
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (clk >= 10000u || dcc_vefeed_get_stats()->put_extern != 1u) { printf("delay: the early picture was not put (or the clock is too late for this check)\n"); ++bad; }
    if (dcc_vefeed_get_stats()->delay_count != 0u || dcc_vefeed_take_delay_peak() != 0u) { printf("delay: a picture without a time was counted\n"); ++bad; }
    dcc_vefeed_share(NULL);
    block.published = 0;                                     /* the block is used again below, as if it were new */
    free(buf);
    return bad;
}
/* beta.44: the delay from the unit taken by the video part to its picture in the encoder buffer, and the largest values of one measuring interval */
static int delays(void)
{
    const struct dcc_vefeed_stats *st = dcc_vefeed_get_stats();
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes);
    struct dcc_i420_source s = {y, u, v, W, W / 2, W / 2, W, H, 0};
    uint32_t req[5] = {1, 16, 0, 0, 0}, rsp[3] = {0, 0, 0}, n0, s0;
    int bad = 0;
    req[2] = (uint32_t)bytes; dcc_vefeed_host_base = buf - 16;
    clk += 5000u;                                            /* a pause: the gap to the pictures before is not counted */
    (void)dcc_vefeed_take_gap_peak(); (void)dcc_vefeed_take_delay_peak();
    /* the decoder inside the process: published at one time, put 12 ms later */
    n0 = st->delay_count; s0 = st->delay_sum;
    dcc_vefeed_publish(&s, clk); clk += 12u;
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (st->delay_count != n0 + 1u || st->delay_sum != s0 + 12u) { printf("delay: picture of the decoder inside the process not counted with 12 ms\n"); ++bad; }
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (st->delay_count != n0 + 1u) { printf("delay: the same picture counted twice\n"); ++bad; }
    if (dcc_vefeed_take_delay_peak() != 12u || dcc_vefeed_take_delay_peak() != 0u) { printf("delay: the largest value is not handed out once and then started anew\n"); ++bad; }
    /* the decoder program: the time travels with each picture */
    block.ready = -1; block.reading = -1; block.held = -1; block.published = 0;
    dcc_vefeed_share(&block);
    clk += 5000u; n0 = st->delay_count; s0 = st->delay_sum;
    (void)dcc_vefeed_take_gap_peak();
    block.pic_w[0] = W; block.pic_h[0] = H; block.pic_in_ms[0] = clk - 37u; block.ready = 0; block.published = 1;
    dcc_vefeed_host_call(0, req, rsp, 0);
    clk += 150u;
    block.pic_w[1] = W; block.pic_h[1] = H; block.pic_in_ms[1] = clk - 90u; block.ready = 1; block.published = 2;
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (st->delay_count != n0 + 2u || st->delay_sum != s0 + 127u || st->delay_max < 90u) { printf("delay: pictures of the program not counted with 37 and 90 ms\n"); ++bad; }
    if (dcc_vefeed_take_delay_peak() != 90u) { printf("delay: largest value of the interval is not 90\n"); ++bad; }
    if (dcc_vefeed_take_gap_peak() != 150u || dcc_vefeed_take_gap_peak() != 0u) { printf("gap: largest value of the interval is not 150, or it did not start anew\n"); ++bad; }
    clk += 100u;
    block.pic_w[2] = W; block.pic_h[2] = H; block.pic_in_ms[2] = 0u; block.ready = 2; block.published = 3;       /* time not known */
    dcc_vefeed_host_call(0, req, rsp, 0);
    clk += 100u;
    block.pic_in_ms[0] = clk - 20000u; block.ready = 0; block.published = 4;                                   /* a time that cannot be right */
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (st->delay_count != n0 + 2u) { printf("delay: a picture without a usable time was counted\n"); ++bad; }
    if (dcc_vefeed_take_delay_peak() != 0u) { printf("delay: a picture without a usable time made a largest value\n"); ++bad; }
    dcc_vefeed_share(NULL);
    free(buf);
    return bad;
}
/* beta.50: the brightness of one picture for the measurement: only when asked, once, for both ways a picture reaches the encoder buffer */
static int brightness(void)
{
    size_t bytes = (size_t)STRIDE * H * 3 / 2;
    uint8_t *buf = malloc(bytes);
    struct dcc_i420_source s = {y, u, v, W, W / 2, W / 2, W, H, 0};
    uint32_t req[5] = {1, 16, 0, 0, 0}, rsp[3] = {0, 0, 0};
    static uint8_t small[16 * 24];
    int bad = 0, i;
    req[2] = (uint32_t)bytes; dcc_vefeed_host_base = buf - 16;
    for (i = 0; i < 16 * 24; ++i) small[i] = 40;
    if (dcc_nv12_mean(small, 16, 16, 24) != 40u) { printf("brightness: the mean of an even picture is not its value\n"); ++bad; }
    small[8 * 16 + 8] = 200;                                 /* the one point that is sampled of 16 x 24 */
    if (dcc_nv12_mean(small, 16, 16, 24) != 200u) { printf("brightness: the sampled point is not row 8, column 8\n"); ++bad; }
    if (dcc_nv12_mean(small, 16, 0, 0) != 0u || dcc_nv12_mean(small, 16, 8, 8) != 0u) { printf("brightness: a picture without a sampled point is not 0\n"); ++bad; }
    (void)dcc_vefeed_take_luma();
    clk += 5000u;
    memset(y, 200, sizeof y); memset(u, 128, sizeof u); memset(v, 128, sizeof v);
    dcc_vefeed_publish(&s, clk); clk += 10u;
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (dcc_vefeed_take_luma() != 0u) { printf("brightness: measured although nobody asked\n"); ++bad; }
    dcc_vefeed_ask_luma();
    clk += 100u; memset(y, 200, sizeof y); dcc_vefeed_publish(&s, clk); clk += 10u;
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (dcc_vefeed_take_luma() != 201u) { printf("brightness: a light picture (200) is not reported as 200\n"); ++bad; }
    if (dcc_vefeed_take_luma() != 0u) { printf("brightness: the value is handed out twice\n"); ++bad; }
    clk += 100u; memset(y, 30, sizeof y); dcc_vefeed_publish(&s, clk); clk += 10u;
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (dcc_vefeed_take_luma() != 0u) { printf("brightness: one question measured two pictures\n"); ++bad; }
    /* the decoder program: the picture comes fitted in the shared block */
    block.ready = -1; block.reading = -1; block.held = -1; block.published = 0;
    dcc_vefeed_share(&block);
    clk += 5000u;
    memset(block.pic[0], 40, (size_t)W * H);
    block.pic_w[0] = W; block.pic_h[0] = H; block.pic_in_ms[0] = clk - 5u; block.ready = 0; block.published = 1;
    dcc_vefeed_ask_luma();
    dcc_vefeed_host_call(0, req, rsp, 0);
    if (dcc_vefeed_take_luma() != 41u) { printf("brightness: a dark picture (40) of the decoder program is not reported as 40\n"); ++bad; }
    dcc_vefeed_share(NULL);
    block.published = 0;
    free(buf);
    return bad;
}
int main(void)
{
    int bad = 0;
    uint32_t before;
    int mode;
    dcc_vefeed_host_attach(real_ve, clock_now);
    dcc_vefeed_enable(1);
    bad += unknown_time_early();
    for (mode = 0; mode < 2; ++mode) {
    dcc_vefeed_options(mode, 0);
    bad += run(0, 128, 128, 1, 16, 128, 128);
    bad += run(255, 0, 255, 1, 235, 16, 240);
    bad += run(128, 128, 128, 1, 126, 128, 128);
    bad += run(0, 128, 128, 0, 0, 128, 128);
    bad += run(255, 0, 255, 0, 255, 0, 255);
    before = dcc_vefeed_get_stats()->put;
    bad += run(90, 128, 128, 1, 93, 128, 128);
    if (dcc_vefeed_get_stats()->put != before + 1u) { printf("guard not released\n"); ++bad; }
    }
    if (dcc_vefeed_get_stats()->put_fitted != 7u) {      /* 6 of the runs above and the one of unknown_time_early */ printf("fitted on the decoder side: %u\n", (unsigned)dcc_vefeed_get_stats()->put_fitted); ++bad; }
    /* data limit 1000 kbit/s = 125 bytes per millisecond: a picture that cost 200000 bytes uses the credit up, the next call shows the same picture
     * again although a newer one is there; two seconds later the newer one comes through */
    dcc_vefeed_options(1, 1000u); produce = 200000u;
    bad += run(40, 128, 128, 0, 40, 128, 128);
    before = dcc_vefeed_get_stats()->held;
    bad += run(200, 128, 128, 0, 40, 128, 128);
    if (dcc_vefeed_get_stats()->held != before + 1u) { printf("limit: picture not held\n"); ++bad; }
    clk += 2000u; produce = 100u;
    bad += run(200, 128, 128, 0, 200, 128, 128);
    bad += run(210, 128, 128, 0, 210, 128, 128);
    if (dcc_vefeed_get_stats()->out_max != 200000u || dcc_vefeed_get_stats()->out_frames < 3u) { printf("limit: encoder output not counted\n"); ++bad; }
    dcc_vefeed_options(1, 0); produce = 900000u;
    bad += run(60, 128, 128, 0, 60, 128, 128);
    bad += run(61, 128, 128, 0, 61, 128, 128);
    bad += from_program();
    bad += run(62, 128, 128, 0, 62, 128, 128);          /* and the decoder inside the process works again */
    bad += test_picture();
    bad += standing();
    bad += delays();
    bad += brightness();
    if (!dcc_vefeed_get_stats()->gap_count && !dcc_vefeed_get_stats()->put) { printf("no puts\n"); ++bad; }
    printf(bad ? "vefeed range FAILED: %d\n" : "vefeed range ok\n", bad);
    return bad ? 1 : 0;
}
