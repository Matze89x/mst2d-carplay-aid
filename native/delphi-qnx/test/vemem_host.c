/* Computer test of feed/ve_mem.c: alignment, contents kept over realloc, many rounds without damage. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
int dcc_ff_posix_memalign(void **out, size_t alignment, size_t size);
void dcc_ff_free(void *p);
void *dcc_ff_realloc(void *p, size_t size);
int main(void)
{
    void *p[64], *q;
    unsigned char *c;
    int i, round, bad = 0;
    for (round = 0; round < 200; ++round) {
        for (i = 0; i < 64; ++i) {
            size_t n = (size_t)(1 + (i * 977 + round * 131) % 70000);
            if (dcc_ff_posix_memalign(&p[i], i % 2 ? 16 : 64, n) || ((uintptr_t)p[i] & 63u)) { ++bad; p[i] = NULL; continue; }
            memset(p[i], i, n + 32);                  /* a little past the end, as vector code may read or write */
        }
        for (i = 0; i < 64; i += 3) {
            c = dcc_ff_realloc(p[i], 90000);
            if (!c || ((uintptr_t)c & 63u) || c[0] != (unsigned char)i) ++bad; else memset(c, 1, 90000);
            p[i] = c;
        }
        for (i = 0; i < 64; ++i) dcc_ff_free(p[i]);
    }
    q = dcc_ff_realloc(NULL, 0); if (!q) ++bad; dcc_ff_free(q);
    dcc_ff_free(NULL);
    if (dcc_ff_posix_memalign(&q, 128, 10) != 22 || dcc_ff_posix_memalign(&q, 48, 10) != 22) ++bad;
    printf(bad ? "vemem FAILED: %d\n" : "vemem ok\n", bad);
    return bad ? 1 : 0;
}
