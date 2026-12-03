#include "dcc_qnx.h"
#include "dcc_resolve.h"
#include "dcc_ts.h"
#include "dcc_video_slot.h"
#include "dcc_guard.h"
#include "dcc_fcap.h"
#include <stdarg.h>

#define ISO_TX "/dev/transport_server/spawn/isoTX"
#define VIDEO_SLOT "/dev/shmem/mst2_eu_alt111"
#define FD_CAP 16
#define TS_PACKETS_PER_WRITE 64u
#define TS_BLOCK_SIZE (TS_PACKETS_PER_WRITE * DCC_TS_PACKET_SIZE)
#define STALE_POLLS 400u

struct iovec { void *iov_base; size_t iov_len; };
typedef int (*open_fn)(const char *, int, ...);
typedef int (*close_fn)(int);
typedef ssize_t (*write_fn)(int, const void *, size_t);
typedef ssize_t (*writev_fn)(int, const struct iovec *, int);
typedef int (*clock_fn)(int, void *);
#define CLOCK_MONOTONIC_QNX 2
#define FCAP_SERVICE_MS 250u
#define FCAP_PREFIX "/dev/transport_server/"

static volatile int custom_active;
static int guarded;          /* the guard let this part start */
static volatile int worker_started;
static volatile int capturing;   /* beta.13: read-only capture of the factory stream structure, see dcc_fcap.h */
static clock_fn real_clock;
static int clock_ok;
static open_fn real_open;
static close_fn real_close;
static write_fn real_write;
static writev_fn real_writev;
static int iso_fds[FD_CAP];
static uint8_t access_unit[DCC_VIDEO_SLOT_CAPACITY];
static uint8_t transport_stream[TS_BLOCK_SIZE];

struct ts_block {
    size_t used;
    int fd;
    write_fn write_call;
    unsigned completed;
};

static int capture_packet(const uint8_t packet[DCC_TS_PACKET_SIZE], void *opaque)
{
    struct ts_block *block = (struct ts_block *)opaque;
    if (!block || block->used + DCC_TS_PACKET_SIZE > sizeof(transport_stream)) return -1;
    memcpy(transport_stream + block->used, packet, DCC_TS_PACKET_SIZE);
    block->used += DCC_TS_PACKET_SIZE;
    if (block->used == sizeof(transport_stream)) {
        if (block->write_call(block->fd, transport_stream, sizeof(transport_stream)) !=
            (ssize_t)sizeof(transport_stream)) return -1;
        block->used = 0;
        ++block->completed;
    }
    return 0;
}

static int same(const char *a, const char *b)
{
    size_t i = 0;
    if (!a || !b) return 0;
    while (a[i] && b[i] && a[i] == b[i]) ++i;
    return a[i] == b[i];
}

static void remember(int fd)
{
    int i;
    if (fd < 0) return;
    for (i = 0; i < FD_CAP; ++i) if (iso_fds[i] == fd) return;
    for (i = 0; i < FD_CAP; ++i) if (iso_fds[i] < 0) { iso_fds[i] = fd; return; }
}

static int slot_of(int fd)
{
    int i;
    if (fd < 0) return -1;
    for (i = 0; i < FD_CAP; ++i) if (iso_fds[i] == fd) return i;
    return -1;
}

static int tracked(int fd) { return slot_of(fd) >= 0; }

static int starts_with(const char *text, const char *prefix)
{
    size_t i = 0;
    if (!text) return 0;
    while (prefix[i]) { if (text[i] != prefix[i]) return 0; ++i; }
    return 1;
}

/* Milliseconds from the radio's monotonic clock (only differences are used). The layout of struct timespec is detected instead of assumed:
 * the buffer is pre-filled, and a 32-bit {sec, nsec} leaves the upper words untouched. 0 when there is no clock. */
static uint32_t now_ms(void)
{
    uint32_t w[4];
    if (!real_clock) return 0;
    w[0] = w[1] = w[2] = w[3] = 0xa5a5a5a5u;
    if (real_clock(CLOCK_MONOTONIC_QNX, w) != 0) return 0;
    if (w[2] == 0xa5a5a5a5u && w[3] == 0xa5a5a5a5u) return w[0] * 1000u + (uint32_t)(((uint64_t)w[1] * 4295u) >> 32);
    return w[0] * 1000u + (uint32_t)(((uint64_t)w[2] * 4295u) >> 32);
}

static void forget(int fd)
{
    int i;
    for (i = 0; i < FD_CAP; ++i) if (iso_fds[i] == fd) iso_fds[i] = -1;
}

/* Called only by the in-process Stream-111 worker. A crashed worker therefore
 * cannot leave a persistent marker that suppresses stock navigation video. */
void dcc_video_gate_enable(int enabled) { custom_active = enabled != 0; }

int dcc_video_gate_fd(void)
{
    int i;
    for (i = 0; i < FD_CAP; ++i) if (iso_fds[i] >= 0) return iso_fds[i];
    return -1;
}

static const struct dcc_video_slot *map_video_slot(void)
{
    int fd = open(VIDEO_SLOT, O_RDONLY);
    off_t size;
    void *mapping;
    if (fd < 0) return NULL;
    size = lseek(fd, 0, SEEK_END);
    if (size < (off_t)sizeof(struct dcc_video_slot)) { close(fd); return NULL; }
    mapping = mmap(NULL, sizeof(struct dcc_video_slot), PROT_READ, MAP_SHARED, fd, 0);
    close(fd);
    return mapping == MAP_FAILED ? NULL : (const struct dcc_video_slot *)mapping;
}

static char cap_line[DCC_FCAP_LINE_MAX];
static char cap_buffer[4096];
static size_t cap_used;
static uint32_t cap_file_bytes, cap_last_service, cap_ticks;
static int cap_file_started, cap_stopped;

static void cap_flush(void)
{
    int fd;
    if (!cap_used) return;
    fd = open(DCC_FCAP_FILE, O_WRONLY | O_CREAT | (cap_file_started ? 0 : O_TRUNC), 0666);
    if (fd >= 0) {
        if (cap_file_started) lseek(fd, 0, SEEK_END);
        if (write(fd, cap_buffer, cap_used) > 0) { cap_file_started = 1; cap_file_bytes += (uint32_t)cap_used; }
        close(fd);
    }
    cap_used = 0;
}

static void cap_stop(const char *why)
{
    cap_flush();
    capturing = 0;
    cap_stopped = 1;
    dcc_guard_note("gate", why);
}

/* Worker thread only: write what the hot path has collected to the RAM log (the SD logger copies mst2-eu-* files). Never called with a lock held. */
static void capture_service(void)
{
    uint32_t now;
    size_t n;
    if (!capturing || cap_stopped) return;
    now = now_ms();
    if (clock_ok && (uint32_t)(now - cap_last_service) < FCAP_SERVICE_MS) return;
    cap_last_service = now;
    if ((++cap_ticks & 3u) == 0 && dcc_guard_killed()) { cap_stop("factory capture stopped: kill switch"); return; }
    for (;;) {
        n = dcc_fcap_next_line(cap_line, sizeof(cap_line));
        if (!n) n = dcc_fcap_summary_line(cap_line, sizeof(cap_line), now);
        if (!n) break;
        if (cap_file_bytes + cap_used + n > DCC_FCAP_FILE_LIMIT) { cap_stop("factory capture stopped: file limit"); return; }
        if (cap_used + n > sizeof(cap_buffer)) cap_flush();
        memcpy(cap_buffer + cap_used, cap_line, n);
        cap_used += n;
    }
    cap_flush();
}

/* Worker thread only (second way; the HMI bundle is the first): once the radio has been up long enough, this boot is confirmed in the journal. */
static int boot_checked;
static void boot_service(void)
{
    if (boot_checked || !clock_ok || now_ms() < DCC_BOOT_STABLE_MS) return;
    boot_checked = 1;
    dcc_boot_confirm();
}

static void *video_worker(void *unused)
{
    const struct dcc_video_slot *slot = NULL;
    struct dcc_ts_mux mux;
    struct ts_block block;
    uint32_t sequence = 0, flags = 0, stale = 0;
    uint64_t pts90k = 0;
    size_t length = 0;
    int have_idr = 0;
    (void)unused;
    dcc_ts_init(&mux);
    memset(&block, 0, sizeof(block));
    if (!real_write) real_write = (write_fn)dcc_next_symbol("write");
    if (!real_write) return NULL;
    block.write_call = real_write;
    for (;;) {
        int result, fd;
        boot_service();
        capture_service();
        if (!slot) {
            slot = map_video_slot();
            if (!slot) { delay(200); continue; }
        }
        result = dcc_video_slot_read(slot, &sequence, access_unit, sizeof(access_unit),
                                     &length, &pts90k, &flags);
        if (result < 0) {
            custom_active = 0; have_idr = 0; sequence = 0; block.used = 0; slot = NULL;
            delay(200); continue;
        }
        if (result == 0) {
            if (custom_active && ++stale > STALE_POLLS) {
                custom_active = 0; have_idr = 0; block.used = 0; dcc_ts_init(&mux);
            }
            delay(5); continue;
        }
        stale = 0;
        if (!(flags & DCC_VIDEO_FLAG_ACTIVE)) {
            custom_active = 0; have_idr = 0; block.used = 0; dcc_ts_init(&mux); continue;
        }
        if (!have_idr && !(flags & DCC_VIDEO_FLAG_IDR)) continue;
        if (flags & DCC_VIDEO_FLAG_IDR) have_idr = 1;
        fd = dcc_video_gate_fd();
        if (fd < 0) continue;
        block.fd = fd;
        block.completed = 0;
        if (dcc_ts_push_annexb(&mux, access_unit, length, pts90k,
                               capture_packet, &block)) {
            custom_active = 0; have_idr = 0; block.used = 0; dcc_ts_init(&mux); continue;
        }
        if (block.completed) custom_active = 1;
    }
}

/* The real libc functions. Looked up once at load time, with the named-library fallback; the wrappers below
 * only retry RTLD_NEXT (no dlopen inside open/close/write) and return -1 when nothing is found, never a NULL call. */
static void resolve_real(void)
{
    if (!real_open) real_open = (open_fn)dcc_next_symbol("open");
    if (!real_close) real_close = (close_fn)dcc_next_symbol("close");
    if (!real_write) real_write = (write_fn)dcc_next_symbol("write");
    if (!real_writev) real_writev = (writev_fn)dcc_next_symbol("writev");
    if (!real_clock) real_clock = (clock_fn)dcc_next_symbol("clock_gettime");
    if (!real_open) real_open = (open_fn)dcc_library_symbol("libc.so.3", "open");
    if (!real_close) real_close = (close_fn)dcc_library_symbol("libc.so.3", "close");
    if (!real_write) real_write = (write_fn)dcc_library_symbol("libc.so.3", "write");
    if (!real_writev) real_writev = (writev_fn)dcc_library_symbol("libc.so.3", "writev");
    if (!real_clock) real_clock = (clock_fn)dcc_library_symbol("libc.so.3", "clock_gettime");
}

/* The worker starts with the first open of the isoTX device (the process is fully up then), not in DT_INIT: a thread started before the
 * process finished initialising made the reference project's unit reset right after boot. */
static void start_worker_once(void)
{
    pthread_t worker;
    if (worker_started || !guarded || dcc_guard_killed()) return;
    worker_started = 1;
    if (pthread_create(&worker, NULL, video_worker, NULL) == 0) {
        pthread_detach(worker);
        dcc_guard_note("gate", capturing ? "isoTX opened: worker and factory-stream capture running" : "isoTX opened: worker running");
    }
}

void dcc_video_gate_init(void)
{
    int i;
    custom_active = 0;
    for (i = 0; i < FD_CAP; ++i) iso_fds[i] = -1;
    resolve_real();
    guarded = dcc_guard_start("gate");
    clock_ok = now_ms() != 0;
    dcc_fcap_set_clock(clock_ok);
    capturing = guarded;
}

void dcc_video_gate_fini(void)
{
    if (guarded) dcc_guard_end("gate");
}

int open(const char *path, int flags, ...)
{
    open_fn next = real_open;
    int fd;
    if (!next) next = real_open = (open_fn)dcc_next_symbol("open");
    if (!next) return -1;
    if (flags & O_CREAT) {
        va_list ap;
        int mode;
        va_start(ap, flags); mode = va_arg(ap, int); va_end(ap);
        fd = next(path, flags, mode);
    } else fd = next(path, flags);
    if (same(path, ISO_TX)) {
        remember(fd); start_worker_once();
        if (capturing && fd >= 0) dcc_fcap_open(now_ms(), slot_of(fd), 1, path);
    } else if (capturing && fd >= 0 && starts_with(path, FCAP_PREFIX)) dcc_fcap_open(now_ms(), -1, 0, path);
    return fd;
}

int close(int fd)
{
    close_fn next = real_close;
    if (!next) next = real_close = (close_fn)dcc_next_symbol("close");
    if (!next) return -1;
    if (capturing) { int slot = slot_of(fd); if (slot >= 0) dcc_fcap_close(now_ms(), slot); }
    forget(fd);
    return next(fd);
}

ssize_t write(int fd, const void *data, size_t length)
{
    write_fn next = real_write;
    int slot;
    if (!next) next = real_write = (write_fn)dcc_next_symbol("write");
    if (!next) return -1;
    slot = capturing ? slot_of(fd) : -1;
    if (slot >= 0 && dcc_fcap_begin(now_ms(), slot, 1)) { dcc_fcap_segment(data, length); dcc_fcap_end(); }
    if (custom_active && tracked(fd)) return (ssize_t)length;
    return next(fd, data, length);
}

ssize_t writev(int fd, const struct iovec *iov, int count)
{
    writev_fn next = real_writev;
    size_t total = 0;
    int i, slot;
    if (!next) next = real_writev = (writev_fn)dcc_next_symbol("writev");
    if (!next) return -1;
    slot = capturing ? slot_of(fd) : -1;
    if (slot >= 0 && iov && count > 0 && dcc_fcap_begin(now_ms(), slot, count)) {
        for (i = 0; i < count && i < 32; ++i) dcc_fcap_segment(iov[i].iov_base, iov[i].iov_len);
        dcc_fcap_end();
    }
    if (custom_active && tracked(fd)) {
        if (!iov || count < 0) return next(fd, iov, count);
        for (i = 0; i < count; ++i) total += iov[i].iov_len;
        return (ssize_t)total;
    }
    return next(fd, iov, count);
}
