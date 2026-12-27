#include <stdio.h>
#include "dcc_phase.h"

int main(void)
{
    struct dcc_phase p = {0, 0, 0};
    uint32_t t = 1000u, i;
    for (i = 0; i < 50u; ++i, t += 50u)                       /* first connection: factory */
        if (dcc_phase_on_picture(&p, t) != DCC_WAY_FACTORY || p.connections != 1u) { printf("c1\n"); return 1; }
    t += 2000u;                                               /* drop-out of 2 s inside the connection: still the first */
    if (dcc_phase_on_picture(&p, t) != DCC_WAY_FACTORY || p.connections != 1u) { printf("dropout counted\n"); return 1; }
    t += 10000u;                                              /* unplugged for 10 s: second connection, the factory encoder as well (AID2 build) */
    for (i = 0; i < 50u; ++i, t += 50u)
        if (dcc_phase_on_picture(&p, t) != DCC_WAY_FACTORY || p.connections != 2u) { printf("c2\n"); return 1; }
    t += 10000u;                                              /* third: factory again */
    for (i = 0; i < 50u; ++i, t += 50u)
        if (dcc_phase_on_picture(&p, t) != DCC_WAY_FACTORY || p.connections != 3u) { printf("c3\n"); return 1; }
    t += 10000u;                                              /* and it stays on the factory encoder */
    if (dcc_phase_on_picture(&p, t) != DCC_WAY_FACTORY || p.connections != 4u) { printf("c4\n"); return 1; }
    t = 0xfffffff0u; p.last_video_ms = 0xffffff00u;           /* clock wrap does not count a second connection */
    if (dcc_phase_on_picture(&p, t) != DCC_WAY_FACTORY || p.connections != 4u) { printf("wrap\n"); return 1; }
    printf("phase ok\n");
    return 0;
}
