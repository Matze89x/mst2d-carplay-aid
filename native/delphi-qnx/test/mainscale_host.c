/* Host test of the display scaling of the main screen (dcc_mainscale.h). */
#include <stdio.h>
#include "dcc_mainscale.h"

static int failed, checks;
#define CHECK(c, t) do { ++checks; if (!(c)) { ++failed; printf("FAIL %s\n", t); } else printf("  ok %s\n", t); } while (0)

int main(void)
{
    CHECK(dcc_mainscale_percent("110\n", 4) == 110u && dcc_mainscale_percent("115", 3) == 115u && dcc_mainscale_percent("120\n", 4) == 120u && dcc_mainscale_percent("125\n", 4) == 125u, "the four steps are read");
    CHECK(dcc_mainscale_percent("100\n", 4) == 100u && dcc_mainscale_percent("", 0) == 100u && dcc_mainscale_percent(0, 0) == 100u, "100, an empty file and no file: 100");
    CHECK(dcc_mainscale_percent("130\n", 4) == 100u && dcc_mainscale_percent("111\n", 4) == 100u && dcc_mainscale_percent("90\n", 3) == 100u && dcc_mainscale_percent("1250", 4) == 100u && dcc_mainscale_percent("12500", 5) == 100u, "any other number counts as 100");
    CHECK(dcc_mainscale_percent("110x", 4) == 100u && dcc_mainscale_percent("x110", 4) == 100u && dcc_mainscale_percent("auto\n", 5) == 100u && dcc_mainscale_percent("-110", 4) == 100u, "words and half numbers count as 100");
    CHECK(dcc_mainscale_percent("115 ", 4) == 115u && dcc_mainscale_percent("115\r\n", 5) == 115u && dcc_mainscale_percent("115", 2) == 100u, "the number ends at a blank or a line end; only the bytes read count");
    CHECK(dcc_mainscale_mm(174, 125u) == 218 && dcc_mainscale_mm(104, 125u) == 130, "174 x 104 mm at 125 per cent: 218 x 130 (the numbers of the project the idea is from)");
    CHECK(dcc_mainscale_mm(174, 110u) == 191 && dcc_mainscale_mm(174, 115u) == 200 && dcc_mainscale_mm(174, 120u) == 209 && dcc_mainscale_mm(104, 115u) == 120, "the other steps, rounded");
    CHECK(dcc_mainscale_mm(174, 100u) == 174 && dcc_mainscale_mm(104, 100u) == 104, "100 per cent changes nothing");
    CHECK(dcc_mainscale_mm(0, 125u) == 0 && dcc_mainscale_mm(-5, 125u) == -5 && dcc_mainscale_mm(10001, 125u) == 10001 && dcc_mainscale_mm(10000, 110u) == 11000, "no plausible size: left alone");
    CHECK(dcc_mainscale_mm(174, 130u) == 174 && dcc_mainscale_mm(174, 0u) == 174 && dcc_mainscale_mm(174, 200u) == 174, "a percentage that is no step changes nothing");
    printf("%d checks, %d failed\n", checks, failed);
    if (failed) { printf("MAINSCALE HOST TEST FAILED\n"); return 1; }
    printf("MAINSCALE HOST TEST PASSED\n");
    return 0;
}
