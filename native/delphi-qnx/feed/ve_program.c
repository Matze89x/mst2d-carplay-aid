/* The decoder as a program of its own (mst2-eu-decoder, from beta.34). Started and watched by the video part inside the NavigationServer
 * (src/video_gate.c). It reads the phone's access units from a latest-frame slot, decodes them (FFmpeg, LGPL, the same decoder object as before),
 * fits the picture to the window of the cluster (1010 x 376, NV12, limited range) and leaves it in a shared block (dcc_decshare.h).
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
#include "ve_limit.h"

static const char block_tag[] __attribute__((used)) = DCC_DECSHARE_TAG;      /* read by verify.sh */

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
static int leave(struct dcc_decshare *share, const struct dcc_i420_source *src, uint32_t in_ms)
{
    struct dcc_nv12_target t;
    uint32_t W = share->width, H = share->height;      /* the window of this car's cluster, named by the video part */
    size_t i, n;
    int idx;
    if (!((W == 800u && H == 480u) || (W == 1010u && H == 376u))) { W = DCC_DECSHARE_WIDTH; H = DCC_DECSHARE_HEIGHT; }
    n = (size_t)W * H;
    for (idx = 0; idx < 3; ++idx) if (idx != share->ready && idx != share->reading && idx != share->held) break;
    if (idx == 3) return 0;
    if (src->full && src->width == W && src->height == H) {      /* AID2 build: the usual case, in one go */
        uint8_t *to = share->pic[idx];
        const int neon = dcc_dec_neon();
        uint32_t y, x;
        for (y = 0; y < H; ++y, to += W) {
            const uint8_t *from = src->y + (size_t)y * src->y_stride;
            if (neon) dcc_limit_y(to, from, W, limit_y);
            else for (x = 0; x < W; ++x) to[x] = limit_y[from[x]];
        }
        for (y = 0; y < H / 2u; ++y, to += W) {
            const uint8_t *u = src->u + (size_t)y * src->u_stride, *v = src->v + (size_t)y * src->v_stride;
            if (neon) dcc_limit_uv(to, u, v, W / 2u, limit_c);
            else for (x = 0; x < W / 2u; ++x) { to[2u * x] = limit_c[u[x]]; to[2u * x + 1u] = limit_c[v[x]]; }
        }
        share->pic_w[idx] = W; share->pic_h[idx] = H; share->pic_in_ms[idx] = in_ms;
        __sync_synchronize();
        share->ready = idx;
        ++share->published;
        return 1;
    }
    t.data = share->pic[idx]; t.stride = W; t.buffer_rows = H; t.width = W; t.height = H;
    if (dcc_nv12_fit(&t, src) != 0) return 0;
    if (src->full) {          /* an iPhone sends full range, the cluster is coded for limited range */
        for (i = 0; i < n; ++i) share->pic[idx][i] = limit_y[share->pic[idx][i]];
        for (i = n; i < n + n / 2u; ++i) share->pic[idx][i] = limit_c[share->pic[idx][i]];
    }
    share->pic_w[idx] = W; share->pic_h[idx] = H; share->pic_in_ms[idx] = in_ms;
    __sync_synchronize();
    share->ready = idx;
    ++share->published;
    return 1;
}

/* AID2 build: "mst2-eu-decoder cpu" writes the processor time used so far by every process (thread 0) and every thread, "pid thread milliseconds", for the log of the card.
 * The clocks are only read. The script that asks (its parent) is put below CarPlay (10) first, so that the log does not slow the phone's screen down. */
int setprio(int, int);
int getppid(void);
int ClockId(int pid, int tid);
int ClockTime(int id, const uint64_t *set, uint64_t *old);
void *opendir(const char *);
void *readdir(void *);
int closedir(void *);
#define DIRENT_NAME 20u        /* QNX 6.5, 32 bit: two 64-bit words, two 16-bit lengths, the name */
static unsigned put_number(char *to, uint32_t v)
{
    char t[10];
    unsigned n = 0, i;
    do { t[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    for (i = 0; i < n; ++i) to[i] = t[n - 1u - i];
    return n;
}
static int cpu_report(void)
{
    static char out[4096];
    unsigned used = 0;
    void *dir, *entry;
    alarm(10);
    if (getppid() > 1) (void)setprio(getppid(), 8);
    (void)setprio(0, 8);
    dir = opendir("/proc");
    if (!dir) return 7;
    while ((entry = readdir(dir)) != NULL) {
        const char *name = (const char *)entry + DIRENT_NAME;
        uint32_t pid = 0;
        int tid, missing = 0;
        while (*name >= '0' && *name <= '9') pid = pid * 10u + (uint32_t)(*name++ - '0');
        if (*name || !pid) continue;
        for (tid = 0; tid < 400 && missing < 40; ++tid) {
            uint64_t ns = 0;
            int id = ClockId((int)pid, tid);
            if (id == -1 || ClockTime(id, NULL, &ns) == -1) { ++missing; continue; }
            missing = 0;
            used += put_number(out + used, pid); out[used++] = ' ';
            used += put_number(out + used, (uint32_t)tid); out[used++] = ' ';
            used += put_number(out + used, (uint32_t)(ns / 1000000u)); out[used++] = '\n';
            if (used > sizeof out - 40u) { if (write(1, out, used) < 0) return 8; used = 0; }
        }
    }
    if (used && write(1, out, used) < 0) return 8;
    return 0;
}

/* AID2 build: "mst2-eu-decoder watch" writes twice a second how busy the radio is, for the log of the card: "ms-since-start idle-ms pid:ms pid:ms ...". One line covers the
 * time since the line before; idle is the sum of both processor cores (1000 = both free for 500 ms), only processes with 10 ms or more are named. Written every 20 s,
 * ends by itself after 3 hours. Only clocks are read. */
#define WATCH_PIDS 200u
static int cpu_watch(void)
{
    static char out[8192];
    static uint32_t pid[WATCH_PIDS], old[WATCH_PIDS];
    static uint8_t known[WATCH_PIDS];
    unsigned count = 0, used = 0, i;
    uint32_t round, wrote, idle_old = 0, idle_known = 0;
    (void)setprio(0, 12);
    wrote = now_ms();
    for (round = 0; round < 21600u; ++round) {
        uint32_t t = now_ms(), idle = 0;
        unsigned line = used;
        alarm(30);
        if (round % 8u == 0) {            /* the list of programs every 4 s */
            void *dir = opendir("/proc"), *entry;
            unsigned n = 0;
            static uint32_t fresh[WATCH_PIDS], fresh_old[WATCH_PIDS];
            static uint8_t fresh_known[WATCH_PIDS];
            if (!dir) return 7;
            while (n < WATCH_PIDS && (entry = readdir(dir)) != NULL) {
                const char *name = (const char *)entry + DIRENT_NAME;
                uint32_t p = 0;
                while (*name >= '0' && *name <= '9') p = p * 10u + (uint32_t)(*name++ - '0');
                if (*name || p < 2u) continue;
                fresh[n] = p; fresh_known[n] = 0;
                for (i = 0; i < count; ++i) if (pid[i] == p) { fresh_old[n] = old[i]; fresh_known[n] = known[i]; break; }
                ++n;
            }
            (void)closedir(dir);
            for (i = 0; i < n; ++i) { pid[i] = fresh[i]; old[i] = fresh_old[i]; known[i] = fresh_known[i]; }
            count = n;
        }
        for (i = 1; i <= 2u; ++i) {        /* the idle threads of the two cores */
            uint64_t ns = 0;
            int id = ClockId(1, (int)i);
            if (id != -1 && ClockTime(id, NULL, &ns) != -1) idle += (uint32_t)(ns / 1000000u);
        }
        used += put_number(out + used, t); out[used++] = ' ';
        used += put_number(out + used, idle_known ? idle - idle_old : 0u);
        idle_old = idle;
        for (i = 0; i < count && used < line + 1500u; ++i) {
            uint64_t ns = 0;
            uint32_t ms;
            int id = ClockId((int)pid[i], 0);
            if (id == -1 || ClockTime(id, NULL, &ns) == -1) { known[i] = 0; continue; }
            ms = (uint32_t)(ns / 1000000u);
            if (known[i] && ms - old[i] >= 10u && ms >= old[i]) {
                out[used++] = ' '; used += put_number(out + used, pid[i]); out[used++] = ':'; used += put_number(out + used, ms - old[i]);
            }
            old[i] = ms; known[i] = 1;
        }
        out[used++] = '\n';
        if (!idle_known) { idle_known = 1; used = line; }      /* the first look has nothing to compare with */
        if (used > sizeof out - 1600u || (uint32_t)(t - wrote) >= 20000u) {
            if (used && write(1, out, used) < 0) return 8;
            used = 0; wrote = t;
        }
        delay(500);
    }
    if (used && write(1, out, used) < 0) return 8;
    return 0;
}

int main(int argc, char **argv)
{
    struct dcc_decshare *share;
    struct dcc_decin *in;
    uint32_t generation, epoch, taken = 0, left_ms = 0, alarm_ms = 0, gate_seen, gate_ms, i;
    int fd, open_ok = 0, key = 0;
    for (fd = 3; fd < 256; ++fd) close(fd);       /* nothing of the NavigationServer stays open here */
    if (argc < 2) return 1;
    if (argv[1][0] == 'c') return cpu_report();
    if (argv[1][0] == 'w') return cpu_watch();
    generation = (uint32_t)strtoul(argv[1], NULL, 10);
    share = map(DCC_DECSHARE_PATH, sizeof *share);
    in = map(DCC_DECIN_PATH, sizeof *in);
    if (!share || !in) return 2;
    if (share->magic != DCC_DECSHARE_MAGIC || share->version != DCC_DECSHARE_VERSION || share->generation != generation) return 3;
    for (i = 0; i < 256u; ++i) { limit_y[i] = (uint8_t)(16u + (i * 219u + 127u) / 255u); limit_c[i] = (uint8_t)(16u + (i * 224u + 127u) / 255u); }
    share->pid = (uint32_t)getpid();
    epoch = share->epoch;
    gate_seen = share->gate_alive; gate_ms = now_ms();
    for (;;) {
        struct dcc_i420_source src;
        size_t length = 0;
        uint64_t pts = 0;
        uint32_t flags = 0, sequence, count, t0, t1;
        int got, rc;
        ++share->alive;
        if (share->quit || share->generation != generation) break;
        t0 = now_ms();
        if (!alarm_ms || !t0 || (uint32_t)(t0 - alarm_ms) >= 1000u) { alarm(6); alarm_ms = t0; }   /* a decoder that hangs: the alarm ends this program, the watcher starts a new one */
        if (share->gate_alive != gate_seen) { gate_seen = share->gate_alive; gate_ms = t0; }
        else if (t0 && gate_ms && (uint32_t)(t0 - gate_ms) > 10000u) break;       /* the NavigationServer is gone */
        if (share->epoch != epoch) { epoch = share->epoch; key = 0; if (open_ok) dcc_dec_flush(); }
        count = share->in_count;
        if (count == taken) { delay(4); continue; }
        __sync_synchronize();
        if (count - taken > DCC_DECIN_UNITS - 1u) {       /* too slow: units were overwritten; go on with the newest one, behind a key frame only */
            taken = count - 1u;
            ++share->lost;
            key = 0;
        }
        sequence = 0;
        got = dcc_video_slot_read(&in->q[taken % DCC_DECIN_UNITS], &sequence, unit, sizeof unit, &length, &pts, &flags);
        if (got < 0) return 4;
        if (got == 0) { delay(1); continue; }             /* being overwritten right now: the look above finds that out */
        ++taken;
        ++share->units;
        if (!(flags & DCC_VIDEO_FLAG_ACTIVE) || !length) { key = 0; continue; }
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
            /* more units are waiting: this picture would be replaced at once; it is left out, but never for more than 100 ms */
            if (share->in_count != taken && t0 && left_ms && (uint32_t)(t0 - left_ms) < 100u) ++share->decoded;
            else if (leave(share, &src, (uint32_t)pts)) { ++share->decoded; left_ms = t0 ? t0 : 1u; }
            t1 = now_ms();
            if (t0 && t1) { uint32_t took = t1 - t0; share->work_ms_sum += took; if (took > share->work_ms_max && took < 60000u) share->work_ms_max = took; }
        } else if (rc < 0) { ++share->errors; key = 0; dcc_dec_flush(); ++share->need; }
    }
    return 0;
}
