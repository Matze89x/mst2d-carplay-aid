#include <stdio.h>
#include "dcc_feed.h"

int main(void)
{
    uint32_t stride = 0;
    if (dcc_feed_stride(577536u, 376u) != 1024u) { printf("rows of 1024\n"); return 1; }
    if (dcc_feed_stride(569640u, 376u) != 1010u) { printf("rows of 1010\n"); return 1; }
    if (dcc_feed_stride(737281u, 480u) != 0u) { printf("odd size accepted\n"); return 1; }
    if (dcc_feed_stride(1000u, 480u) != 0u) { printf("too small accepted\n"); return 1; }
    if (dcc_feed_stride(576000u, 0u) != 0u) { printf("no rows accepted\n"); return 1; }
    if (dcc_feed_decide(0, 1, 100u, 150u, 577536u, &stride) != DCC_FEED_PASS_OFF) { printf("off\n"); return 1; }
    if (dcc_feed_decide(1, 0, 0u, 150u, 577536u, &stride) != DCC_FEED_PASS_NO_PICTURE) { printf("no picture\n"); return 1; }
    if (dcc_feed_decide(1, 1, 100u, 100u + DCC_FEED_MAX_AGE_MS + 1u, 577536u, &stride) != DCC_FEED_PASS_OLD) { printf("old\n"); return 1; }
    /* both clusters (beta.36): the 10.25" one has 577536 bytes in rows of 1024, the 12.3" one 576000 bytes in rows of 800 (reported in issue 7) */
    if (dcc_feed_decide(1, 1, 100u, 100u + DCC_FEED_MAX_AGE_MS, 577536u, &stride) != DCC_FEED_PUT || stride != 1024u) { printf("put 10.25 inch\n"); return 1; }
    if (dcc_feed_decide(1, 1, 100u, 100u + DCC_FEED_MAX_AGE_MS, 576000u, &stride) != DCC_FEED_PUT || stride != 800u) { printf("put 12.3 inch\n"); return 1; }
    if (dcc_feed_decide(1, 1, 100u, 150u, 569640u, &stride) != DCC_FEED_PASS_GEOMETRY || stride != 0u) { printf("a size nobody measured was accepted\n"); return 1; }
    if (dcc_feed_decide(1, 1, 100u, 150u, 12345u, &stride) != DCC_FEED_PASS_GEOMETRY) { printf("geometry\n"); return 1; }
    if (dcc_feed_decide(1, 1, 0xfffffff0u, 0x10u, 577536u, &stride) != DCC_FEED_PUT) { printf("clock wrap\n"); return 1; }
    {
        struct dcc_feed_window w;
        if (!dcc_feed_window(576000u, &w) || w.kind != 1u || w.width != 800u || w.height != 480u || w.stride != 800u) { printf("window 12.3 inch\n"); return 1; }
        if (!dcc_feed_window(577536u, &w) || w.kind != 2u || w.width != 1010u || w.height != 376u || w.stride != 1024u) { printf("window 10.25 inch\n"); return 1; }
        if (dcc_feed_window(12345u, &w)) { printf("window for an unknown size\n"); return 1; }
    }
    printf("feed ok\n");
    return 0;
}
