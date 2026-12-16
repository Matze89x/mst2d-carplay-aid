/* The reader of the latest-frame slot against a writer that never waits (two threads). What the stress is meant to show:
 *  - a frame that is returned (result 1) is always one whole frame: every byte of the frame has the same value, and the length is the length that frame was published with
 *  - the reader never sees "-1" while the writer publishes only valid frames: a read that overlaps a publish (new flags, old length) gives 0, not a verdict (beta.16 could stop the map stream here;
 *    the window is a few nanoseconds wide, so this is a guard against coming back, not a reproducer: the old code passes it as well on most machines)
 *  - the sequence the reader sees only goes up, and always by multiples of 2
 *  - beta.25, the keepalive counter in the upper half of the flag word: the writer thread (the one that publishes, as in the receiver) stores counters between and after publishes (it starts near
 *    the overflow, so the run wraps), and ORs its counter into every publish. The reader must always get the FRAME flags unchanged (the counter never leaks into *flags, a keepalive store never
 *    changes the lower half), and the counter it reads separately is never 0 after it was seen non-zero, and only moves forward (modulo the wrap) */
#include "dcc_video_slot.h"
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>

#define FRAMES 120000u

static struct dcc_video_slot slot;
static volatile int writer_done;
static volatile uint32_t keepalive_stores;     /* how many counter stores the writer made (for the report) */
static volatile uint32_t reader_ka;            /* the last counter value the reader has looked at (the handshake of the last phase) */
static volatile int strict_phase;              /* the writer's last phase: one store at a time, the reader sees every value */
#define KA_START 65000u

static size_t length_of(uint32_t i) { return 1u + (size_t)((i * 2654435761u) % 90000u); }

static void *writer(void *arg)
{
    static uint8_t frame[DCC_VIDEO_SLOT_CAPACITY];
    uint32_t i, ka = KA_START, k;
    (void)arg;
    for (i = 1; i <= FRAMES; ++i) {
        uint32_t bits = (ka & DCC_VIDEO_KEEPALIVE_MAX) << DCC_VIDEO_KEEPALIVE_SHIFT;   /* what the receiver ORs into every publish */
        if (i % 7u == 0u) {   /* stop markers: length 0, the case that used to look like a broken slot */
            dcc_video_slot_publish(&slot, NULL, 0, 0, DCC_VIDEO_FLAG_STOP | bits);
        } else {
            size_t n = length_of(i);
            memset(frame, (int)(i & 0xffu), n);
            dcc_video_slot_publish(&slot, frame, n, i, DCC_VIDEO_FLAG_ACTIVE | ((i % 30u == 0u) ? DCC_VIDEO_FLAG_IDR : 0u) | bits);
        }
        /* keepalive packets between the frames (a standing picture sends nothing else): 0..3 stores, each one a single 32-bit store */
        for (k = 0; k < (i * 2246822519u >> 29) % 4u; ++k) {
            ka = dcc_video_keepalive_next(ka);
            dcc_video_slot_set_keepalive(&slot, ka);
            ++keepalive_stores;
        }
    }
    /* and then the picture stands still for a while: only keepalives, one at a time and each one waits until the reader has seen it, so the reader sees EVERY value: +1, and 65535 is followed by 1 */
    while (reader_ka != ka) sched_yield();
    strict_phase = 1;
    for (k = 0; k < 140000u; ++k) {
        ka = dcc_video_keepalive_next(ka);
        dcc_video_slot_set_keepalive(&slot, ka);
        ++keepalive_stores;
        while (reader_ka != ka) sched_yield();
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
    uint32_t ka_seen = 0, ka_last = 0, ka_changes = 0, ka_zero = 0, ka_back = 0, ka_wraps = 0, flag_bad = 0, ka_strict_bad = 0, ka_strict_steps = 0;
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
        int r;
        {   /* the counter as a separate reader sees it: never 0 once non-zero, only forwards (a step is small: the reader is much faster than the stores), and a wrap goes to 1 */
            uint32_t ka = dcc_video_slot_keepalive(&slot);
            if (ka != ka_last) {
                if (ka_seen && !ka) ++ka_zero;
                if (ka_last && ka) {
                    uint32_t step = (ka - ka_last) & DCC_VIDEO_KEEPALIVE_MAX;
                    if (ka < ka_last) ++ka_wraps;
                    if (step == 0u || step > 20000u) ++ka_back;
                    if (strict_phase) { ++ka_strict_steps; if (ka != (ka_last >= DCC_VIDEO_KEEPALIVE_MAX ? 1u : ka_last + 1u)) ++ka_strict_bad; }
                }
                if (ka) ka_seen = 1;
                ++ka_changes;
                ka_last = ka;
            }
            reader_ka = ka;
        }
        r = dcc_video_slot_read(&slot, &last, output, sizeof(output), &length, &pts, &flags);
        if (r < 0) { ++minus_one; continue; }
        if (r == 1) {
            ++reads;
            if (previous && (last < previous || ((last - previous) & 1u))) { fprintf(stderr, "sequence went %u -> %u\n", previous, last); return 3; }
            if (previous && last - previous > 2u) lost_total += (last - previous) / 2u - 1u;
            previous = last;
            if (flags & ~DCC_VIDEO_FLAG_MASK) ++flag_bad;                    /* the counter must never be in the flags the reader returns */
            if (flags != DCC_VIDEO_FLAG_STOP && pts != 0u && flags != (DCC_VIDEO_FLAG_ACTIVE | ((pts % 30u == 0u) ? DCC_VIDEO_FLAG_IDR : 0u))) ++flag_bad;   /* and a keepalive store never changed the frame's own flags */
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
    if (flag_bad) { fprintf(stderr, "FAILED: %u frames came back with flags that are not the frame's own (counter bits leaked, or a keepalive store changed the lower half)\n", flag_bad); return 8; }
    if (ka_strict_bad || ka_strict_steps < 100000u) { fprintf(stderr, "FAILED: in the one-at-a-time phase %u of %u steps were not +1 / 65535->1\n", ka_strict_bad, ka_strict_steps); return 12; }
    if (ka_zero || ka_back) { fprintf(stderr, "FAILED: keepalive counter went to 0 %u times, backwards %u times\n", ka_zero, ka_back); return 9; }
    if (!ka_seen || !ka_changes || ka_last != dcc_video_slot_keepalive(&slot)) { fprintf(stderr, "FAILED: the counter was not seen (or not at its end value)\n"); return 10; }
    if (keepalive_stores < 65535u + 1000u) { fprintf(stderr, "FAILED: the run did not wrap the counter (%u stores)\n", keepalive_stores); return 11; }
    printf("slot stress passed: %u frames read, %u stop markers, %u lost between reads (visible in the sequence), no torn frame, no false verdict; %u counter stores, %u changes seen by the reader, %u wraps seen, never 0, never backwards, frame flags always intact; %u steps of the one-at-a-time phase all +1 (65535 -> 1)\n", reads, stops, lost_total, keepalive_stores, ka_changes, ka_wraps, ka_strict_steps);
    return 0;
}
