/* Hosted fuzz test for src/factory_capture.c (runs with the normal host libc, optionally with sanitizers).
 * The capture runs inside the factory's NavigationServer on every write, so it must never read past a buffer, whatever the data looks like.
 * Every buffer is placed so that it ENDS exactly at an inaccessible page: one byte too far is a crash here. */
#include "dcc_fcap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#define PAGE 4096u
#define REGION (3u * PAGE)

static uint32_t rng_state = 12345u;
static uint32_t rnd(void) { rng_state = rng_state * 1664525u + 1013904223u; return rng_state >> 8; }

static uint8_t *guarded_region(void)
{
    uint8_t *base = mmap(0, REGION + PAGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (base == MAP_FAILED) { perror("mmap"); exit(2); }
    if (mprotect(base + REGION, PAGE, PROT_NONE) != 0) { perror("mprotect"); exit(2); }
    return base;
}

/* fill n bytes at d with something that looks like transport-stream-ish data of a random kind */
static void fill(uint8_t *d, size_t n, unsigned kind)
{
    size_t i, off = 0;
    if (kind == 0) { for (i = 0; i < n; ++i) d[i] = (uint8_t)rnd(); return; }
    for (i = 0; i < n; ++i) d[i] = (uint8_t)rnd();
    if (kind == 2) off = rnd() % 200u;
    for (i = off; i + 188u <= n; i += 188u) {
        static const unsigned pids[] = {0, 0x10, 0x11, 0x1000, 0x1fff, 0x12, 0x1ffe};
        unsigned pid = pids[rnd() % 7u], afc = 1u + rnd() % 3u;
        uint8_t *p = d + i;
        p[0] = (rnd() % 50u) ? 0x47 : (uint8_t)rnd();
        p[1] = (uint8_t)((rnd() % 2u ? 0x40 : 0) | ((pid >> 8) & 0x1f) | (rnd() % 16u == 0 ? 0x80 : 0));
        p[2] = (uint8_t)pid;
        p[3] = (uint8_t)((afc << 4) | (rnd() & 15u));
        if (afc & 2u) { p[4] = (uint8_t)(rnd() % 4u ? rnd() % 190u : 183u); p[5] = (uint8_t)(0x10u | (rnd() & 0xe0u)); }
        if (rnd() % 3u == 0) {   /* a PES header at a random place in the packet */
            size_t at = 4u + rnd() % 60u;
            if (at + 20u < 188u) { p[at] = 0; p[at + 1] = 0; p[at + 2] = 1; p[at + 3] = (uint8_t)(0xe0 | (rnd() & 15u)); p[at + 7] = (uint8_t)(rnd() & 0xc0u); p[at + 8] = (uint8_t)rnd(); }
        }
        if (rnd() % 3u == 0) {   /* NAL start codes */
            size_t at = 4u + rnd() % 170u;
            if (at + 5u < 188u) { p[at] = 0; p[at + 1] = 0; p[at + 2] = (rnd() & 1u) ? 1 : 0; p[at + 3] = (uint8_t)(rnd() & 3u); p[at + 4] = (uint8_t)(rnd() & 0xffu); }
        }
        if (pid == 0 && rnd() % 2u) { p[4] = (uint8_t)(rnd() % 190u); p[5] = 0; p[6] = 0xb0; p[7] = (uint8_t)rnd(); }
    }
}

int main(void)
{
    uint8_t *region = guarded_region();
    char line[DCC_FCAP_LINE_MAX];
    unsigned round;
    unsigned long lines = 0, bad = 0;
    uint32_t ms = 1000;
    for (round = 0; round < 40000u; ++round) {
        unsigned segs = 1u + (rnd() % 8u == 0 ? rnd() % 5u : 0), s;
        if (round % 5000u == 0) dcc_fcap_reset();
        ms += (rnd() % 5u == 0) ? rnd() % 9000u : 40u;
        if (!dcc_fcap_begin(ms, (int)(rnd() % 20u) - 2, (int)segs)) continue;
        for (s = 0; s < segs; ++s) {
            size_t len = (rnd() % 4u == 0) ? rnd() % 300u : (rnd() % 3u ? 188u * (1u + rnd() % 40u) : rnd() % (REGION - 8u));
            uint8_t *d;
            if (len > REGION) len = REGION;
            d = region + REGION - len;
            fill(d, len, rnd() % 3u);
            if (rnd() % 20u == 0) dcc_fcap_segment(0, len); else dcc_fcap_segment(d, len);
        }
        dcc_fcap_end();
        if (rnd() % 4u == 0) {
            size_t n, cap = (rnd() % 3u) ? sizeof(line) : 2u + rnd() % 80u;
            while ((n = dcc_fcap_next_line(line, cap)) != 0) {
                ++lines;
                if (n >= cap || line[n - 1] != '\n' || line[n] != 0) ++bad;
            }
        }
        if (rnd() % 50u == 0) { size_t n = dcc_fcap_summary_line(line, sizeof(line), ms); if (n && (n >= sizeof(line) || line[n - 1] != '\n')) ++bad; }
        if (rnd() % 97u == 0) dcc_fcap_open(ms, (int)(rnd() % 20u) - 2, (int)(rnd() & 1u), "/dev/transport_server/x");
    }
    {   size_t n;
        while ((n = dcc_fcap_next_line(line, sizeof(line))) != 0) { ++lines; if (n >= sizeof(line) || line[n - 1] != '\n') ++bad; }
    }
    printf("fuzz: %lu lines formatted, %lu malformed, %u events\n", lines, bad, (unsigned)dcc_fcap_events());
    if (bad || dcc_fcap_events() > 520u) { puts("=== FAILED"); return 1; }
    puts("=== ALL OK");
    return 0;
}
