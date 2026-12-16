/* The history of the access units (dcc_video_gop.h) against a writer that never waits (two threads). What the stress is meant to show:
 *  - a snapshot that is returned (1) is a consistent copy: count, entries in steps of 2 in the slot sequence, entry 0 a key frame
 *  - the data of an entry that dcc_gop_copy() returns (1) is exactly what was appended for that sequence (every byte follows the sequence), also while the writer
 *    appends further units and restarts the history at every key frame
 *  - a restart between snapshot and copy is reported as torn (0) and never as wrong data */
#include "dcc_video_gop.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UNITS 200000u

static struct dcc_gop *hist;
static volatile int writer_done;

static size_t length_of(uint32_t i) { return 200u + (size_t)((i * 2654435761u) % 6000u); }
static void fill(uint8_t *b, size_t n, uint32_t seq) { size_t i; for (i = 0; i < n; ++i) b[i] = (uint8_t)(seq * 7u + i * 3u); }

static void *writer(void *arg)
{
    static uint8_t unit[DCC_VIDEO_SLOT_CAPACITY];
    uint32_t i, seq = 1000;
    (void)arg;
    for (i = 1; i <= UNITS; ++i) {
        size_t n = length_of(i);
        int key = (i % 40u) == 1u;
        seq += 2u;
        fill(unit, n, seq);
        (void)dcc_gop_append(hist, unit, n, (uint64_t)i * 4500u, DCC_VIDEO_FLAG_ACTIVE | (key ? DCC_VIDEO_FLAG_IDR : 0u), seq);
        if (i % 977u == 0u) dcc_gop_reset(hist);
    }
    writer_done = 1;
    return NULL;
}

int main(void)
{
    static struct dcc_gop_view view;
    static uint8_t out[DCC_VIDEO_SLOT_CAPACITY], want[DCC_VIDEO_SLOT_CAPACITY];
    pthread_t thread;
    unsigned long snaps = 0, busy = 0, copies = 0, torn = 0, bad_view = 0, bad_data = 0;
    hist = calloc(1, sizeof(*hist));
    if (!hist) return 2;
    dcc_gop_init(hist);
    if (pthread_create(&thread, NULL, writer, NULL)) { fprintf(stderr, "no thread\n"); return 2; }
    for (;;) {
        int done = writer_done;
        int r = dcc_gop_snapshot(hist, &view);
        if (r == 0) { ++busy; if (done) break; continue; }
        if (r < 0) { ++bad_view; break; }
        ++snaps;
        if (view.count) {
            unsigned i, pick;
            if (!(view.entries[0].flags & DCC_VIDEO_FLAG_IDR)) ++bad_view;
            for (i = 1; i < view.count; ++i) if ((int32_t)(view.entries[i].slot_seq - view.entries[i - 1u].slot_seq) != 2) { ++bad_view; break; }
            pick = (unsigned)(snaps * 2654435761u) % view.count;
            {   size_t len = 0;
                int c = dcc_gop_copy(hist, &view, pick, out, sizeof(out), &len);
                if (c == 1) {
                    ++copies;
                    fill(want, len, view.entries[pick].slot_seq);
                    if (len != view.entries[pick].length || memcmp(out, want, len)) ++bad_data;
                } else if (c == 0) ++torn;
                else ++bad_view;
            }
        }
        if (done) break;
    }
    pthread_join(thread, NULL);
    printf("gop stress: %lu snapshots (%lu busy), %lu copies, %lu torn, %lu bad views, %lu bad data\n", snaps, busy, copies, torn, bad_view, bad_data);
    free(hist);
    if (bad_view || bad_data) { printf("FAILED\n"); return 1; }
    return 0;
}
