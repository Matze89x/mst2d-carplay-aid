/* The decoder as a program of its own (mst2-eu-decoder, from beta.34). Started and watched by the video part inside the NavigationServer
 * (src/video_gate.c). It reads the phone's access units from a latest-frame slot, decodes them (FFmpeg, LGPL, the same decoder object as before),
 * fits the picture to the window of the cluster (800 x 480, NV12, limited range) and leaves it in a shared block (dcc_decshare.h).
 * A fault inside the decoder ends this program only; the NavigationServer keeps running and starts a new one.
 * Built with the QNX toolchain against the C library of the radio (feed/build_decoder.sh). */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/mman.h>
#include "dcc_nv12.h"
#include "dcc_video_slot.h"
#include "dcc_decshare.h"

#define DCC_DEC_FAULT (-100)
int dcc_dec_open(void);
void dcc_dec_flush(void);
void dcc_dec_set_neon(int on);
int dcc_dec_neon(void);
int dcc_dec_guard(int on);
int dcc_dec_last_fault(void);
int dcc_dec_decode_guarded(const uint8_t *au, size_t length, struct dcc_i420_source *out);

static uint8_t unit[DCC_VIDEO_SLOT_CAPACITY];
static uint8_t limit_y[256], limit_c[256];

static void *map(const char *path, size_t size)
{
    int fd = open(path, O_RDWR);
    void *p;
    if (fd < 0) return NULL;
    p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    return p == MAP_FAILED ? NULL : p;
}

static uint32_t now_ms(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return 0u;
    return (uint32_t)t.tv_sec * 1000u + (uint32_t)(t.tv_nsec / 1000000);
}

/* The picture into a buffer that is neither the newest nor in the hands of the encoder hook. 1 = left there. */
static int leave(struct dcc_decshare *share, const struct dcc_i420_source *src)
{
    struct dcc_nv12_target t;
    size_t i, n = (size_t)DCC_DECSHARE_WIDTH * DCC_DECSHARE_HEIGHT;
    int idx;
    for (idx = 0; idx < 3; ++idx) if (idx != share->ready && idx != share->reading && idx != share->held) break;
    if (idx == 3) return 0;
    t.data = share->pic[idx]; t.stride = DCC_DECSHARE_WIDTH; t.buffer_rows = DCC_DECSHARE_HEIGHT; t.width = DCC_DECSHARE_WIDTH; t.height = DCC_DECSHARE_HEIGHT;
    if (dcc_nv12_fit(&t, src) != 0) return 0;
    if (src->full) {          /* an iPhone sends full range, the cluster is coded for limited range */
        for (i = 0; i < n; ++i) share->pic[idx][i] = limit_y[share->pic[idx][i]];
        for (i = n; i < n + n / 2u; ++i) share->pic[idx][i] = limit_c[share->pic[idx][i]];
    }
    __sync_synchronize();
    share->ready = idx;
    ++share->published;
    return 1;
}

int main(int argc, char **argv)
{
    struct dcc_decshare *share;
    struct dcc_video_slot *in;
    uint32_t generation, epoch, sequence = 0, gate_seen, gate_ms, i;
    int fd, open_ok = 0, key = 0;
    for (fd = 3; fd < 256; ++fd) close(fd);       /* nothing of the NavigationServer stays open here */
    if (argc < 2) return 1;
    generation = (uint32_t)strtoul(argv[1], NULL, 10);
    share = map(DCC_DECSHARE_PATH, sizeof *share);
    in = map(DCC_DECIN_PATH, sizeof *in);
    if (!share || !in) return 2;
    if (share->magic != DCC_DECSHARE_MAGIC || share->version != DCC_DECSHARE_VERSION || share->generation != generation) return 3;
    for (i = 0; i < 256u; ++i) { limit_y[i] = (uint8_t)(16u + (i * 219u + 127u) / 255u); limit_c[i] = (uint8_t)(16u + (i * 224u + 127u) / 255u); }
    share->pid = (uint32_t)getpid();
    epoch = share->epoch;
    sequence = in->sequence & ~1u;                 /* what stands in the slot at the start is not a unit for this program */
    gate_seen = share->gate_alive; gate_ms = now_ms();
    for (;;) {
        struct dcc_i420_source src;
        size_t length = 0;
        uint64_t pts = 0;
        uint32_t flags = 0, before = sequence, t0, t1;
        int got, rc;
        ++share->alive;
        alarm(5);                 /* a decoder that hangs: the alarm ends this program, the watcher starts a new one */
        if (share->quit || share->generation != generation) break;
        t0 = now_ms();
        if (share->gate_alive != gate_seen) { gate_seen = share->gate_alive; gate_ms = t0; }
        else if (t0 && gate_ms && (uint32_t)(t0 - gate_ms) > 10000u) break;       /* the NavigationServer is gone */
        if (share->epoch != epoch) { epoch = share->epoch; key = 0; if (open_ok) dcc_dec_flush(); }
        got = dcc_video_slot_read(in, &sequence, unit, sizeof unit, &length, &pts, &flags);
        if (got < 0) return 4;
        if (got == 0) { delay(2); continue; }
        ++share->units;
        if (!(flags & DCC_VIDEO_FLAG_ACTIVE) || !length) { key = 0; continue; }
        if (before && ((sequence - before) & 0x80000000u) == 0u && sequence - before > 2u) {       /* units were lost on the way here */
            ++share->lost;
            if (!(flags & DCC_VIDEO_FLAG_IDR)) key = 0;
        }
        if (!open_ok) {
            if (dcc_dec_guard(1) != 0) return 5;
            dcc_dec_set_neon(share->want_neon != 0u);
            if (dcc_dec_open() != 0) { ++share->open_fail; delay(200); continue; }
            open_ok = 1;
            share->neon = (uint32_t)dcc_dec_neon();
        }
        if (flags & DCC_VIDEO_FLAG_IDR) key = 1;
        if (!key) { ++share->need; continue; }
        rc = dcc_dec_decode_guarded(unit, length, &src);
        if (rc == DCC_DEC_FAULT) {
            share->fault_signal = (uint32_t)dcc_dec_last_fault();
            ++share->faults;
            _exit(6);          /* the decoder's memory is in an unknown state: a new program starts clean */
        }
        if (rc > 0) {
            if (leave(share, &src)) ++share->decoded;
            t1 = now_ms();
            if (t0 && t1) { uint32_t took = t1 - t0; share->work_ms_sum += took; if (took > share->work_ms_max && took < 60000u) share->work_ms_max = took; }
        } else if (rc < 0) { ++share->errors; key = 0; dcc_dec_flush(); ++share->need; }
    }
    return 0;
}
