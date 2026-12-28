/* Computer test of "both clusters in one package" (beta.36): src/ve_feed.c recognises the cluster by the size of the factory encoder's input buffer
 * (576000 bytes = 12.3", 800 x 480; 577536 bytes = 10.25", 1010 x 376 in rows of 1024), tells the decoder program the window, and never shows a picture
 * that was fitted to the other window. An unknown size leaves the buffer as the factory wrote it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dcc_vefeed.h"
#include "dcc_decshare.h"
#include "dcc_feed.h"
int dcc_vefeed_host_attach(int (*real)(void *, uint32_t *, void *, uint32_t), uint32_t (*clock_ms)(void));
extern uint8_t *dcc_vefeed_host_base;
int dcc_vefeed_host_call(void *ctx, uint32_t *req, void *rsp, uint32_t timeout);
static uint32_t clk = 5000u;
static uint32_t clock_now(void) { return clk; }
static int real_ve(void *c, uint32_t *r, void *p, uint32_t t) { (void)c; (void)r; (void)p; (void)t; return 0; }
static struct dcc_decshare block;
static uint8_t buf[600000 + 64];
static int bad;
#define CHECK(cond, text) do { if (!(cond)) { printf("FAIL: %s\n", text); ++bad; } } while (0)
static const struct dcc_vefeed_stats *st(void) { return dcc_vefeed_get_stats(); }
static void call(uint32_t bytes)
{
    uint32_t req[5] = {1, 16, 0, 0, 0};
    req[2] = bytes; memset(buf, 0x77, sizeof buf); dcc_vefeed_host_base = buf - 16;
    clk += 50u;
    dcc_vefeed_host_call(0, req, 0, 0);
}
/* the program leaves a picture of one value, fitted to w x h, in buffer idx */
static void program(int idx, uint8_t value, uint32_t w, uint32_t h)
{
    memset(block.pic[idx], value, sizeof block.pic[idx]);
    block.pic_w[idx] = w; block.pic_h[idx] = h; block.ready = idx; ++block.published;
}

int main(void)
{
    struct dcc_feed_window w;
    static uint8_t y[1280 * 720], u[640 * 360], v[640 * 360];
    struct dcc_i420_source s = {y, u, v, 1280, 640, 640, 1280, 720, 0};
    uint32_t put;
    CHECK(dcc_feed_window(576000u, &w) && w.kind == 1u && w.width == 800u && w.height == 480u && w.stride == 800u, "576000 bytes is the 12.3 inch cluster");
    CHECK(dcc_feed_window(577536u, &w) && w.kind == 2u && w.width == 1010u && w.height == 376u && w.stride == 1024u, "577536 bytes is the 10.25 inch cluster");
    CHECK(!dcc_feed_window(569640u, &w) && !dcc_feed_window(0u, &w) && !dcc_feed_window(576001u, &w) && !dcc_feed_window(1382400u, &w), "any other size is no cluster");
    CHECK(sizeof block.pic[0] >= 800u * 480u * 3u / 2u && sizeof block.pic[0] >= 1010u * 376u * 3u / 2u, "the shared picture holds both windows");

    dcc_vefeed_host_attach(real_ve, clock_now);
    dcc_vefeed_enable(1);
    block.ready = -1; block.reading = -1; block.held = -1;
    dcc_vefeed_share(&block);
    CHECK(block.width == 800u && block.height == 480u && st()->window_kind == 0u, "start: the 12.3 inch window, nothing recognised yet");

    /* the car has the 10.25" cluster: a picture still fitted to 800 x 480 is not shown, the program is told the new window */
    program(0, 90, 800u, 480u);
    call(577536u);
    CHECK(st()->window_kind == 2u && st()->window_changes == 1u && block.width == 1010u && block.height == 376u, "10.25 inch recognised and passed on");
    CHECK(buf[1024 * 100 + 500] == 0x77 && st()->put == 0u && st()->pass_geometry == 1u, "a picture for the other window is not shown");
    program(1, 91, 1010u, 376u);
    call(577536u);
    CHECK(buf[0] == 91 && buf[1024 * 375 + 1009] == 91 && buf[1024 * 563 + 1009] == 91 && st()->put == 1u, "the fitted picture is copied");
    CHECK(buf[1010] == 0x77 && buf[1024 * 563 + 1010] == 0x77 && buf[577536] == 0x77, "nothing beside the window, nothing behind the buffer");
    call(577536u);
    CHECK(st()->window_changes == 1u && st()->put == 2u, "the same cluster again: no further change");

    /* a size nobody measured: hands off */
    program(2, 92, 1010u, 376u);
    put = st()->put;
    call(569640u);
    CHECK(buf[100] == 0x77 && st()->put == put && st()->window_kind == 2u && block.width == 1010u, "unknown size: the factory picture stays, the window stays");

    /* the 12.3" cluster */
    call(576000u);
    CHECK(st()->window_kind == 1u && st()->window_changes == 2u && block.width == 800u && block.height == 480u && buf[100] == 0x77, "12.3 inch recognised, the old picture not shown");
    program(0, 93, 800u, 480u);
    call(576000u);
    CHECK(buf[0] == 93 && buf[800 * 720 - 1] == 93 && buf[576000] == 0x77, "its picture is copied in rows of 800");

    /* the decoder inside the process follows the window as well */
    dcc_vefeed_share(NULL);
    memset(y, 120, sizeof y); memset(u, 128, sizeof u); memset(v, 128, sizeof v);
    dcc_vefeed_publish(&s, clk);
    put = st()->put;
    call(577536u);
    CHECK(st()->put == put && buf[1024 * 100 + 500] == 0x77, "inside the process: a picture fitted before the change is not shown");
    dcc_vefeed_publish(&s, clk);
    call(577536u);
    CHECK(st()->put == put + 1u && buf[1024 * 188 + 505] == 120 && buf[1024 * 188 + 1010] == 0x77, "inside the process: the next one fits the 10.25 inch window");

    /* the kind kept from an earlier start names the window before the encoder runs */
    dcc_vefeed_window(1u); dcc_vefeed_share(&block);
    CHECK(block.width == 800u && block.height == 480u, "kept kind 1");
    dcc_vefeed_window(2u); dcc_vefeed_share(&block);
    CHECK(block.width == 1010u && block.height == 376u, "kept kind 2");
    dcc_vefeed_window(0u); dcc_vefeed_share(&block);
    CHECK(block.width == 800u, "nothing kept: the 12.3 inch window");
    printf(bad ? "WINDOW HOST TEST FAILED\n" : "window (both clusters) ok\n");
    return bad ? 1 : 0;
}
