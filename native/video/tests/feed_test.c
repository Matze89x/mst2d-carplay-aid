#include <stdio.h>
#include "dcc_feed.h"

int main(void)
{
    uint32_t stride = 0;
    if (dcc_feed_stride(577536u, 376u) != 1024u) { printf("1024 x 480\n"); return 1; }
    if (dcc_feed_stride(569640u, 376u) != 1010u) { printf("800 x 480\n"); return 1; }
    if (dcc_feed_stride(737281u, 480u) != 0u) { printf("odd size accepted\n"); return 1; }
    if (dcc_feed_stride(1000u, 480u) != 0u) { printf("too small accepted\n"); return 1; }
    if (dcc_feed_stride(576000u, 0u) != 0u) { printf("no rows accepted\n"); return 1; }
    if (dcc_feed_decide(0, 1, 100u, 150u, 577536u, &stride) != DCC_FEED_PASS_OFF) { printf("off\n"); return 1; }
    if (dcc_feed_decide(1, 0, 0u, 150u, 577536u, &stride) != DCC_FEED_PASS_NO_PICTURE) { printf("no picture\n"); return 1; }
    if (dcc_feed_decide(1, 1, 100u, 100u + DCC_FEED_MAX_AGE_MS + 1u, 577536u, &stride) != DCC_FEED_PASS_OLD) { printf("old\n"); return 1; }
    if (dcc_feed_decide(1, 1, 100u, 100u + DCC_FEED_MAX_AGE_MS, 577536u, &stride) != DCC_FEED_PUT || stride != 1024u) { printf("put\n"); return 1; }
    if (dcc_feed_decide(1, 1, 100u, 150u, 12345u, &stride) != DCC_FEED_PASS_GEOMETRY) { printf("geometry\n"); return 1; }
    if (dcc_feed_decide(1, 1, 0xfffffff0u, 0x10u, 577536u, &stride) != DCC_FEED_PUT) { printf("clock wrap\n"); return 1; }
    printf("feed ok\n");
    return 0;
}
