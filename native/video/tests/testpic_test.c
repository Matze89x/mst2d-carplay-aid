#include <stdio.h>
#include <string.h>
#include "dcc_testpic.h"
#include "dcc_sps.h"

/* Without argument: checks. With a file name: writes 60 units there for an H.264 decoder. */
int main(int argc, char **argv)
{
    static uint8_t au[DCC_TESTPIC_MAX];
    struct dcc_sps_info info;
    FILE *f = argc > 1 ? fopen(argv[1], "wb") : NULL;
    uint32_t n;
    int key;
    for (n = 0; n < 60u; ++n) {
        size_t len = dcc_testpic_unit(au, sizeof(au), n, &key);
        if (!len || key != (n % DCC_TESTPIC_PERIOD == 0)) { printf("unit %u wrong\n", (unsigned)n); return 1; }
        if (n == 0 && (dcc_sps_parse(au + 4, 10, &info) != 0 || info.width != 800 || info.height != 480 || info.max_num_ref_frames != 1)) { printf("sps wrong\n"); return 1; }
        if (f) fwrite(au, 1, len, f);
    }
    if (dcc_testpic_unit(au, 100, 0, &key) != 0) { printf("no overflow report\n"); return 1; }
    if (f) fclose(f);
    printf("testpic ok\n");
    return 0;
}
