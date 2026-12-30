/* Computer test of the decoder program (feed/ve_program.c) with a stand-in decoder: an access unit goes in through the slot, a window picture comes
 * out in the shared block (limited range, never in a buffer the encoder hook holds), a lost unit makes it wait for a key frame, and the program ends
 * on quit and refuses a block of another start. The real decoder (FFmpeg) is not part of this test. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/mman.h>
#include "dcc_nv12.h"
#include "dcc_video_slot.h"
#include "dcc_decshare.h"
/* AID2 build: the row functions with vector instructions exist for the radio only (feed/ve_limit.c, compared with the tables in the emulator); the clocks of the CPU report as well */
void dcc_limit_y(uint8_t *to, const uint8_t *from, uint32_t n, const uint8_t *table) { while (n--) *to++ = table[*from++]; }
void dcc_limit_uv(uint8_t *to, const uint8_t *u, const uint8_t *v, uint32_t n, const uint8_t *table) { for (; n; --n, to += 2) { to[0] = table[*u++]; to[1] = table[*v++]; } }
int ClockId(int pid, int tid) { (void)pid; (void)tid; return -1; }
int setprio(int pid, int prio);
int setprio(int pid, int prio) { (void)pid; (void)prio; return 0; }
int ClockTime(int id, const uint64_t *set, uint64_t *old) { (void)id; (void)set; (void)old; return -1; }

int program_main(int argc, char **argv);
/* the stand-in decoder: every unit gives a full-range picture of 1280 x 720 whose luma is the first byte of the unit */
static uint8_t py[1280 * 720], pu[640 * 360], pv[640 * 360];
static int flushes;
int dcc_dec_open(void) { return 0; }
void dcc_dec_flush(void) { ++flushes; }
void dcc_dec_set_neon(int on) { (void)on; }
int dcc_dec_neon(void) { return 0; }
int dcc_dec_guard(int on) { (void)on; return 0; }
int dcc_dec_last_fault(void) { return 0; }
int dcc_dec_decode_guarded(const uint8_t *au, size_t length, struct dcc_i420_source *out)
{
    (void)length;
    memset(py, au[0], sizeof py); memset(pu, 128, sizeof pu); memset(pv, 128, sizeof pv);
    out->y = py; out->u = pu; out->v = pv; out->y_stride = 1280; out->u_stride = 640; out->v_stride = 640; out->width = 1280; out->height = 720; out->full = 1;
    return 1;
}

static void *object(const char *path, size_t size)
{
    int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0600);
    void *p;
    if (fd < 0 || ftruncate(fd, (off_t)size) != 0) return NULL;
    p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    return p == MAP_FAILED ? NULL : p;
}
static int result;
static void *run(void *arg) { char *argv[3] = { "mst2-eu-decoder", arg, NULL }; result = program_main(2, argv); return NULL; }
static int wait_for(volatile uint32_t *word, uint32_t value)
{
    int i;
    for (i = 0; i < 1000 && *word != value; ++i) usleep(2000);
    return *word == value;
}

#define PUBLISH(...) do { dcc_video_slot_publish(&in->q[share->in_count % DCC_DECIN_UNITS], __VA_ARGS__); __sync_synchronize(); ++share->in_count; } while (0)
int main(int argc, char **argv)
{
    struct dcc_decshare *share;
    struct dcc_decin *in;
    pthread_t t;
    uint8_t unit[64];
    int bad = 0, first;
    if (argc < 3) return 2;
    share = object(argv[1], sizeof *share); in = object(argv[2], sizeof *in);
    if (!share || !in) { printf("veprogram: no shared files\n"); return 2; }
    share->magic = DCC_DECSHARE_MAGIC; share->version = DCC_DECSHARE_VERSION; share->generation = 77; share->ready = -1; share->reading = -1; share->held = -1;
    { unsigned q; for (q = 0; q < DCC_DECIN_UNITS; ++q) dcc_video_slot_init(&in->q[q]); }
    { char *other[3] = { "mst2-eu-decoder", "78", NULL }; if (program_main(2, other) != 3) { printf("block of another start accepted\n"); ++bad; } }
    pthread_create(&t, NULL, run, "77");
    if (!wait_for(&share->pid, (uint32_t)getpid())) { printf("program did not come up\n"); ++bad; }
    memset(unit, 255, sizeof unit);
    PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE);                       /* a delta unit first: it waits for a key frame */
    if (!wait_for(&share->need, 1u) || share->published) { printf("delta unit without key frame decoded\n"); ++bad; }
    PUBLISH(unit, sizeof unit, 4711, DCC_VIDEO_FLAG_ACTIVE | DCC_VIDEO_FLAG_IDR);
    if (!wait_for(&share->published, 1u)) { printf("no picture\n"); ++bad; }
    first = share->ready;
    if (first >= 0 && first <= 2 && share->pic_in_ms[first] != 4711u) { printf("the time the unit was taken did not travel with its picture\n"); ++bad; }   /* beta.44 */
    if (first < 0 || first > 2 || share->pic[first][DCC_DECSHARE_WIDTH * 200 + 400] != 235 || share->pic[first][DCC_DECSHARE_WIDTH * DCC_DECSHARE_HEIGHT + 400] != 128) { printf("picture wrong (range or size)\n"); ++bad; }
    share->held = first; share->reading = (first + 1) % 3;                                         /* the hook holds two buffers: the third is the only one left */
    memset(unit, 0, sizeof unit);
    PUBLISH(unit, sizeof unit, 4800, DCC_VIDEO_FLAG_ACTIVE);
    if (wait_for(&share->published, 2u) && (share->pic_in_ms[share->ready] != 4800u || share->pic_in_ms[first] != 4711u)) { printf("the time of the second unit is wrong or the first one was overwritten\n"); ++bad; }
    if (!wait_for(&share->published, 2u) || share->ready != (first + 2) % 3 || share->pic[share->ready][0] != 16) { printf("second picture went into a held buffer\n"); ++bad; }
    if (share->pic[first][0] != 235) { printf("picture on show overwritten\n"); ++bad; }
    ++share->epoch;                                                                                 /* the video part lost units: drop and wait for a key frame */
    usleep(50000);
    PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE);
    usleep(100000);
    if (share->published != 2u || !flushes) { printf("delta unit after a loss decoded\n"); ++bad; }
    {   /* three units at once: none is lost. Then more than the queue holds: the loss is noticed and a delta unit is not decoded */
        uint32_t lost = share->lost, units = share->units, k;
        PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE | DCC_VIDEO_FLAG_IDR);
        PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE); PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE);
        if (!wait_for(&share->units, units + 3u) || share->lost != lost) { printf("burst of three: units lost\n"); ++bad; }
        usleep(100000);
        for (k = 0; k < 40u; ++k) PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE);
        usleep(300000);
        if (share->lost == lost) { printf("overrun not noticed (or the computer was fast enough)\n"); }
    }
    {   /* both clusters (beta.36): the video part names the window of the 10.25" cluster, the next picture is fitted to it and says so */
        uint32_t before, now;
        int idx;
        if (share->pic_w[first] != 800u || share->pic_h[first] != 480u) { printf("first picture does not carry the 12.3 inch window\n"); ++bad; }
        usleep(300000);                                   /* let the burst above run out */
        share->held = -1; share->reading = -1;
        share->width = 1010u; share->height = 376u;
        memset(unit, 255, sizeof unit);
        before = share->published;
        PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE | DCC_VIDEO_FLAG_IDR);
        if (!wait_for(&share->published, before + 1u)) { printf("no picture for the 10.25 inch window\n"); ++bad; }
        idx = share->ready;
        if (idx < 0 || idx > 2 || share->pic_w[idx] != 1010u || share->pic_h[idx] != 376u) { printf("picture does not carry the 10.25 inch window\n"); ++bad; }
        else if (share->pic[idx][1010 * 200 + 1009] != 235 || share->pic[idx][1010 * 376 + 1010 * 100 + 400] != 128) { printf("10.25 inch picture wrong (range or size)\n"); ++bad; }
        share->width = 999u; share->height = 376u;        /* a window nobody knows: the 12.3 inch one is used */
        now = share->published;
        memset(unit, 0, sizeof unit);
        PUBLISH(unit, sizeof unit, 0, DCC_VIDEO_FLAG_ACTIVE | DCC_VIDEO_FLAG_IDR);
        if (!wait_for(&share->published, now + 1u) || share->pic_w[share->ready] != 800u || share->pic_h[share->ready] != 480u) { printf("unknown window not turned into the 12.3 inch one\n"); ++bad; }
    }
    share->quit = 1;
    pthread_join(t, NULL);
    if (result != 0) { printf("program did not end on quit (%d)\n", result); ++bad; }
    printf(bad ? "veprogram FAILED: %d\n" : "veprogram ok\n", bad);
    return bad ? 1 : 0;
}
