/* The reader of the latest-frame slot against a writer that never waits (two threads). What the stress is meant to show:
 *  - a frame that is returned (result 1) is always one whole frame: every byte of the frame has the same value, and the length is the length that frame was published with
 *  - the reader never sees "-1" while the writer publishes only valid frames: a read that overlaps a publish (new flags, old length) gives 0, not a verdict (beta.16 could stop the map stream here;
 *    the window is a few nanoseconds wide, so this is a guard against coming back, not a reproducer: the old code passes it as well on most machines)
 *  - the sequence the reader sees only goes up, and always by multiples of 2 */
#include "dcc_video_slot.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define FRAMES 120000u

static struct dcc_video_slot slot;
static volatile int writer_done;

static size_t length_of(uint32_t i) { return 1u + (size_t)((i * 2654435761u) % 90000u); }

static void *writer(void *arg)
{
    static uint8_t frame[DCC_VIDEO_SLOT_CAPACITY];
    uint32_t i;
    (void)arg;
    for (i = 1; i <= FRAMES; ++i) {
        if (i % 7u == 0u) {   /* stop markers: length 0, the case that used to look like a broken slot */
            dcc_video_slot_publish(&slot, NULL, 0, 0, DCC_VIDEO_FLAG_STOP);
        } else {
            size_t n = length_of(i);
            memset(frame, (int)(i & 0xffu), n);
            dcc_video_slot_publish(&slot, frame, n, i, DCC_VIDEO_FLAG_ACTIVE | ((i % 30u == 0u) ? DCC_VIDEO_FLAG_IDR : 0u));
        }
    }
    writer_done = 1;
    return NULL;
}

int main(void)
{
    static uint8_t output[DCC_VIDEO_SLOT_CAPACITY];
    pthread_t thread;
    uint32_t last = 0, previous = 0;
    uint32_t reads = 0, minus_one = 0, torn = 0, lost_total = 0, stops = 0;
    uint64_t pts = 0;
    size_t length, k;
    uint32_t flags;
    dcc_video_slot_init(&slot);
    /* a fresh slot holds no frame (length 0, no stop flag) and is answered with -1 by design: the first frame goes in before the reader starts */
    memset(output, 0x5a, 100);
    dcc_video_slot_publish(&slot, output, 100, 0, DCC_VIDEO_FLAG_ACTIVE | DCC_VIDEO_FLAG_IDR);
    if (pthread_create(&thread, NULL, writer, NULL)) { fprintf(stderr, "no thread\n"); return 2; }
    for (;;) {
        int done = writer_done;
        int r = dcc_video_slot_read(&slot, &last, output, sizeof(output), &length, &pts, &flags);
        if (r < 0) { ++minus_one; continue; }
        if (r == 1) {
            ++reads;
            if (previous && (last < previous || ((last - previous) & 1u))) { fprintf(stderr, "sequence went %u -> %u\n", previous, last); return 3; }
            if (previous && last - previous > 2u) lost_total += (last - previous) / 2u - 1u;
            previous = last;
            if (flags == DCC_VIDEO_FLAG_STOP) {
                ++stops;
                if (length) { fprintf(stderr, "stop marker with a length\n"); return 4; }
            } else {
                int first = pts == 0u;                                     /* the frame published before the thread started */
                if (!length || length != (first ? 100u : length_of((uint32_t)pts))) { ++torn; fprintf(stderr, "length %zu does not belong to frame %u\n", length, (unsigned)pts); }
                for (k = 1; k < length; ++k) if (output[k] != output[0]) { ++torn; fprintf(stderr, "frame %u is not one whole frame (byte %zu)\n", (unsigned)pts, k); break; }
                if (length && output[0] != (first ? 0x5au : (uint8_t)(pts & 0xffu))) { ++torn; fprintf(stderr, "frame %u carries the bytes of another frame\n", (unsigned)pts); }
            }
        }
        if (done && r == 0) break;
    }
    pthread_join(thread, NULL);
    if (minus_one) { fprintf(stderr, "FAILED: %u reads gave a verdict 'the slot is wrong' while the writer only published valid frames\n", minus_one); return 5; }
    if (torn) { fprintf(stderr, "FAILED: %u torn frames came through\n", torn); return 6; }
    if (!reads) { fprintf(stderr, "FAILED: nothing read\n"); return 7; }
    printf("slot stress passed: %u frames read, %u stop markers, %u lost between reads (visible in the sequence), no torn frame, no false verdict\n", reads, stops, lost_total);
    return 0;
}
