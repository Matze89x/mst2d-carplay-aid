#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dcc_nv12.h"

int main(void)
{
    enum { SW = 1010, SH = 376, STRIDE = 1024, ROWS = 480 };
    static uint8_t y[SW * SH], u[(SW / 2) * (SH / 2)], v[(SW / 2) * (SH / 2)];
    size_t total = dcc_nv12_bytes(STRIDE, ROWS), i;
    uint8_t *buf = malloc(total + 64);
    struct dcc_nv12_target t = {buf, STRIDE, ROWS, 800, 480};
    struct dcc_i420_source s = {y, u, v, SW, SW / 2, SW / 2, SW, SH, 0};
    uint32_t xx, yy;
    if (!buf) return 1;
    memset(buf + total, 0xa5, 64);
    for (yy = 0; yy < SH; ++yy) for (xx = 0; xx < SW; ++xx) y[yy * SW + xx] = (uint8_t)(100 + (xx * 100) / SW);
    memset(u, 60, sizeof(u)); memset(v, 200, sizeof(v));
    if (dcc_nv12_fit(&t, &s) != 0) { printf("fit failed\n"); return 1; }
    for (i = 0; i < 64; ++i) if (buf[total + i] != 0xa5) { printf("wrote past the buffer\n"); return 1; }
    /* 1010x376 into 800x480: the centre 626x376 is cropped and scaled to fill all of it, no bars */
    if (buf[0] < 100 || buf[STRIDE * 10 + 5] < 100 || buf[(size_t)479 * STRIDE + 799] < 100) { printf("corner not picture\n"); return 1; }
    if (buf[(size_t)239 * STRIDE + 400] < 140 || buf[(size_t)239 * STRIDE + 400] > 160) { printf("centre wrong\n"); return 1; }
    if (buf[(size_t)239 * STRIDE + 10] >= buf[(size_t)239 * STRIDE + 790]) { printf("gradient lost\n"); return 1; }
    if (buf[(size_t)239 * STRIDE + 900] != 16) { printf("padding column not black\n"); return 1; }
    { const uint8_t *uv = buf + (size_t)STRIDE * ROWS; if (uv[120 * STRIDE + 400] != 60 || uv[120 * STRIDE + 401] != 200) { printf("chroma wrong\n"); return 1; } }
    /* refusals */
    t.width = 799; if (dcc_nv12_fit(&t, &s) == 0) { printf("odd size accepted\n"); return 1; }
    t.width = 800; s.width = 0; if (dcc_nv12_fit(&t, &s) == 0) { printf("empty source accepted\n"); return 1; }
    free(buf);
    printf("nv12 ok\n");
    return 0;
}
