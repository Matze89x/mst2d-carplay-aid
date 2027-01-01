#include "dcc_testpic.h"
#ifdef DCC_FEED
#include "dcc_phase.h"
#include "dcc_vefeed.h"
#include "dcc_aid.h"
#include "dcc_feed.h"
#include "dcc_directfit.h"
#include "dcc_decshare.h"
int dcc_dec_open(void);
void dcc_dec_flush(void);
int dcc_dec_decode(const uint8_t *au, size_t length, struct dcc_i420_source *out);
void dcc_dec_close(void);
void dcc_dec_set_neon(int on);
int dcc_dec_neon(void);
void dcc_dec_abandon(void);
int dcc_dec_guard(int on);
int dcc_dec_last_fault(void);
int dcc_dec_decode_guarded(const uint8_t *au, size_t length, struct dcc_i420_source *out);
#define DCC_DEC_FAULT (-100)
#endif
#include "dcc_qnx.h"
#include "dcc_resolve.h"
#include "dcc_ts.h"
#include "dcc_tsf.h"
#include "dcc_tsconf.h"
#include "dcc_video_slot.h"
#include "dcc_video_gop.h"
#include "dcc_recent.h"
#include "dcc_carrier.h"
#include "dcc_guard.h"
#include "dcc_fcap.h"
#include "dcc_health.h"
#include "dcc_syncreq.h"
#include "dcc_silence.h"
#include "dcc_stage.h"
#include "dcc_measure.h"
#include "dcc_mapurl.h"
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

/* Milliseconds from the radio's monotonic clock (only differences are used); 0 when there is no clock. The layout of struct timespec is
 * detected instead of assumed, see dcc_stage.h. */
static uint32_t now_ms(void) { return dcc_stage_clock_ms((dcc_stage_clock_fn)real_clock); }

static void forget(int fd)
{
    int i;
    for (i = 0; i < FD_CAP; ++i) if (iso_fds[i] == fd) iso_fds[i] = -1;
}

/* ---- carrier mode (default): the factory keeps writing its own constant-rate stream into isoTX and only the payload of its video and null
 * packets is exchanged for the packets of the phone picture (src/dcc_carrier.c: re-aligner, state machine, PMT patch). Whatever goes wrong the
 * stream goes on as the factory wrote it. The file /dev/shmem/mst2-eu-carrier.off (RAM, gone after a reboot) switches back to the own stream
 * (profiles W/U below); the kill switches and the missing clock do the same. One descriptor is handled: the first isoTX that was opened. */
#define CAR_OFF_FILE "/dev/shmem/mst2-eu-carrier.off"
#define CAR_STATE_FILE "/dev/shmem/mst2-eu-carrier.state"
#define CAR_EVENTS_MAX 150u
enum { CAR_NONE = 0, CAR_OBSERVE = 1, CAR_FEED = 2 };

static int session_open;     /* a map stream session of either kind is running (defined with the session state below) */
static void gate_event(const char *text, int have_number, uint32_t number);

struct car_io { write_fn write_call; int fd; };
static struct dcc_car car;                  /* about 1.1 MB in bss: the big arrays are not touched before use */
static struct car_io car_io;
static volatile int car_fd = -1;
static volatile int car_busy;               /* one thread at a time inside the carrier; another one passes its call through and marks the stream lost */
static volatile int car_lost;
static volatile int car_unknown = 1;        /* the position in the stream is not known (the carrier was off, or a call was not seen) */
static int car_mode;                        /* worker: the running map stream session is a carrier session */
static uint32_t car_trans_seen, car_key_req_seen, car_events_logged, car_last_check, car_take_seen, car_take_logged;
/* beta.26: the turn of the worker is a sign of life of the source for the carrier (the measured factory behaviour counts the worker's clock, not the arrival of pictures). 1 = on;
 * 0 = as beta.25: only a moved keepalive counter is a sign of life (then a source that is silent for 100 s ends TAKEOVER, a crashed phone side is let go of). */
#define GATE_TICK_IS_ALIVE 1
static uint32_t st_car_sessions, st_car_switch_edges, st_car_key_restarts, st_car_overflow, st_car_write_calls, st_car_writev_calls, st_car_lost_calls;

/* The lock is a real atomic on the radio (ARM); the host tests run one thread, and the freestanding host link has no outline atomics. */
static int car_try_lock(void)
{
#if defined(__arm__)
    return !__sync_lock_test_and_set(&car_busy, 1);
#else
    if (car_busy) return 0;
    car_busy = 1;
    return 1;
#endif
}

static void car_unlock(void)
{
#if defined(__arm__)
    __sync_lock_release(&car_busy);
#else
    car_busy = 0;
#endif
}

static long car_sink(const uint8_t *data, size_t length, void *opaque)
{
    struct car_io *io = (struct car_io *)opaque;
    if (!io || !io->write_call) return -1;
    return (long)io->write_call(io->fd, data, length);
}

static long car_drop_sink(const uint8_t *data, size_t length, void *opaque) { (void)data; (void)opaque; return (long)length; }

/* Called first by the write/writev hook for a descriptor. CAR_NONE: not the carrier's call (the earlier behaviour applies); CAR_OBSERVE: pass the
 * call to the device untouched and report what it accepted (car_after); CAR_FEED: the carrier handles the bytes. For the last two car_busy is held
 * until car_leave(). */
static int car_enter(int fd, write_fn write_call, uint32_t ms)
{
    if (fd < 0 || fd != car_fd || !write_call) return CAR_NONE;
    if (!car_try_lock()) { car_lost = 1; ++st_car_lost_calls; return CAR_NONE; }
    car_io.write_call = write_call; car_io.fd = fd;
    if (car_lost) {
        car_lost = 0;
        if (car.engaged) dcc_car_release(&car, car_drop_sink, NULL, ms);
        car_unknown = 1;
    }
    if (!car.enabled) {
        if (car.engaged) dcc_car_release(&car, car_sink, &car_io, ms);
        car_unknown = 1;
        car_unlock();
        return CAR_NONE;
    }
    if (car_unknown) { dcc_car_stream_unknown(&car); car_unknown = 0; }
    return dcc_car_engaged(&car, ms) ? CAR_FEED : CAR_OBSERVE;
}

static void car_leave(void) { car_unlock(); }

/* isoTX was opened: a new factory stream begins at its first byte. */
static void car_open(int fd, uint32_t ms)
{
    if (fd < 0 || car_fd >= 0) return;
    if (!car_try_lock()) { car_lost = 1; car_fd = fd; return; }
    dcc_car_stream_open(&car);
    car_unknown = 0;
    car_fd = fd;
    (void)ms;
    car_unlock();
}

/* The descriptor is closed: what the carrier holds goes to the device first. */
static void car_close(int fd, write_fn write_call, uint32_t ms)
{
    if (fd < 0 || fd != car_fd) return;
    if (car_try_lock()) {
        car_io.write_call = write_call; car_io.fd = fd;
        if (car.engaged && write_call) dcc_car_release(&car, car_sink, &car_io, ms);
        car_unlock();
    } else car_lost = 1;
    car_fd = -1;
    car_unknown = 1;
}

/* Carrier switch: decided by the guard, the clock and the RAM file. An own-stream session that is running is not interrupted by switching on. */
static void car_update_enable(int log)
{
    int want = guarded && clock_ok && !dcc_guard_killed() && !dcc_guard_exists(CAR_OFF_FILE);
    if (want == (int)car.enabled) return;
    if (want && session_open && !car_mode) return;
    dcc_car_set_enabled(&car, want);
    ++st_car_switch_edges;
    if (log) gate_event(want ? "carrier mode on" : "carrier mode off (switch file, kill switch or no clock): own stream path", 0, 0);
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

/* The same mapping, writable when the object lets us (beta.17): the two words at its end are the way back to the phone side (a request for a key
 * frame). When it does not, the part reads as before and the diagnosis says so (need_channel=0); nothing else changes. */
static struct dcc_video_slot *slot_w;

static const struct dcc_video_slot *map_video_slot(void)
{
    int writable = 1;
    int fd = open(VIDEO_SLOT, O_RDWR);
    off_t size;
    void *mapping;
    if (fd < 0) { writable = 0; fd = open(VIDEO_SLOT, O_RDONLY); }
    if (fd < 0) return NULL;
    size = lseek(fd, 0, SEEK_END);
    if (size < (off_t)sizeof(struct dcc_video_slot)) { close(fd); return NULL; }
    mapping = mmap(NULL, sizeof(struct dcc_video_slot), writable ? (PROT_READ | PROT_WRITE) : PROT_READ, MAP_SHARED, fd, 0);
    close(fd);
    if (mapping == MAP_FAILED && writable) {     /* the object refuses a writable mapping: read only */
        writable = 0;
        fd = open(VIDEO_SLOT, O_RDONLY);
        if (fd < 0) return NULL;
        mapping = mmap(NULL, sizeof(struct dcc_video_slot), PROT_READ, MAP_SHARED, fd, 0);
        close(fd);
    }
    if (mapping == MAP_FAILED) return NULL;
    slot_w = writable ? (struct dcc_video_slot *)mapping : NULL;
    return (const struct dcc_video_slot *)mapping;
}


/* ====================================================================================================================================== */
/* beta.25: sync request of the HMI, output health for the HMI, history of the access units                                                */
/* ====================================================================================================================================== */

static void raise_need(uint32_t reason, uint32_t now);
static int have_idr;                   /* (defined with the session state below) */
static uint32_t st_need_reasons, st_need_nochannel;

/* ---- the sync request of the HMI (dcc_syncreq.h): its RAM file is read with the real open/read/close, never through our own hook ---- */
static struct dcc_syncreq syncreq;
static uint32_t st_sync_idle, st_sync_sent;

static void sync_service(uint32_t now)
{
    char text[DCC_SYNC_MAX_BYTES + 1u];
    int fd, n = -1;
    if (!dcc_syncreq_due(&syncreq, now, car_mode && session_open)) return;
    if (real_open && real_close) {
        fd = real_open(DCC_SYNC_FILE, O_RDONLY);
        if (fd >= 0) {
            ssize_t r = read(fd, text, DCC_SYNC_MAX_BYTES);
            n = r < 0 ? 0 : (int)r;
            real_close(fd);
        }
    }
    dcc_syncreq_note(&syncreq, text, n);
    if (!dcc_syncreq_act(&syncreq, now)) return;
    /* A request for a fresh picture: only while a phone picture is on its way; the phone side answers it like a loss (forceKeyFrame until a key frame is
     * published). It does not open the episode of raise_need(): a request is not a loss, and it must never end the map stream after 5 s. */
    if (!(car_mode && session_open)) { ++st_sync_idle; return; }
    st_need_reasons |= DCC_VIDEO_NEED_SYNC;
    if (slot_w) { dcc_video_slot_need(slot_w, DCC_VIDEO_NEED_SYNC); ++st_sync_sent; }
    else ++st_need_nochannel;
}

/* ---- the output health file for the HMI (dcc_health.h) ---- */
static struct dcc_health health;

static int health_write(void)
{
    char text[DCC_HEALTH_BYTES];
    int fd, ok = 0;
    if (!real_open || !real_close || !real_write) return 0;
    dcc_health_text(&health, text);
    fd = real_open(DCC_HEALTH_FILE, O_WRONLY | O_CREAT, 0666);   /* no truncation: the 16 bytes are replaced in place, the file is never empty */
    if (fd < 0) return 0;
    if (real_write(fd, text, sizeof(text)) == (ssize_t)sizeof(text)) ok = 1;
    real_close(fd);
    return ok;
}

static void health_service(uint32_t now)
{
    struct dcc_health_in in;
    const struct dcc_car_stats *c = &car.stats;
    uint32_t out_b = dcc_car_backlog_out(&car), ring_b = dcc_car_backlog_ring(&car);
    in.now = now;
    in.session = (car_mode && session_open) ? 1u : 0u;
    in.carrying = (in.session && car.enabled && car.engaged) ? 1u : 0u;
    in.backlog = out_b > ring_b ? out_b : ring_b;
    in.hard_total = c->out_overflow + c->sink_errors + c->au_refused_full + c->leave_reason[DCC_CAR_R_BACKLOG] + c->leave_reason[DCC_CAR_R_OUT] + c->leave_reason[DCC_CAR_R_WRITE];
    if (dcc_health_step(&health, &in)) dcc_health_written(&health, now, health_write());
}

/* ---- the history of the access units (dcc_video_gop.h) ---- */
#define GOP_FILL_PACKETS 400u            /* the most a gap fill pushes (the carrier takes 1536 and calls a key unit with 640 behind it stale) */
#define GOP_REARM_PACKETS 400u
#define GOP_REARM_LAG_90K 22500u         /* the picture may run at most 250 ms behind after a restart from the history */
#define GOP_REARM_GAP_MS 500u            /* least time between two tries to restart from the history */
#define GOP_STAGE_BYTES (96u * 1024u)
enum { GOPF_EMPTY = DCC_GOP_E_EMPTY, GOPF_BROKEN = DCC_GOP_E_BROKEN, GOPF_SEQUENCE = DCC_GOP_E_SEQUENCE, GOPF_BACKLOG = DCC_GOP_E_BACKLOG,
       GOPF_CARRIER = 5, GOPF_TORN = 6, GOPF_UNAVAILABLE = 7, GOPF_KINDS = 8 };
static const struct dcc_gop *gop_map;
static int gop_map_tried, gop_off_flag;
static uint32_t gop_map_ms, gop_rearm_ms, gop_rearm_valid;
static uint32_t st_gop_map_fail, st_gop_fill_events, st_gop_fill_aus, st_gop_fill_partial, st_gop_rearm_ok, st_gop_rearm_aus, st_gop_rearm_tries, st_gop_lag_max;
static uint32_t st_gop_fill_fail[GOPF_KINDS], st_gop_rearm_fail[GOPF_KINDS];
static struct dcc_gop_view gop_view;
static uint8_t gop_stage[GOP_STAGE_BYTES];

static const struct dcc_gop *gop_get(uint32_t now)
{
    int fd;
    off_t size;
    void *mapping;
    if (gop_off_flag) return NULL;
    if (gop_map) return gop_map;
    if (gop_map_tried && (uint32_t)(now - gop_map_ms) < 1000u) return NULL;
    gop_map_tried = 1;
    gop_map_ms = now;
    fd = open(DCC_GOP_FILE, O_RDONLY);
    if (fd < 0) { ++st_gop_map_fail; return NULL; }
    size = lseek(fd, 0, SEEK_END);
    if (size < (off_t)sizeof(struct dcc_gop)) { close(fd); ++st_gop_map_fail; return NULL; }
    mapping = mmap(NULL, sizeof(struct dcc_gop), PROT_READ, MAP_SHARED, fd, 0);
    close(fd);
    if (mapping == MAP_FAILED) { ++st_gop_map_fail; return NULL; }
    gop_map = (const struct dcc_gop *)mapping;
    return gop_map;
}

/* Pushes the entries of the history that close a gap (rearm = 0: the units from_seq .. to_seq the slot never showed this part) or restart the chain
 * (rearm = 1: the key frame of the history and everything up to to_seq). All or nothing as far as the checks go: the plan is made on a copy of the
 * header, the bytes are copied (and checked for a restart of the history) before the first one is pushed. Returns 1 = pushed; 0 = nothing was pushed,
 * the reason is counted, and the caller does what it did before this existed (ask for a key frame). A push that fails half way is also 0; the carrier then
 * wants a key frame by itself, and the caller says so to the phone side. */
static int test_on;
static int gop_replay(int rearm, uint32_t from_seq, uint32_t to_seq, uint32_t now)
{
    if (test_on) return 0;
    uint32_t *fail = rearm ? st_gop_rearm_fail : st_gop_fill_fail;
    const struct dcc_gop *g;
    struct dcc_gop_plan plan;
    unsigned i, tries;
    int r = 0, why;
    size_t at = 0;
    if (!car_mode || !car.enabled) { ++fail[GOPF_CARRIER]; return 0; }
    g = gop_get(now);
    if (!g) { ++fail[GOPF_UNAVAILABLE]; return 0; }
    for (tries = 0; tries < 3u; ++tries) { r = dcc_gop_snapshot(g, &gop_view); if (r != 0) break; }
    if (r < 0) { ++fail[GOPF_UNAVAILABLE]; return 0; }
    if (r == 0) { ++fail[GOPF_TORN]; return 0; }
    if (rearm) why = dcc_gop_plan_rearm(&gop_view, to_seq, GOP_REARM_PACKETS, GOP_STAGE_BYTES, 0xffffffffu, &plan);
    else why = dcc_gop_plan_gap(&gop_view, from_seq, to_seq, GOP_FILL_PACKETS, GOP_STAGE_BYTES, &plan);
    if (why) { ++fail[why < (int)GOPF_KINDS ? why : GOPF_EMPTY]; return 0; }
    if (rearm) {
        uint32_t lag = dcc_gop_plan_lag(&gop_view, &plan, car.last_pts, car.last_pts_valid);
        if (lag > st_gop_lag_max && lag != 0xffffffffu) st_gop_lag_max = lag;
        if (lag > GOP_REARM_LAG_90K) { ++fail[GOPF_BACKLOG]; return 0; }
    }
    /* the carrier must be able to take it, and a delta may only go into a chain that has its key frame */
    if ((!rearm && car.want_key) || dcc_car_backlog_ring(&car) + plan.packets + 64u > DCC_CAR_QUEUE_MAX) { ++fail[GOPF_CARRIER]; return 0; }
    for (i = 0; i < plan.count; ++i) {
        size_t len = 0;
        if (dcc_gop_copy(g, &gop_view, plan.first + i, gop_stage + at, sizeof(gop_stage) - at, &len) != 1 || len != gop_view.entries[plan.first + i].length) { ++fail[GOPF_TORN]; return 0; }
        at += len;
    }
    at = 0;
    for (i = 0; i < plan.count; ++i) {
        const struct dcc_gop_entry *e = &gop_view.entries[plan.first + i];
        int rc = dcc_car_push_au(&car, gop_stage + at, e->length, ((uint64_t)e->pts_high << 32) | e->pts_low, (e->flags & DCC_VIDEO_FLAG_IDR) != 0, now);
        at += e->length;
        if (rc != 0) {      /* the chain is cut half way: what the carrier has is of no use, the key frame has to come from the phone */
            ++fail[GOPF_CARRIER];
            have_idr = 0;
            raise_need(rc == -2 ? DCC_VIDEO_NEED_OVERFLOW : DCC_VIDEO_NEED_WAIT, now);
            return 0;
        }
    }
    if (rearm) { ++st_gop_rearm_ok; st_gop_rearm_aus += plan.count; }
    else { ++st_gop_fill_events; st_gop_fill_aus += plan.count; if (plan.partial) ++st_gop_fill_partial; }
    return 1;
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
    if (!dcc_debug_on()) { cap_used = 0; return; }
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

/* Worker thread only (second way; the HMI bundle is the first): once the radio has been up long enough, this boot is confirmed in the journal.
 * beta.25: a confirmation that did not work is tried again (at the earliest 10 s after the failed attempt, at most 12 attempts, then one line
 * "boot confirm gave up"); before, the flag was set before the write and a single failed write meant no second attempt for the whole boot.
 * Nothing waits here: the worker's own tick calls this, and an attempt is one read and one write (see dcc_boot.h, dcc_boot_retry_step). A process
 * with nothing to confirm (no journal, a tripped one, a boot that was not allowed) ends after one look. Without a clock nothing is tried (as before). */
static struct dcc_boot_retry boot_retry;   /* zero = still to confirm */
static void boot_service(void)
{
    uint32_t now;
    if (boot_retry.state != DCC_BOOT_RETRY_ACTIVE || !clock_ok) return;
    now = now_ms();
    if (now < DCC_BOOT_STABLE_MS) return;   /* the common case for the first two minutes: one clock reading, nothing else */
    (void)dcc_boot_retry_step(&boot_retry, now, now_ms);
}

/* ---- beta.15: the map stream. Two profiles: W (default, dcc_tsf: factory-like, constant bit rate, paced by the clock of the radio) and
 * U (dcc_ts: the profile of beta.5 to beta.14, written as the access units arrive). The settings file mst2-eu-ts.conf on the card selects the
 * profile and can replace every number of W (dcc_tsconf.h). Without a clock the worker falls back to U (pacing needs a clock). */
#define CONF_PATH_1 "/sdc1/mst2d-carplay-aid/mst2-eu-ts.conf"
#define CONF_PATH_0 "/sdc0/mst2d-carplay-aid/mst2-eu-ts.conf"
#define STALE_MS 2000u
#define WAIT_KEY_MS 5000u   /* a picture that cannot continue without a key frame is not held longer than this: the factory has the map again */
#define STAGE_PERIOD_MS 1000u

enum { STOP_NONE = 0, STOP_SLOT = 1, STOP_INACTIVE = 2, STOP_STALE = 3, STOP_WRITE = 4, STOP_MUX = 5, STOP_KILL = 6, STOP_NOFD = 7, STOP_NOKEY = 8, STOP_CARRIER = 9, STOP_LOST = 10, STOP_KINDS = 11 };
static const char *const stop_text[STOP_KINDS] = {
    "?", "map stream ended, the factory has the map again: the shared slot was reset", "map stream ended, the factory has the map again: the phone stopped the video",
    "map stream ended, the factory has the map again: no new video frame for 2 s", "map stream ended, the factory has the map again: writing to isoTX failed",
    "map stream ended, the factory has the map again: packetizer error", "map stream ended, the factory has the map again: kill switch",
    "map stream ended, the factory has the map again: isoTX closed",
    "map stream ended, the factory has the map again: no key frame came after the request",
    "map stream ended, the factory has the map again: carrier mode was switched off",
    "map stream ended, the factory has the map again: the phone sends no picture and does not answer"
};

static struct dcc_tsf tsf;
static uint8_t block_out[DCC_TSF_MAX_BLOCK_PACKETS * DCC_TSF_PACKET];
static struct dcc_tsf_cfg conf_cfg;
static int use_u;            /* 1: profile U in this session */
static int tsf_on;           /* profile W session running */
static int session_open;     /* (see above) a map stream session of either profile is running */
static int have_idr;
static int need_open;                /* a key frame was asked for (one episode) and none has been taken yet */
static uint32_t need_since_ms;
static uint32_t t_next, last_au_ms;
static struct dcc_ts_mux mux;
static struct ts_block block;

/* counters of the diagnosis (/dev/shmem/mst2-eu-stage-gate.txt) */
static uint32_t st_iso_opens, st_worker_started, st_slot_mapped, st_au, st_au_key, st_au_wait_key, st_au_no_fd, st_sessions, st_blocks_total,
                st_write_fail, st_overflow, st_on, st_off, st_resync, st_conf_state, st_conf_line, st_conf_keys, st_u_blocks, st_last_stop;
static uint32_t st_stops[STOP_KINDS];
/* beta.17: lost access units, key frame requests, the shape of the stream as it arrives (windows of one second) */
static uint32_t st_lost_events, st_lost_publishes, st_need_raised, st_need_reasons, st_need_nochannel, st_ovf_key_fit, st_q_half, st_wait_max_ms;
static uint32_t st_gap_max, st_gap_100, st_gap_250, st_gap_1000, st_last_idr_ms, st_idr_gap_min = 0xffffffffu, st_idr_gap_max, st_idr_gap_last, st_idr_gaps;
static uint32_t st_bytes_kb, st_bytes_rem, st_win_t0, st_win_au, st_win_bytes, st_win_n, st_win_au_sum, st_win_au_min = 0xffffffffu, st_win_au_max;
static uint32_t st_win_kb_sum, st_win_kb_max;
static uint32_t st_first_block_ms;
static int st_first_logged, st_cfg_logged;
/* beta.25: the sign of life of a picture that stands still: the phone side counts its keepalive packets into the upper 16 bits of the slot's flag word; every change of that
 * counter is told to the carrier (dcc_car_note_alive), which then does not read the quiet ring as a vanished source. */
static uint32_t st_ka_seen, ka_last;

static void gate_event(const char *text, int have_number, uint32_t number)
{
    dcc_stage_event("gate", now_ms(), text, have_number, number);
}

static uint32_t st_test_units;
#ifdef DCC_FEED
static struct dcc_phase phase;
static int feed_open, feed_key, feed_way_known, feed_way_last;
static uint32_t feed_conn_seen;
static uint32_t st_feed_au, st_feed_decoded, st_feed_errors, st_feed_waits, st_feed_open_fail, st_feed_hooked;
/* Switches of the feed, files in /dev/shmem (RAM; the menu writes them, docs/SCHALTER.md). First character 0 = off, anything else = on; the limit is a number. */
static int sw_prescale = 1, sw_guard = 1, sw_neon, sw_guard_stands, feed_dead, neon_blocked;
static uint32_t sw_limit, sw_looked_ms, st_feed_faults, st_feed_fault_signal;
/* The decoder as a program of its own (feed/ve_program.c, dcc_decshare.h) (docs/SCHALTER.md). */
static struct dcc_decshare *ext;
static struct dcc_decin *ext_in;
static uint32_t st_fill_events, st_fill_units, st_fill_misses;     /* AID2 build: gaps closed from the last units (dcc_recent.h) */
static int feed_test_on, feed_first_told;
static int sw_extern = 1, ext_running, ext_dead, ext_pid, ext_seen_alive;
static int ext_prio_normal, ext_prio_now;   /* AID2 build, see ext_priority() */
static uint32_t st_ext_prio_changes, st_ext_prio_fail;
static int direct_gave_up, rest_now, map_lost;
/* beta.38: the direct way only for a stream that has the size of the window (dcc_directfit.h): the size the last key unit of this connection named, the
 * connection it belongs to, 1 while this connection goes through the decoder because of it, and how often that happened */
static uint32_t direct_sps_w, direct_sps_h, direct_size_conn, st_direct_misfit;
static int direct_misfit;
static uint32_t st_map_lost;
static uint32_t st_rest_off, st_rest_unseen;
static uint32_t ext_gen, ext_alive_last, ext_stall, ext_need_last, ext_tick_ms, ext_start_ms;
static uint32_t st_ext_starts, st_ext_start_fail, st_ext_deaths, st_ext_faults, st_ext_fault_signal, st_ext_decoded, st_ext_errors, st_ext_lost, st_ext_work_ms;
static uint32_t st_ext_work_max;
#define EXT_NOW(field) (ext ? ext->field : 0u)
#endif
static void stage_flush_gate(uint32_t ms)
{
    static struct dcc_stage_item items[160];
    unsigned n = 0;
#define ITEM(label, val) do { if (n < sizeof(items) / sizeof(items[0])) { items[n].name = (label); items[n].value = (uint32_t)(val); ++n; } } while (0)
    ITEM("iso_opens", st_iso_opens);
    ITEM("iso_fd_known", dcc_video_gate_fd() >= 0);
    ITEM("worker_started", st_worker_started);
    ITEM("slot_mapped", st_slot_mapped);
    ITEM("clock_ok", clock_ok);
    ITEM("profile_u", use_u);
    ITEM("conf_state", st_conf_state);
    ITEM("conf_error_line", st_conf_line);
    ITEM("conf_keys", st_conf_keys);
    ITEM("access_units", st_au);
    ITEM("access_units_key", st_au_key);
    ITEM("access_units_waiting_for_key", st_au_wait_key);
    ITEM("access_units_without_isotx", st_au_no_fd);
    ITEM("sessions", st_sessions);
    ITEM("blocks_written_total", st_blocks_total + (tsf_on ? tsf.stats.blocks : 0u));
    ITEM("u_blocks_written", st_u_blocks);
    ITEM("video_packets", tsf.stats.video_packets);
    ITEM("null_packets", tsf.stats.null_packets);
    ITEM("queue_now", dcc_tsf_queued(&tsf));
    ITEM("queue_max", tsf.stats.max_queue);
    ITEM("largest_au_packets", tsf.stats.max_au_packets);
    ITEM("queue_overflows", st_overflow);
    ITEM("write_failures", st_write_fail);
    ITEM("clock_resyncs", st_resync);
    ITEM("map_ownership_on", st_on);
    ITEM("map_ownership_off", st_off);
    ITEM("map_ownership_now", custom_active);
    ITEM("first_block_ms", st_first_block_ms);
    ITEM("last_stop_reason", st_last_stop);
    ITEM("boot_confirm_tries", boot_retry.tries);   /* beta.25: attempts to confirm this boot in the journal (0 = none yet) */
    ITEM("boot_confirm_state", boot_retry.state);   /* 0 trying, 1 confirmed, 2 nothing to confirm, 3 gave up */
    ITEM("stop_slot_reset", st_stops[STOP_SLOT]);
    ITEM("stop_phone_stopped", st_stops[STOP_INACTIVE]);
    ITEM("stop_no_frames_2s", st_stops[STOP_STALE]);
    ITEM("stop_write_failed", st_stops[STOP_WRITE]);
    ITEM("stop_packetizer", st_stops[STOP_MUX]);
    ITEM("stop_kill_switch", st_stops[STOP_KILL]);
    ITEM("stop_isotx_closed", st_stops[STOP_NOFD]);
    ITEM("stop_no_key_frame", st_stops[STOP_NOKEY]);
    ITEM("test_picture_units", st_test_units);
#ifdef DCC_FEED
    ITEM("feed_hooked", st_feed_hooked); ITEM("feed_install_step", dcc_vefeed_get_stats()->install_step); ITEM("feed_install_errno", dcc_vefeed_get_stats()->install_err);
    ITEM("feed_connections", phase.connections); ITEM("feed_way", feed_way_last); ITEM("feed_access_units", st_feed_au); ITEM("feed_decoded", st_feed_decoded);
    ITEM("feed_decode_errors", st_feed_errors); ITEM("feed_waits_for_key", st_feed_waits); ITEM("feed_decoder_open_fail", st_feed_open_fail);
    ITEM("feed_published", dcc_vefeed_get_stats()->published); ITEM("feed_encode_calls", dcc_vefeed_get_stats()->calls); ITEM("feed_put", dcc_vefeed_get_stats()->put);
    ITEM("feed_pass_off", dcc_vefeed_get_stats()->pass_off); ITEM("feed_pass_no_picture", dcc_vefeed_get_stats()->pass_no_picture);
    ITEM("feed_pass_old", dcc_vefeed_get_stats()->pass_old); ITEM("feed_pass_geometry", dcc_vefeed_get_stats()->pass_geometry);
    ITEM("feed_window_kind", dcc_vefeed_get_stats()->window_kind); ITEM("direct_size_refused", st_direct_misfit); ITEM("direct_size_refused_now", (uint32_t)direct_misfit); ITEM("direct_stream_width", direct_sps_w); ITEM("direct_stream_height", direct_sps_h); ITEM("feed_window_changes", dcc_vefeed_get_stats()->window_changes);
    ITEM("feed_buffer_bytes", dcc_vefeed_get_stats()->first_bytes); ITEM("feed_buffer_stride", dcc_vefeed_get_stats()->first_stride);
    ITEM("feed_prescale", dcc_vefeed_get_stats()->prescale); ITEM("feed_put_fitted", dcc_vefeed_get_stats()->put_fitted);
    ITEM("feed_limit_kbit", dcc_vefeed_get_stats()->limit_kbit); ITEM("feed_held", dcc_vefeed_get_stats()->held);
    ITEM("feed_out_frames", dcc_vefeed_get_stats()->out_frames); ITEM("feed_out_bytes", dcc_vefeed_get_stats()->out_bytes); ITEM("feed_out_max", dcc_vefeed_get_stats()->out_max);
    ITEM("feed_guard", sw_guard_stands); ITEM("feed_neon", dcc_dec_neon()); ITEM("feed_neon_blocked", neon_blocked);
    ITEM("feed_faults", st_feed_faults); ITEM("feed_fault_signal", st_feed_fault_signal); ITEM("feed_dead", feed_dead);
    ITEM("feed_extern", sw_extern); ITEM("feed_ext_running", ext_running); ITEM("feed_ext_dead", ext_dead);
    ITEM("feed_way_now", (uint32_t)feed_way_last); ITEM("feed_ext_prio_now", (uint32_t)ext_prio_now); ITEM("feed_ext_prio_changes", st_ext_prio_changes); ITEM("feed_ext_prio_fail", st_ext_prio_fail);
    ITEM("feed_rest_now", rest_now); ITEM("map_lost_now", map_lost); ITEM("map_lost", st_map_lost); ITEM("feed_rest_off", st_rest_off); ITEM("feed_rest_unseen", st_rest_unseen); ITEM("feed_direct_gave_up", direct_gave_up);
    ITEM("feed_ext_starts", st_ext_starts); ITEM("feed_ext_start_fail", st_ext_start_fail); ITEM("feed_ext_deaths", st_ext_deaths);
    ITEM("feed_ext_faults", st_ext_faults + EXT_NOW(faults)); ITEM("feed_ext_fault_signal", EXT_NOW(faults) ? EXT_NOW(fault_signal) : st_ext_fault_signal);
    ITEM("feed_ext_decoded", st_ext_decoded + EXT_NOW(decoded)); ITEM("feed_ext_errors", st_ext_errors + EXT_NOW(errors)); ITEM("feed_ext_lost", st_ext_lost + EXT_NOW(lost));
    ITEM("feed_ext_neon", EXT_NOW(neon)); ITEM("feed_ext_work_ms_sum", st_ext_work_ms + EXT_NOW(work_ms_sum));
    ITEM("feed_ext_work_ms_max", st_ext_work_max > EXT_NOW(work_ms_max) ? st_ext_work_max : EXT_NOW(work_ms_max));
    ITEM("feed_put_extern", dcc_vefeed_get_stats()->put_extern); ITEM("feed_gap_count", dcc_vefeed_get_stats()->gap_count); ITEM("feed_gap_sum_ms", dcc_vefeed_get_stats()->gap_sum);
    ITEM("feed_gap_max_ms", dcc_vefeed_get_stats()->gap_max); ITEM("feed_gaps_over_200ms", dcc_vefeed_get_stats()->gap_over_200);
    ITEM("feed_delay_count", dcc_vefeed_get_stats()->delay_count); ITEM("feed_delay_sum_ms", dcc_vefeed_get_stats()->delay_sum); ITEM("feed_delay_max_ms", dcc_vefeed_get_stats()->delay_max);
    ITEM("feed_test_picture_now", feed_test_on); ITEM("feed_put_test", dcc_vefeed_get_stats()->put_test);
    ITEM("feed_fill_events", st_fill_events); ITEM("feed_fill_units", st_fill_units); ITEM("feed_fill_misses", st_fill_misses);
#endif
    ITEM("stop_carrier_off", st_stops[STOP_CARRIER]);
    ITEM("carrier_enabled", car.enabled);
    ITEM("carrier_session_now", car_mode);
    ITEM("carrier_sessions", st_car_sessions);
    ITEM("carrier_state", car.state);
    ITEM("carrier_takeovers", car.stats.takeovers);
    ITEM("carrier_returns", car.stats.returns);
    ITEM("carrier_hard_exits", car.stats.hard_exits);
    ITEM("slot_has_way_back", slot_w != NULL);
    ITEM("slot_loss_events", st_lost_events);
    ITEM("slot_publishes_lost", st_lost_publishes);
    ITEM("key_requests_raised", st_need_raised);
    ITEM("key_request_reasons", st_need_reasons);
    ITEM("key_request_no_channel", st_need_nochannel);
    ITEM("key_request_open_now", need_open);
    ITEM("key_wait_max_ms", st_wait_max_ms);
    ITEM("overflow_key_fitted", st_ovf_key_fit);
    ITEM("queue_over_half", st_q_half);
    ITEM("au_gap_max_ms", st_gap_max);
    ITEM("au_gaps_over_100ms", st_gap_100);
    ITEM("au_gaps_over_250ms", st_gap_250);
    ITEM("au_gaps_over_1000ms", st_gap_1000);
    ITEM("idr_count_gaps", st_idr_gaps);
    ITEM("idr_gap_min_ms", st_idr_gap_min == 0xffffffffu ? 0u : st_idr_gap_min);
    ITEM("idr_gap_max_ms", st_idr_gap_max);
    ITEM("idr_gap_last_ms", st_idr_gap_last);
    ITEM("bytes_in_kb", st_bytes_kb);
    ITEM("windows_1s", st_win_n);
    ITEM("window_au_sum", st_win_au_sum);
    ITEM("window_au_min", st_win_au_min == 0xffffffffu ? 0u : st_win_au_min);
    ITEM("window_au_max", st_win_au_max);
    ITEM("window_kb_sum", st_win_kb_sum);
    ITEM("window_kb_max", st_win_kb_max);
#undef ITEM
    dcc_stage_write("gate", ms, items, n);
}

/* The state file of the carrier (/dev/shmem/mst2-eu-carrier.state, copied to the card with the other mst2-eu-* files): every counter of the
 * carrier, the state, and the diagnosis of the car test (PCR gap, PTS minus PCR, pictures per 10 s, key frame gap, largest picture). */
static void raise_need(uint32_t reason, uint32_t now);

static void car_state_flush(uint32_t ms)
{
    static struct dcc_stage_item it[256];
    static const char *const leave_name[DCC_CAR_R_KINDS] = { "leave_none", "leave_backlog", "leave_dropped", "leave_profile", "leave_stop", "leave_gap", "leave_idle",
        "leave_controller", "leave_sync", "leave_write", "leave_pmt", "leave_disabled", "leave_ring", "leave_out", "leave_pes", "leave_return" };
    const struct dcc_car_stats *c = &car.stats;
    unsigned n = 0, i;
#define CI(label, val) do { if (n < sizeof(it) / sizeof(it[0])) { it[n].name = (label); it[n].value = (uint32_t)(val); ++n; } } while (0)
    if (!car.enabled && !c->packets_in && !st_car_sessions) return;
    CI("enabled", car.enabled); CI("engaged", car.engaged); CI("state", car.state); CI("last_reason", car.last_reason); CI("arm_why", car.arm_why);
    CI("session_now", car_mode); CI("sessions", st_car_sessions); CI("switch_edges", st_car_switch_edges); CI("key_restarts", st_car_key_restarts);
    CI("pat_known", car.pat_known); CI("video_pid_known", car.vpid_known); CI("pmt_pid", car.pmt_pid); CI("video_pid", car.video_pid); CI("pcr_pid", car.pcr_pid);
    CI("pmt_generation", car.pmt_gen); CI("cc_delta", car.cc_delta); CI("ring_backlog_packets", dcc_car_backlog_ring(&car)); CI("out_backlog_packets", dcc_car_backlog_out(&car));
    CI("ring_dropped_units", car.dropped); CI("stale_key_frames", car.stats.stale_keys);
    CI("write_calls", st_car_write_calls); CI("writev_calls", st_car_writev_calls); CI("calls_observed", c->calls_observed); CI("calls_fed", c->calls_fed);
    CI("calls_passed_busy", st_car_lost_calls);
    CI("bytes_in", c->bytes_in); CI("packets_in", c->packets_in); CI("packets_out", c->packets_out);
    CI("sync_losses", c->sync_losses); CI("garbage_bytes", c->garbage_bytes); CI("resyncs", c->resyncs);
    CI("pat_seen", c->pat_seen); CI("pmt_seen", c->pmt_seen); CI("pmt_crc_bad", c->pmt_crc_bad); CI("pmt_patched", c->pmt_patched);
    CI("pmt_without_descriptor", c->pmt_nodesc); CI("pmt_changed", c->pmt_changed); CI("pmt_multi_section", c->pmt_multi);
    CI("pcr_seen", c->pcr_seen); CI("pcr_on_video_pid", c->pcr_on_video);
    CI("engages", c->engages); CI("takeovers", c->takeovers); CI("retakes", c->retakes); CI("returns", c->returns); CI("returns_without_idr", c->returns_no_idr);
    CI("idr_seen_while_held", c->idr_seen_hold); CI("leaves", c->leaves); CI("extra_made", c->extra_made); CI("hard_exits", c->hard_exits); CI("gaps", c->gaps);
    for (i = 1; i < DCC_CAR_R_KINDS; ++i) CI(leave_name[i], c->leave_reason[i]);
    CI("slots_video", c->slots_video); CI("slots_null", c->slots_null); CI("null_made", c->null_made);
    CI("units_out", c->units_out); CI("key_units_out", c->key_units_out); CI("pes_rewritten", c->pes_rewritten); CI("pes_failed", c->pes_failed);
    CI("cc_errors_out", c->cc_errors_out); CI("out_partial_writes", c->out_partial); CI("out_overflow", c->out_overflow); CI("sink_errors", c->sink_errors);
    CI("out_backlog_max", c->out_backlog_max);
    CI("arm_fail_pmt", c->arm_fail_pmt); CI("arm_fail_controller", c->arm_fail_ctrl); CI("arm_fail_source", c->arm_fail_src); CI("arm_fail_key", c->arm_fail_key);
    CI("arm_fail_block", c->arm_fail_block); CI("ring_errors", c->ring_errors); CI("skipped_units", c->skipped_units); CI("ring_flushes", c->ring_flushes);
    CI("au_in", c->au_in); CI("au_key", c->au_key); CI("au_waiting_for_key", c->au_waiting); CI("au_refused_full", c->au_refused_full);
    CI("au_refused_big", c->au_refused_big); CI("au_invalid", c->au_invalid); CI("sps_found", c->sps_found); CI("sps_missing", c->sps_missing);
    CI("config_generation", c->cfg_gen); CI("largest_picture_packets", c->au_pk_max); CI("picture_kb_in", c->au_bytes_kb);
    CI("pcr_gap_ms_last", c->pcr_gap_ms_last); CI("pcr_gap_ms_max", c->pcr_gap_ms_max); CI("pictures_per_10s", c->pictures_10s);
    CI("idr_gap_ms_last", c->idr_gap_ms_last); CI("idr_gap_ms_max", c->idr_gap_ms_max);
    CI("pts_minus_pcr_valid", c->pts_diag_valid);
    CI("pts_minus_pcr_ms_abs", c->pts_minus_pcr_ms < 0 ? -c->pts_minus_pcr_ms : c->pts_minus_pcr_ms); CI("pts_minus_pcr_ms_negative", c->pts_minus_pcr_ms < 0);
    CI("pts_minus_pcr_min_abs", c->pts_minus_pcr_min < 0 ? -c->pts_minus_pcr_min : c->pts_minus_pcr_min); CI("pts_minus_pcr_min_negative", c->pts_minus_pcr_min < 0);
    CI("pts_minus_pcr_max_abs", c->pts_minus_pcr_max < 0 ? -c->pts_minus_pcr_max : c->pts_minus_pcr_max); CI("pts_minus_pcr_max_negative", c->pts_minus_pcr_max < 0);
    /* beta.25: what the PMT was patched to (profile, constraint flags, level of the phone picture) and the picture size the SPS names (after cropping); only counters */
    CI("patch_profile_idc", car.patch_profile); CI("patch_compat", car.patch_compat); CI("patch_level", car.patch_level);
    CI("sps_width", c->sps_width); CI("sps_height", c->sps_height); CI("sps_unreadable", c->sps_unreadable);
    /* beta.25: signs of life of a standing picture (keepalive counter changes seen in the slot, told to the carrier) and time stamp offsets raised at a new TAKEOVER */
    CI("keepalive_bits_seen", st_ka_seen); CI("alive_notes", c->alive_notes); CI("pts_bumps", c->pts_bumps);
    /* beta.26: ring jumps to the newest key unit, PMTs that needed no patch, profile index changes, what the SPS says about reference pictures and cropping, time stamp minus the factory's */
    CI("ring_jumps", c->ring_jumps); CI("pmt_unchanged", c->pmt_same); CI("profile_switches", c->profile_switches); CI("profile_same_values", c->profile_same_triple);
    CI("sps_num_ref_frames", c->sps_num_ref); CI("sps_crop_left", c->sps_crop[0]); CI("sps_crop_right", c->sps_crop[1]); CI("sps_crop_top", c->sps_crop[2]); CI("sps_crop_bottom", c->sps_crop[3]);
    CI("pts_minus_factory_valid", c->pts_fdiag_valid);
    CI("pts_minus_factory_ms_abs", c->pts_minus_fpts_ms < 0 ? -c->pts_minus_fpts_ms : c->pts_minus_fpts_ms); CI("pts_minus_factory_ms_negative", c->pts_minus_fpts_ms < 0);
    CI("pts_minus_factory_min_abs", c->pts_minus_fpts_min < 0 ? -c->pts_minus_fpts_min : c->pts_minus_fpts_min); CI("pts_minus_factory_min_negative", c->pts_minus_fpts_min < 0);
    CI("pts_minus_factory_max_abs", c->pts_minus_fpts_max < 0 ? -c->pts_minus_fpts_max : c->pts_minus_fpts_max); CI("pts_minus_factory_max_negative", c->pts_minus_fpts_max < 0);
    /* beta.26: the phone picture at the LAST start of TAKEOVER (profile / constraint flags / level, size, reference pictures, cropping, time stamp minus PCR, backlog behind the key unit) */
    {   struct dcc_car_take tk = car.take;
        CI("take_count", tk.gen); CI("take_profile_idc", tk.profile); CI("take_compat", tk.compat); CI("take_level", tk.level); CI("take_width", tk.width); CI("take_height", tk.height);
        CI("take_num_ref_frames", tk.num_ref); CI("take_crop_left", tk.crop[0]); CI("take_crop_right", tk.crop[1]); CI("take_crop_top", tk.crop[2]); CI("take_crop_bottom", tk.crop[3]);
        CI("take_pcr_known", tk.pcr_known); CI("take_pts_minus_pcr_ms_abs", tk.pts_minus_pcr_ms < 0 ? -tk.pts_minus_pcr_ms : tk.pts_minus_pcr_ms); CI("take_pts_minus_pcr_ms_negative", tk.pts_minus_pcr_ms < 0);
        CI("take_behind_packets", tk.behind_pk); CI("take_pts_bump_90k", tk.bump_90k);
    }
    /* beta.25: the sync request of the HMI, the output health for the HMI, the history of the access units */
    CI("sync_req_seen", syncreq.seen); CI("sync_req_value", syncreq.value); CI("sync_req_acted", syncreq.acted); CI("sync_req_sent", st_sync_sent);
    CI("sync_req_idle", st_sync_idle); CI("sync_req_held", syncreq.held); CI("sync_req_bad", syncreq.bad); CI("sync_req_missing", syncreq.missing);
    CI("health_sat_now", health.sat); CI("health_sat_edges", health.sat_edges); CI("health_hard_events", health.events); CI("health_backlog_last", health.backlog);
    CI("health_writes", health.writes); CI("health_write_errors", health.write_errors);
    CI("gop_mapped", gop_map != NULL); CI("gop_map_fail", st_gop_map_fail); CI("gop_off", gop_off_flag);
    CI("gop_fill_events", st_gop_fill_events); CI("gop_fill_aus", st_gop_fill_aus); CI("gop_fill_partial", st_gop_fill_partial);
    CI("gop_fill_fail_empty", st_gop_fill_fail[GOPF_EMPTY]); CI("gop_fill_fail_dropped", st_gop_fill_fail[GOPF_BROKEN]); CI("gop_fill_fail_sequence", st_gop_fill_fail[GOPF_SEQUENCE]);
    CI("gop_fill_fail_backlog", st_gop_fill_fail[GOPF_BACKLOG]); CI("gop_fill_fail_carrier", st_gop_fill_fail[GOPF_CARRIER]); CI("gop_fill_fail_torn", st_gop_fill_fail[GOPF_TORN]);
    CI("gop_fill_fail_unavailable", st_gop_fill_fail[GOPF_UNAVAILABLE]);
    CI("gop_rearm_tries", st_gop_rearm_tries); CI("gop_rearm_ok", st_gop_rearm_ok); CI("gop_rearm_aus", st_gop_rearm_aus); CI("gop_rearm_lag_max_90k", st_gop_lag_max);
    CI("gop_rearm_fail_empty", st_gop_rearm_fail[GOPF_EMPTY]); CI("gop_rearm_fail_dropped", st_gop_rearm_fail[GOPF_BROKEN]); CI("gop_rearm_fail_sequence", st_gop_rearm_fail[GOPF_SEQUENCE]);
    CI("gop_rearm_fail_backlog", st_gop_rearm_fail[GOPF_BACKLOG]); CI("gop_rearm_fail_carrier", st_gop_rearm_fail[GOPF_CARRIER]); CI("gop_rearm_fail_torn", st_gop_rearm_fail[GOPF_TORN]);
    CI("gop_rearm_fail_unavailable", st_gop_rearm_fail[GOPF_UNAVAILABLE]);
#undef CI
    dcc_stage_write_to(CAR_STATE_FILE, "carrier", ms, it, n);
}

static const char *const car_state_name[5] = { "PASS", "ARMED", "TAKEOVER", "HOLD_PHONE", "RETURN_HOLD" };
static const char *const car_reason_name[DCC_CAR_R_KINDS] = { "none", "output backlog", "ring dropped a unit", "profile change", "source stopped", "factory write gap",
    "ring idle", "controller gone", "packet sync lost", "device write failed", "PMT changed", "switched off", "ring damaged", "output queue overflow",
    "PES header missing", "return to the factory" };

static void car_log_transition(const struct dcc_car_trans *t)
{
    char text[128];
    unsigned n = 0;
    if (car_events_logged >= CAR_EVENTS_MAX) return;
    ++car_events_logged;
    n = dcc_stage_text(text, sizeof(text), n, "carrier: ");
    n = dcc_stage_text(text, sizeof(text), n, t->from < 5u ? car_state_name[t->from] : "?");
    n = dcc_stage_text(text, sizeof(text), n, " to ");
    n = dcc_stage_text(text, sizeof(text), n, t->to < 5u ? car_state_name[t->to] : "?");
    n = dcc_stage_text(text, sizeof(text), n, ", reason: ");
    n = dcc_stage_text(text, sizeof(text), n, t->reason < DCC_CAR_R_KINDS ? car_reason_name[t->reason] : "?");
    text[n] = 0;
    dcc_stage_event("gate", t->ms, text, 0, 0);
}

/* beta.26 (diagnosis): one line for a start of TAKEOVER that says what the phone picture looks like and how late it starts (the first twelve starts) */
#define CAR_TAKE_EVENTS_MAX 12u
static unsigned take_text_signed(char *out, unsigned cap, unsigned n, int32_t v)
{
    if (v < 0) { n = dcc_stage_text(out, cap, n, "-"); return dcc_stage_number(out, cap, n, (uint32_t)(-v)); }
    return dcc_stage_number(out, cap, n, (uint32_t)v);
}

static void car_log_take(uint32_t now)
{
    struct dcc_car_take t;
    char text[200];
    unsigned n = 0;
    uint32_t g1 = *(const volatile uint32_t *)&car.take.gen, g2;
    if (g1 == car_take_seen) return;
    t = car.take;
    g2 = *(const volatile uint32_t *)&car.take.gen;
    if (g1 != g2 || t.gen != g1) return;      /* a start was written while it was read: the next turn */
    car_take_seen = g1;
    if (car_take_logged >= CAR_TAKE_EVENTS_MAX) return;
    ++car_take_logged;
    n = dcc_stage_text(text, sizeof(text), n, "carrier: phone picture starts, profile ");
    n = dcc_stage_number(text, sizeof(text), n, t.profile);
    n = dcc_stage_text(text, sizeof(text), n, " constraints ");
    n = dcc_stage_number(text, sizeof(text), n, t.compat);
    n = dcc_stage_text(text, sizeof(text), n, " level ");
    n = dcc_stage_number(text, sizeof(text), n, t.level);
    n = dcc_stage_text(text, sizeof(text), n, ", size ");
    n = dcc_stage_number(text, sizeof(text), n, t.width);
    n = dcc_stage_text(text, sizeof(text), n, "x");
    n = dcc_stage_number(text, sizeof(text), n, t.height);
    n = dcc_stage_text(text, sizeof(text), n, ", reference pictures ");
    n = dcc_stage_number(text, sizeof(text), n, t.num_ref);
    n = dcc_stage_text(text, sizeof(text), n, ", crop l/r/t/b ");
    n = dcc_stage_number(text, sizeof(text), n, t.crop[0]);
    n = dcc_stage_text(text, sizeof(text), n, "/");
    n = dcc_stage_number(text, sizeof(text), n, t.crop[1]);
    n = dcc_stage_text(text, sizeof(text), n, "/");
    n = dcc_stage_number(text, sizeof(text), n, t.crop[2]);
    n = dcc_stage_text(text, sizeof(text), n, "/");
    n = dcc_stage_number(text, sizeof(text), n, t.crop[3]);
    n = dcc_stage_text(text, sizeof(text), n, ", PTS minus PCR ms ");
    if (t.pcr_known) n = take_text_signed(text, sizeof(text), n, t.pts_minus_pcr_ms); else n = dcc_stage_text(text, sizeof(text), n, "?");
    n = dcc_stage_text(text, sizeof(text), n, ", packets behind the key unit ");
    n = dcc_stage_number(text, sizeof(text), n, t.behind_pk);
    n = dcc_stage_text(text, sizeof(text), n, ", PTS bump ");
    n = dcc_stage_number(text, sizeof(text), n, t.bump_90k);
    text[n] = 0;
    dcc_stage_event("gate", now, text, 0, 0);
}

/* The state changes of the write path (recorded by the carrier in a small ring) go to the event log. */
static void car_poll(uint32_t now)
{
    uint32_t head = car.trans_head, req = car.key_req;
    if (head - car_trans_seen > DCC_CAR_TRANS) car_trans_seen = head - DCC_CAR_TRANS;
    while (car_trans_seen != head) {
        struct dcc_car_trans t = car.trans[car_trans_seen & (DCC_CAR_TRANS - 1u)];
        ++car_trans_seen;
        car_log_transition(&t);
    }
    car_log_take(now);
    /* The carrier emptied the ring while the phone is still there (after a leave, an error, or a key frame that waited too long): the chain of
     * pictures is cut, so the next picture has to be a key frame; the phone side is asked for one. */
    if (req != car_key_req_seen) {
        car_key_req_seen = req;
        if (car_mode && session_open) {
            car.want_key = 1;
            have_idr = 0;
            ++st_car_key_restarts;
            raise_need(DCC_VIDEO_NEED_WAIT, now);
        }
    }
}

/* Every turn of the worker: heartbeat of the controller, the switch every 500 ms, the state changes. */
static void car_service(uint32_t now)
{
    if (!clock_ok) return;
    if (car.enabled) dcc_car_heartbeat(&car, now);
    if ((uint32_t)(now - car_last_check) >= 500u) { car_last_check = now; car_update_enable(1); gop_off_flag = dcc_guard_exists(DCC_GOP_OFF_FILE); }
    car_poll(now);
    sync_service(now);       /* beta.25: the HMI's request for a fresh picture (every 100 ms while a picture runs) */
    health_service(now);     /* beta.25: the verdict "saturated or not" for the HMI */
}

/* Hands the map back to the factory path and forgets the session. Only a session that had begun is counted and logged (a reset slot or a
 * stop marker before any video is normal and says nothing); the kill switch is always logged once. */
static void custom_stop(unsigned why)
{
    int was = custom_active || session_open;
    if (custom_active) ++st_off;
    if (why < STOP_KINDS && (was || why == STOP_KILL)) gate_event(stop_text[why], 0, 0);
    custom_active = 0;
    if (car_mode) { dcc_car_session_end(&car); car_mode = 0; }   /* the picture is finished on a ring boundary, held, and given back at a factory key frame */
    if (why == STOP_KILL) dcc_car_set_enabled(&car, 0);
    have_idr = 0;
    need_open = 0;
    st_win_t0 = 0;
    st_last_idr_ms = 0;
    if (tsf_on) st_blocks_total += tsf.stats.blocks;
    tsf_on = 0;
    session_open = 0;
    block.used = 0;
    dcc_ts_init(&mux);
    dcc_tsf_flush(&tsf);
    if (was || why == STOP_KILL) {
        st_last_stop = why;
        if (why < STOP_KINDS) ++st_stops[why];
    }
}

/* Reads the settings file of the card, if there is one. conf_cfg gets the defaults, then the file's values when the whole file is valid. */
static int conf_read(char *text, size_t capacity)
{
    static const char *const paths[2] = { CONF_PATH_1, CONF_PATH_0 };
    int i;
    for (i = 0; i < 2; ++i) {
        int fd = open(paths[i], O_RDONLY);
        ssize_t n;
        if (fd < 0) continue;
        n = read(fd, text, capacity);
        close(fd);
        if (n >= 0) return (int)n;
    }
    return -1;
}

static void conf_load(void)
{
    static char text[DCC_TSCONF_MAX_BYTES + 8];
    struct dcc_tsconf_result r;
    int n;
    dcc_tsf_default_cfg(&conf_cfg);
    use_u = !clock_ok;
    st_conf_state = 0; st_conf_line = 0; st_conf_keys = 0;
    n = conf_read(text, sizeof(text));
    if (n < 0) {
        if (!clock_ok) gate_event("no clock on this radio: profile U (unpaced)", 0, 0);
        return;
    }
    dcc_tsconf_parse(text, (size_t)n, &conf_cfg, &r);
    if (r.status != DCC_TSCONF_OK) {
        dcc_tsf_default_cfg(&conf_cfg);
        st_conf_state = 100u + (uint32_t)r.status; st_conf_line = r.error_line;
        gate_event("settings file mst2-eu-ts.conf REFUSED (defaults used), status", 1, (uint32_t)r.status);
        if (r.error_line) gate_event("settings file: first error in line", 1, r.error_line);
        return;
    }
    st_conf_state = 1; st_conf_keys = r.keys;
    gate_event(r.profile_u ? "settings file mst2-eu-ts.conf applied: profile U, keys" : "settings file mst2-eu-ts.conf applied: profile W, keys", 1, r.keys);
    if (r.unknown) gate_event("settings file: unknown keys ignored", 1, r.unknown);
    if (r.profile_u) use_u = 1;
    if (!clock_ok) use_u = 1;
}

/* profile_idc, constraint flags and level_idc of the first SPS in a key frame (00 00 00 01 67 pp cc ll): for the descriptor of the PMT */
static void sps_values(const uint8_t *au, size_t n, struct dcc_tsf_cfg *cfg)
{
    size_t i, limit = n < 64u ? n : 64u;
    for (i = 0; i + 7u <= limit; ++i)
        if (au[i] == 0 && au[i + 1] == 0 && au[i + 2] == 1 && (au[i + 3] & 0x1fu) == 7u) {
            cfg->avc_profile = au[i + 4]; cfg->avc_compat = au[i + 5]; cfg->avc_level = au[i + 6];
            return;
        }
}

/* Test picture: with the file mst2-eu-testbild on the card (or in /dev/shmem) every picture of the phone is replaced by the fixed one of dcc_testpic.h, in the format
 * of the factory map. The phone still decides when a picture runs; every 4th of its units becomes one test unit (about the factory's rate). Looked at only while no
 * session runs, at most once a second. It separates "the way to the cluster does not work" from "the cluster does not show the phone's format". */
static uint32_t test_n, test_seen, test_looked_ms;

static void test_look(uint32_t now)
{
    static const char *const paths[3] = { "/dev/shmem/mst2-eu-testbild", "/sdc1/mst2d-carplay-aid/mst2-eu-testbild", "/sdc0/mst2d-carplay-aid/mst2-eu-testbild" };
    int i, was = test_on;
    if (test_looked_ms && (uint32_t)(now - test_looked_ms) < 1000u) return;
    test_looked_ms = now ? now : 1u;
    test_on = 0;
    for (i = 0; i < 3 && !test_on; ++i) {
        int fd = open(paths[i], O_RDONLY);
        if (fd >= 0) { close(fd); test_on = 1; }
    }
    if (test_on != was) gate_event("test picture instead of the phone picture (1 = on)", 1, (uint32_t)test_on);
    if (!session_open) { test_n = 0; test_seen = 0; }
}

static void session_start(const uint8_t *au, size_t n, uint32_t ms)
{
    struct dcc_tsf_cfg cfg;
    session_open = 1;
    ++st_sessions;
    if (car.enabled) {      /* the default: the factory stream carries the picture; nothing of the own stream is built */
        car_mode = 1;
        ++st_car_sessions;
        dcc_car_session_begin(&car, ms);
        gate_event("map stream session: carrier (the factory stream carries the picture)", 0, 0);
        return;
    }
    conf_load();
    if (use_u) { dcc_ts_init(&mux); block.used = 0; gate_event("map stream session: profile U (earlier profile, as the access units arrive)", 0, 0); return; }
    cfg = conf_cfg;
    sps_values(au, n, &cfg);
    if (dcc_tsf_start(&tsf, &cfg)) { gate_event("map stream: settings refused by the profile check, profile U used", 0, 0); use_u = 1; dcc_ts_init(&mux); block.used = 0; return; }
    tsf_on = 1;
    t_next = ms;
    gate_event("map stream session: profile W (factory-like, paced)", 0, 0);
    if (!st_cfg_logged) {   /* the numbers once: later sessions would only fill the event log */
        st_cfg_logged = 1;
        gate_event("map stream: PMT PID", 1, cfg.pmt_pid);
        gate_event("map stream: PCR PID", 1, cfg.pcr_pid);
        gate_event("map stream: video PID", 1, cfg.video_pid);
        gate_event("map stream: packets per block", 1, cfg.block_packets);
        gate_event("map stream: block interval ms", 1, cfg.block_ms);
        gate_event("map stream: lead ms", 1, cfg.lead_90k / 90u);
        gate_event(cfg.have_tables ? "map stream: PAT/PMT taken over from the settings file" : "map stream: PAT/PMT generated", 0, 0);
    }
}

/* Profile W: builds and writes every block that is due. */
static void pace(uint32_t now)
{
    unsigned emitted = 0;
    int fd = dcc_video_gate_fd();
    if (fd < 0) { custom_stop(STOP_NOFD); return; }
    while ((int32_t)(now - t_next) >= 0 && emitted < 4u) {
        unsigned bytes = (unsigned)tsf.cfg.block_packets * DCC_TSF_PACKET;
        (void)dcc_tsf_next_block(&tsf, block_out);
        if (!real_write || real_write(fd, block_out, bytes) != (ssize_t)bytes) { ++st_write_fail; custom_stop(STOP_WRITE); return; }
        if (!custom_active) {
            custom_active = 1;
            ++st_on;
            st_first_block_ms = now;
            gate_event("first block written: map ownership taken from the factory", 0, 0);
            if (!st_first_logged) {
                st_first_logged = 1;
                dcc_stage_event_hex("gate", now, "own first block, packet 0 (PCR)", block_out, 16, 16);
                dcc_stage_event_hex("gate", now, "own first block, packet 1 (PAT)", block_out + DCC_TSF_PACKET, 24, 24);
                dcc_stage_event_hex("gate", now, "own first block, packet 2 (PMT)", block_out + 2u * DCC_TSF_PACKET, 40, 40);
            }
        }
        t_next += tsf.cfg.block_ms;
        ++emitted;
    }
    if ((int32_t)(now - t_next) > 100) { ++st_resync; t_next = now; }
}

/* Asks the phone side for a key frame (through the shared slot) and starts an episode that lasts until a key frame has been taken: one request
 * per episode, not per frame; the controller of the phone side repeats the command with growing gaps for as long as the episode lasts. */
static void raise_need(uint32_t reason, uint32_t now);
#ifdef DCC_FEED
/* ---- the phone picture through the factory encoder (src/ve_feed.c). dcc_phase.h counts the phone connections; the way no longer follows that
 * number (the test sequence of beta.34 is gone): factory encoder, or the stream carried as it is when the menu switch "direct" is on ---- */

static int switch_file(const char *path, int fallback, uint32_t *number)
{
    char text[12];
    int fd = open(path, O_RDONLY), n, i;
    uint32_t value = 0;
    if (fd < 0) return fallback;
    n = (int)read(fd, text, sizeof text - 1u);
    close(fd);
    if (n <= 0) return fallback;
    for (i = 0; i < n && text[i] >= '0' && text[i] <= '9'; ++i) value = value * 10u + (uint32_t)(text[i] - '0');
    if (number) *number = i ? value : 0u;
    return text[0] != '0';
}

/* AID2 build: the phone's stream goes to the cluster as it is, without decoding and coding again (the carrier). Asked for with a RAM file, looked at once a second;
 * after a restart of the radio the file is gone and the way through the encoder is back. */
#define DIRECT_FILE "/dev/shmem/mst2-eu-feat-direct"
static int direct_wanted(uint32_t now)
{
    static uint32_t looked, since, leaves;
    static int wanted;
    if (looked && (uint32_t)(now - looked) < 1000u) return wanted;
    looked = now ? now : 1u;
    if (!switch_file(DIRECT_FILE, 0, NULL)) { wanted = 0; direct_gave_up = 0; since = 0; return 0; }
    if (direct_gave_up) return wanted;
    if (!since || (uint32_t)(now - since) > 60000u) { since = looked; leaves = car.stats.leaves; }
    else if (car.stats.leaves - leaves >= 6u) {      /* the picture comes and goes: the decoder is the better way; the switch off and on tries again */
        direct_gave_up = 1; wanted = 0;
        gate_event("direct way: six breaks within a minute, back to the decoder (breaks so far)", 1, car.stats.leaves);
        return 0;
    }
    wanted = 1;
    return wanted;
}

/* AID2 build: why nothing has to be decoded now. 1 = the owner switched the cluster off (the phone goes on sending until the next connection), 2 = the cluster does not show the map
 * (the factory codes no picture for it), 0 = the picture is wanted. */
#define CLUSTER_FILE "/dev/shmem/mst2-eu-carplay.cluster"
#define UNSEEN_MS 4000u
/* AID2 build: 1 = the phone neither sends the map nor answers (dcc_silence.h, written by the phone side): what stands in the cluster is old. */
static void lost_look(uint32_t now)
{
    static uint32_t looked;
    int lost;
    if (looked && (uint32_t)(now - looked) < 500u) return;
    looked = now ? now : 1u;
    lost = switch_file(DCC_SILENCE_FILE, 0, NULL);
    if (lost && !map_lost) { ++st_map_lost; custom_stop(STOP_LOST); }
    map_lost = lost;
}
static int rest_wanted(uint32_t now)
{
    static uint32_t looked, calls_seen, calls_ms;
    static int off;
    uint32_t calls;
    if (!now) return 0;
    if (!looked || (uint32_t)(now - looked) >= 500u) {
        char t[8];
        int fd = open(CLUSTER_FILE, O_RDONLY), n = 0;
        looked = now;
        if (fd >= 0) { n = (int)read(fd, t, sizeof t); close(fd); }
        off = n >= 3 && dcc_mapurl_cluster_off(t, (unsigned)n);
    }
    if (off) return 1;
    calls = dcc_vefeed_get_stats()->calls;
    if (calls != calls_seen || !calls_ms) { calls_seen = calls; calls_ms = now; }
    return st_feed_hooked && calls && (uint32_t)(now - calls_ms) > UNSEEN_MS ? 2 : 0;
}

/* ---- the decoder as a program of its own ---- */
#define DECODER_PROGRAM "/extbin/apps/mst2-eu-carplay-maps/mst2-eu-decoder"
#define P_NOWAITO 3          /* QNX 6.5 <process.h>: start and do not wait, no exit status kept */
int spawnle(int, const char *, const char *, ...);
char *getenv(const char *);
int getprio(int);
int setprio(int, int);

/* AID2 build: the decoder runs one priority below CarPlay and the rest of the radio, so the phone's screen comes first; when units pile up it gets the normal
 * priority back until it has caught up. Decided here, with every unit: a program that gets no time could not raise itself. */


static void ext_priority(uint32_t waiting)
{
    int want;
    if (ext_pid <= 0) return;
    if (!ext_prio_normal) ext_prio_normal = getprio(0);
    if (ext_prio_normal < 3) return;
    want = waiting >= 2u ? ext_prio_normal : ext_prio_normal - 1;
    if (want == ext_prio_now) return;
    if (setprio(ext_pid, want) == -1) { ++st_ext_prio_fail; ext_prio_now = 0; return; }
    ext_prio_now = want; ++st_ext_prio_changes;
}

static void *ext_object(const char *path, size_t size)
{
    int fd = open(path, O_RDWR | O_CREAT, 0666);
    void *p;
    if (fd < 0) return NULL;
    if (ftruncate(fd, (off_t)size) != 0) { close(fd); return NULL; }
    p = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    return p == MAP_FAILED ? NULL : p;
}

/* The program is gone or the switch went off: what it counted is kept, the pictures come from this process again (or from the next program). */
static void ext_leave(void)
{
    dcc_vefeed_share(NULL);
    if (ext) {
        ext->quit = 1;
        st_ext_faults += ext->faults; if (ext->faults) st_ext_fault_signal = ext->fault_signal;
        st_ext_decoded += ext->decoded; st_ext_errors += ext->errors; st_ext_lost += ext->lost; st_ext_work_ms += ext->work_ms_sum;
        if (ext->work_ms_max > st_ext_work_max) st_ext_work_max = ext->work_ms_max;
        ext->faults = 0; ext->decoded = 0; ext->errors = 0; ext->lost = 0; ext->work_ms_sum = 0; ext->work_ms_max = 0;
    }
    ext_running = 0; ext_pid = 0;
}

/* Starts the program with a clean environment (it must not load this library) and the library path of this process. 0 = started. */
static int ext_start(uint32_t now)
{
    static char lib[320];
    static const char *env[2];
    char number[12];
    const char *path;
    unsigned n;
    ext_start_ms = now ? now : 1u;
    if (!ext) ext = (struct dcc_decshare *)ext_object(DCC_DECSHARE_PATH, sizeof *ext);
    if (!ext_in) ext_in = (struct dcc_decin *)ext_object(DCC_DECIN_PATH, sizeof *ext_in);
    if (!ext || !ext_in) { ++st_ext_start_fail; return -1; }
    ext_gen = ext_gen ? ext_gen + 1u : (now | 1u);
    ext->generation = ext_gen;                    /* a program of an earlier start, should one still run, ends itself */
    ext->magic = DCC_DECSHARE_MAGIC; ext->version = DCC_DECSHARE_VERSION;
    ext->ready = -1; ext->reading = -1; ext->held = -1;
    ext->alive = 0; ext->pid = 0; ext->published = 0; ext->need = 0; ext->units = 0; ext->open_fail = 0; ext->neon = 0;
    ext->want_neon = (uint32_t)(sw_neon && !neon_blocked);
    ext->quit = 0;
    for (n = 0; n < DCC_DECIN_UNITS; ++n) dcc_video_slot_init(&ext_in->q[n]);
    ext->in_count = 0;
    __sync_synchronize();
    env[0] = NULL; env[1] = NULL;
    path = getenv("LD_LIBRARY_PATH");
    if (path && strlen(path) < sizeof lib - 20u) {
        n = dcc_stage_text(lib, sizeof lib, 0, "LD_LIBRARY_PATH="); n = dcc_stage_text(lib, sizeof lib, n, path); lib[n] = 0;
        env[0] = lib;
    }
    number[dcc_stage_u32(number, ext_gen)] = 0;
    ++st_ext_starts;
    ext_pid = spawnle(P_NOWAITO, DECODER_PROGRAM, "mst2-eu-decoder", number, (char *)0, env);
    if (ext_pid <= 0) { ext_pid = 0; ++st_ext_start_fail; return -1; }
    ext_running = 1; ext_seen_alive = 0; ext_alive_last = 0; ext_stall = 0; ext_need_last = 0; ext_prio_now = 0;
    dcc_vefeed_share(ext);
    gate_event("decoder program started (the number is its process id)", 1, (uint32_t)ext_pid);
    return 0;
}

/* The watcher, once a second on the worker's thread: the program counts every turn of its loop; a count that stands for three seconds means it is
 * gone (a fault ended it) or hangs (then its own alarm ends it). It is started again with the next picture, without NEON if it ran with NEON.
 * Five ends, or two starts that never came to life, and the decoder inside this process takes over until the next start of the radio. */
static void ext_service(uint32_t now)
{
    uint32_t a;
    if (!now || (ext_tick_ms && (uint32_t)(now - ext_tick_ms) < 1000u)) return;
    ext_tick_ms = now;
    if (ext) ++ext->gate_alive;
    if (!ext_running) return;
    if (!sw_extern) { ext_leave(); gate_event("decoder program switched off", 0, 0); return; }
    a = ext->alive;
    if (a != ext_alive_last) { ext_alive_last = a; ext_stall = 0; ext_seen_alive = 1; return; }
    if (++ext_stall < 3u) return;
    ++st_ext_deaths;
    if (ext->want_neon) neon_blocked = 1;
    if ((!ext_seen_alive && st_ext_starts >= 2u) || st_ext_deaths >= 5u) { ext_dead = 1; neon_blocked = 1; }
    gate_event(ext_dead ? "decoder program ended too often: the decoder inside this process takes over (the number is the signal, 0 = none caught)"
                        : "decoder program ended; a new one starts with the next picture (the number is the signal, 0 = none caught)", 1, ext->faults ? ext->fault_signal : 0u);
    ext_leave();
}

/* Looked at once a second. One fixed setting from beta.35 (what ran in cars): the decoder as a program of its own with the NEON routines and the crash
 * guard, the picture fitted on the decoder side, no data limit. The watcher (ext_service) steps back by itself: without NEON after a program that ended,
 * the decoder inside this process when the program cannot be kept alive. */
static void feed_look(uint32_t now)
{
    static uint32_t aid_told;
    uint32_t aid;
    if (sw_looked_ms && (uint32_t)(now - sw_looked_ms) < 1000u) return;
    sw_looked_ms = now ? now : 1u;
    /* the cluster named by the encoder buffer: written once for the other parts and kept for the next start */
    aid = dcc_vefeed_get_stats()->window_kind;
    if (aid && aid != aid_told) {
        aid_told = aid;
        dcc_aid_write_file(DCC_AID_RAM, aid);
        if (dcc_aid_read_file(DCC_AID_KEEP) != aid) dcc_aid_write_file(DCC_AID_KEEP, aid);
        gate_event("cluster recognised by the encoder buffer (1 = 12.3 inch 800x480, 2 = 10.25 inch 1010x376)", 1, aid);
    }
    if (!sw_extern) { sw_extern = 1; gate_event("decoder program wanted (1) or not (0)", 1, 1u); }
    sw_prescale = 1; sw_limit = 0;
    dcc_vefeed_options(sw_prescale, sw_limit);
    if (!sw_neon || !sw_guard) { sw_neon = 1; sw_guard = 1; gate_event("decoder switches changed (1 = NEON asked for)", 1, 1u); }
}

static void feed_au(const uint8_t *au, size_t length, uint32_t flags, uint32_t now, int lost)
{
    struct dcc_i420_source src;
    int rc;
    ++st_feed_au;
    if (feed_dead) return;                                   /* three faults in the decoder: the factory map stays until the next start */
    if (sw_extern && !ext_dead) {
        if (!ext_running) {
            if (ext_start_ms && now && (uint32_t)(now - ext_start_ms) < 2000u) return;      /* at most one start in two seconds */
            if (ext_start(now) != 0) {
                if (st_ext_start_fail >= 2u) {
                    ext_dead = 1; neon_blocked = 1;
                    gate_event("decoder program cannot be started: the decoder inside this process takes over (the number is errno)", 1, (uint32_t)*__get_errno_ptr());
                }
                return;
            }
        }
        if (lost && !(flags & DCC_VIDEO_FLAG_IDR)) ++ext->epoch;
        if (dcc_video_slot_publish(&ext_in->q[ext->in_count % DCC_DECIN_UNITS], au, length, (uint64_t)now, (flags & DCC_VIDEO_FLAG_MASK) | DCC_VIDEO_FLAG_ACTIVE) != 0) ++ext->epoch;
        else { __sync_synchronize(); ++ext->in_count; }
        if (ext_seen_alive) ext_priority(ext->in_count - ext->units);
        if ((flags & DCC_VIDEO_FLAG_IDR) && need_open) need_open = 0;
        if (ext->need != ext_need_last) { ext_need_last = ext->need; ++st_feed_waits; raise_need(DCC_VIDEO_NEED_WAIT, now); }
        return;
    }
    if (!feed_open) {
        sw_guard_stands = sw_guard && dcc_dec_guard(1) == 0;
        if (!sw_guard) dcc_dec_guard(0);
        dcc_dec_set_neon(sw_neon && sw_guard_stands && !neon_blocked);     /* NEON only behind the guard: it has not run on a radio yet */
        if (dcc_dec_open() != 0) { ++st_feed_open_fail; return; }
        feed_open = 1;
    }
    if (lost && !(flags & DCC_VIDEO_FLAG_IDR)) feed_key = 0;   /* a delta frame behind a lost one would smear: wait for a key frame */
    if (flags & DCC_VIDEO_FLAG_IDR) {
        feed_key = 1;
        if (need_open) { need_open = 0; }
    }
    if (!feed_key) { ++st_feed_waits; raise_need(DCC_VIDEO_NEED_WAIT, now); return; }
    rc = dcc_dec_decode_guarded(au, length, &src);
    if (rc == DCC_DEC_FAULT) {
        ++st_feed_faults; st_feed_fault_signal = (uint32_t)dcc_dec_last_fault();
        if (dcc_dec_neon()) neon_blocked = 1;                /* the next decoder does without NEON */
        dcc_dec_abandon(); feed_open = 0; feed_key = 0;
        if (st_feed_faults >= 3u) { feed_dead = 1; dcc_vefeed_enable(0); }
        gate_event("fault inside the decoder caught (the number is the signal); factory map until a new key frame", 1, st_feed_fault_signal);
        raise_need(DCC_VIDEO_NEED_WAIT, now);
        return;
    }
    if (rc > 0) { dcc_vefeed_publish(&src, now); ++st_feed_decoded; }
    else if (rc < 0) { ++st_feed_errors; feed_key = 0; dcc_dec_flush(); raise_need(DCC_VIDEO_NEED_WAIT, now); }
}
#endif

#ifdef DCC_FEED
/* The slot jumped over the units from_seq .. to_seq: they are fetched from the last units of the phone side and decoded in their order. 1 = the chain is
 * whole again; 0 = something is gone, the caller goes on as with every loss. */
static int feed_fill(uint32_t from_seq, uint32_t to_seq, uint32_t now)
{
    static const struct dcc_recent *recent;
    static uint32_t tried_ms;
    static uint8_t fill_unit[DCC_RECENT_CAPACITY];
    uint32_t s;
    if (!recent) {
        int fd;
        void *p;
        if (tried_ms && (uint32_t)(now - tried_ms) < 1000u) return 0;
        tried_ms = now ? now : 1u;
        fd = open(DCC_RECENT_FILE, O_RDONLY);
        if (fd < 0) return 0;
        if (lseek(fd, 0, SEEK_END) < (off_t)sizeof(struct dcc_recent)) { close(fd); return 0; }
        p = mmap(NULL, sizeof(struct dcc_recent), PROT_READ, MAP_SHARED, fd, 0);
        close(fd);
        if (p == MAP_FAILED) return 0;
        recent = (const struct dcc_recent *)p;
    }
    if ((to_seq - from_seq) / 2u + 1u > DCC_RECENT_UNITS - 1u) { ++st_fill_misses; return 0; }
    for (s = from_seq; s != to_seq + 2u; s += 2u) {
        size_t length = 0;
        uint32_t flags = 0;
        if (!dcc_recent_get(recent, s, fill_unit, sizeof fill_unit, &length, &flags)) { ++st_fill_misses; return 0; }
        feed_au(fill_unit, length, flags & DCC_VIDEO_FLAG_MASK, now, 0);
        ++st_fill_units;
    }
    ++st_fill_events;
    return 1;
}

/* Once a second, with or without a phone: the test picture of the menu (colour bars drawn into the factory encoder's buffer), and one line in the log
 * when the first phone picture has gone into the encoder. */
static void feed_test_look(uint32_t now, int off)
{
    static uint32_t looked_ms;
    int fd, on = 0;
    if (looked_ms && now && (uint32_t)(now - looked_ms) < 1000u) return;
    looked_ms = now ? now : 1u;
    if (!off) { fd = open("/dev/shmem/mst2-eu-testbild", O_RDONLY); if (fd >= 0) { close(fd); on = 1; } }
    if (on != feed_test_on) { feed_test_on = on; dcc_vefeed_test(on); gate_event("test picture in the factory encoder (1 = on)", 1, (uint32_t)on); }
    if (!feed_first_told && dcc_vefeed_get_stats()->put) { feed_first_told = 1; gate_event("first phone picture went into the factory encoder (row length follows)", 1, dcc_vefeed_get_stats()->first_stride); }
}
#endif

static void raise_need(uint32_t reason, uint32_t now)
{
    st_need_reasons |= reason;
    if (need_open) return;
    need_open = 1;
    need_since_ms = now;
    ++st_need_raised;
    if (slot_w) dcc_video_slot_need(slot_w, reason); else ++st_need_nochannel;
}

/* Bookkeeping of one access unit that was read from the slot (clock present: shape of the stream in windows of one second). */
static void stats_au(uint32_t now, uint32_t prev_ms, size_t length, int key)
{
    st_bytes_rem += (uint32_t)length;
    st_bytes_kb += st_bytes_rem >> 10;
    st_bytes_rem &= 1023u;
    if (!clock_ok) return;
    if (key) {   /* also the key frame that opens a session: it is the start of the first interval between two key frames */
        if (st_last_idr_ms) {
            uint32_t gap = now - st_last_idr_ms;
            ++st_idr_gaps;
            if (gap < st_idr_gap_min) st_idr_gap_min = gap;
            if (gap > st_idr_gap_max) st_idr_gap_max = gap;
            st_idr_gap_last = gap;
        }
        st_last_idr_ms = now;
    }
    if (!session_open) return;   /* the first access unit of a session has no gap to its predecessor and does not belong to a window */
    if (prev_ms) {
        uint32_t gap = now - prev_ms;
        if (gap > st_gap_max) st_gap_max = gap;
        if (gap > 100u) ++st_gap_100;
        if (gap > 250u) ++st_gap_250;
        if (gap > 1000u) ++st_gap_1000;
    }
    if (!st_win_t0) { st_win_t0 = now; st_win_au = 0; st_win_bytes = 0; }
    ++st_win_au;
    st_win_bytes += (uint32_t)length;
}

/* Closes the window of one second when it is over (called on every turn of the worker). A late worker closes one longer window, not several. */
static void stats_tick(uint32_t now)
{
    uint32_t kb;
    if (!clock_ok || !session_open || !st_win_t0 || (uint32_t)(now - st_win_t0) < 1000u) return;
    ++st_win_n;
    st_win_au_sum += st_win_au;
    if (st_win_au < st_win_au_min) st_win_au_min = st_win_au;
    if (st_win_au > st_win_au_max) st_win_au_max = st_win_au;
    kb = st_win_bytes >> 10;
    st_win_kb_sum += kb;
    if (kb > st_win_kb_max) st_win_kb_max = kb;
    st_win_t0 = now; st_win_au = 0; st_win_bytes = 0;
}

#ifdef DCC_FEED
static const char block_tag[] __attribute__((used)) = DCC_DECSHARE_TAG;      /* read by verify.sh: the decoder program must carry the same words */

/* ---- the measurement over time (dcc_measure.h, beta.44): only with the debug file ---- */
typedef int (*clock_id_fn)(int, int);
typedef int (*clock_time_fn)(int, const uint64_t *, uint64_t *);
/* Processor time used so far by a process (thread 0 = all of it) or by one thread, in ms. 1 = read. The two calls of the system are looked up by name,
 * once: a radio without them gets "-" in the line instead of a number. The clocks are only read. */
static uint32_t st_cpu_why;      /* 0.5.1.2: why a value was not read, bits: 1 ClockId not found, 2 ClockTime not found, 4 ClockId refused, 8 ClockTime refused */
static int cpu_used(int pid, int tid, uint32_t *ms)
{
    static clock_id_fn id_of;
    static clock_time_fn time_of;
    static int looked;
    uint64_t ns = 0;
    int id;
    if (!looked) { looked = 1; id_of = (clock_id_fn)dlsym(RTLD_DEFAULT, "ClockId"); time_of = (clock_time_fn)dlsym(RTLD_DEFAULT, "ClockTime"); }
    if (!id_of || !time_of) { st_cpu_why |= dcc_measure_cpu_why(id_of != NULL, time_of != NULL, 0, 0); return 0; }
    id = id_of(pid, tid);
    if (id == -1) { st_cpu_why |= dcc_measure_cpu_why(1, 1, -1, 0); return 0; }
    if (time_of(id, NULL, &ns) == -1) { st_cpu_why |= dcc_measure_cpu_why(1, 1, id, -1); return 0; }
    *ms = dcc_measure_ns_ms(ns);
    return 1;
}

/* 0.5.1.6: brightness of the first picture of a phone connection and of one a few seconds later (dcc_lumanote_step). Without the debug file: one
 * comparison of two numbers per turn, nothing else; the debug rule is asked only when the connection number changes. */
static void luma_note_service(uint32_t now)
{
    static struct dcc_lumanote note;
    const uint32_t connections = phase.connections;
    int what;
    if (connections == note.conn && !note.stage) return;
    what = dcc_lumanote_step(&note, now, connections, connections != note.conn && dcc_debug_state(now) == 1, dcc_vefeed_peek_luma());
    if (what == 1) { (void)dcc_vefeed_take_luma(); dcc_vefeed_ask_luma(); }
    else if (what == 2) gate_event("brightness of the first picture of this connection (0 dark .. 255 light)", 1, dcc_vefeed_peek_luma() - 1u);
    else if (what == 3) gate_event("brightness of a picture 8 s later (0 dark .. 255 light)", 1, dcc_vefeed_peek_luma() - 1u);
}

/* Called on every turn of the worker. Without the debug file it returns at once: no clock is read, nothing is written. */
static void measure_service(uint32_t now)
{
    static struct dcc_measure plan;
    static uint32_t at[DCC_MEASURE_KINDS], was[DCC_MEASURE_KINDS][11], had[DCC_MEASURE_KINDS];
    static int dec_pid;
    static const char *const cpu_names[] = { "nav", "dec", "idle", "why" };
    static const char *const pic_names[] = { "in", "dec", "put", "out", "gaps", "gap_sum", "gap_max", "gaps200", "work_sum", "lost", "luma" };
    static const char *const delay_names[] = { "n", "sum", "max" };
    const struct dcc_vefeed_stats *f = dcc_vefeed_get_stats();
    const char *const *names = cpu_names;
    const char *kind_name = "cpu";
    uint32_t v[11], known = 0, show = 0, peaks = 0, covered, i, count = 0;      /* v[i] is only read where bit i of known is set */
    char line[320];
    int first = 0, kind;
    kind = dcc_measure_turn(&plan, now, &first, dcc_debug_state);      /* beta.45: the debug rule is asked only when a kind is due */
    if (kind < 0) return;
    if (kind != DCC_MEASURE_PICTURES) dcc_vefeed_ask_luma();   /* beta.50: one picture is measured between the lines, its brightness goes into the next "pictures" line */
    switch (kind) {
    case DCC_MEASURE_CPU: {
        uint32_t a = 0, b = 0;
        count = 3;
        if (ext_pid != dec_pid) { dec_pid = ext_pid; had[kind] &= ~2u; }      /* another decoder program: its time starts anew */
        if (cpu_used(0, 0, &v[0])) known |= 1u;
        if (ext_running && ext_pid > 0 && cpu_used(ext_pid, 0, &v[1])) known |= 2u;
        if (cpu_used(1, 1, &a) && cpu_used(1, 2, &b)) { v[2] = a + b; known |= 4u; }      /* the idle threads of the two cores */
        if (st_cpu_why) { count = 4; v[3] = st_cpu_why; known |= 8u; peaks |= 8u; st_cpu_why = 0; }      /* 0.5.1.2: only when something was not read (a decoder that does not run is no reason) */
        break; }
    case DCC_MEASURE_PICTURES:
        names = pic_names; kind_name = "pictures"; count = 10; known = 0x3ffu; peaks = 1u << 6;
        v[0] = st_feed_au; v[1] = st_feed_decoded + st_ext_decoded + EXT_NOW(decoded); v[2] = f->put; v[3] = f->out_frames;
        v[4] = f->gap_count; v[5] = f->gap_sum; v[6] = dcc_vefeed_take_gap_peak(); v[7] = f->gap_over_200;
        v[8] = st_ext_work_ms + EXT_NOW(work_ms_sum); v[9] = st_ext_lost + EXT_NOW(lost);
        {   /* beta.50: mean brightness of one picture as the phone drew it (0 dark .. 255 light), "-" when none was put (the direct way, no picture) */
            uint32_t luma = dcc_vefeed_take_luma();
            count = 11;
            if (luma) { v[10] = luma - 1u; known |= 1u << 10; peaks |= 1u << 10; }
        }
        break;
    default:
        names = delay_names; kind_name = "delay"; count = 3; known = 7u; peaks = 1u << 2;
        v[0] = f->delay_count; v[1] = f->delay_sum; v[2] = dcc_vefeed_take_delay_peak();
        break;
    }
    covered = now - at[kind];
    for (i = 0; i < count; ++i) {
        const uint32_t bit = 1u << i;
        uint32_t total;
        if (!(known & bit)) continue;
        if (peaks & bit) { show |= bit; continue; }             /* the largest value since the line before, not a sum */
        total = v[i];
        if (had[kind] & bit) { v[i] = total - was[kind][i]; show |= bit; }
        was[kind][i] = total;
    }
    had[kind] = known; at[kind] = now;
    if (first) return;                                           /* only the starting point: there is nothing to compare with yet */
    dcc_measure_append(line, dcc_measure_line(line, sizeof line, now, kind_name, covered, names, v, count, show));
}
#endif

static void *video_worker(void *unused)
{
    const struct dcc_video_slot *slot = NULL;
    uint32_t sequence = 0, flags = 0, stale = 0, last_stage = 0, last_kill = 0, spin = 0;
    uint64_t pts90k = 0;
    size_t length = 0;
    uint32_t prev_sequence = 0, prev_au_ms = 0;
    int killed = 0;
    (void)unused;
    dcc_ts_init(&mux);
    memset(&block, 0, sizeof(block));
    if (!real_write) real_write = (write_fn)dcc_next_symbol("write");
    if (!real_write) return NULL;
    block.write_call = real_write;
    st_worker_started = 1;
    for (;;) {
        int result, fd;
        uint32_t now;
        boot_service();
        capture_service();
        now = clock_ok ? now_ms() : 0u;
        car_service(now);
        if (GATE_TICK_IS_ALIVE && clock_ok) dcc_car_note_alive(&car, now);   /* beta.26: the worker is turning: the source is there */
        if (!clock_ok) ++spin;
        if ((clock_ok && (uint32_t)(now - last_stage) >= STAGE_PERIOD_MS) || (!clock_ok && (spin & 255u) == 1u)) { last_stage = now; stage_flush_gate(now); car_state_flush(now);
#ifdef DCC_FEED
#endif
        }
#ifdef DCC_FEED
        ext_service(now);
        measure_service(now);
        luma_note_service(now);
        feed_test_look(now, killed);
#endif
        if ((clock_ok && (uint32_t)(now - last_kill) >= 500u) || (!clock_ok && (spin & 63u) == 1u)) {
            last_kill = now;
            if (dcc_guard_killed()) { if (!killed) { killed = 1; custom_stop(STOP_KILL); } }
            else killed = 0;
        }
        if (killed) { delay(250); continue; }
#ifdef DCC_FEED
        {   int rest = rest_wanted(now);
            if (rest != rest_now) {
                rest_now = rest;
                gate_event("decoding rests (1 = cluster switched off, 2 = the cluster does not show the map, 0 = goes on)", 1, (uint32_t)rest);
                if (rest) {
                    if (rest == 1) ++st_rest_off; else ++st_rest_unseen;
                    custom_stop(STOP_INACTIVE);
                    dcc_vefeed_enable(0);
                    if (ext_running) { ext_leave(); ext_start_ms = 0; }
                    if (feed_open) dcc_dec_flush();
                    need_open = 0;
                } else { prev_sequence = 0; sequence = 0; have_idr = 0; feed_key = 0; if (slot) raise_need(DCC_VIDEO_NEED_WAIT, now); }
            }
            if (rest) { delay(200); continue; }
            lost_look(now);
        }
#endif
        stats_tick(now);
        if (car_mode && !car.enabled) { custom_stop(STOP_CARRIER); continue; }   /* switched off while a picture runs: the carrier gives it back */
        if (need_open && (custom_active || car_mode) && clock_ok && (uint32_t)(now - need_since_ms) > WAIT_KEY_MS) {
            custom_stop(STOP_NOKEY);   /* a picture that cannot go on is not held: the factory has the map again; the next key frame starts it */
            continue;
        }
        if (!slot) {
            slot = map_video_slot();
            if (!slot) { delay(200); continue; }
            st_slot_mapped = 1;
        }
        {   uint32_t ka = dcc_video_slot_keepalive(slot);   /* a plain read of one word: it never waits and never disturbs the phone side */
            if (ka != ka_last) {
                ka_last = ka;   /* 0 = the counter was reset (a new process on the phone side): the next 1 counts again */
                if (ka) {
                    ++st_ka_seen;
                    if (car_mode) dcc_car_note_alive(&car, now);
#ifdef DCC_FEED
                    /* AID2 build: a map that stands still is not sent again; without this the factory map would come back after DCC_FEED_MAX_AGE_MS */
                    if (last_au_ms && !need_open && !map_lost && (uint32_t)(now - last_au_ms) > 500u) dcc_vefeed_alive(now);
#endif
                }
            }
        }
        prev_sequence = sequence;
        result = dcc_video_slot_read(slot, &sequence, access_unit, sizeof(access_unit),
                                     &length, &pts90k, &flags);
        if (result < 0) {
            custom_stop(STOP_SLOT); sequence = 0; slot = NULL; slot_w = NULL;
            delay(200); continue;
        }
        if (result == 0) {
            if (custom_active) {
                if (clock_ok) { if ((uint32_t)(now - last_au_ms) > STALE_MS) custom_stop(STOP_STALE); }
                else if (++stale > 400u) custom_stop(STOP_STALE);
            }
            if (tsf_on) { pace(now); delay(2); }
            else if (car.enabled && !session_open && !(((const volatile struct dcc_video_slot *)slot)->flags & DCC_VIDEO_FLAG_ACTIVE)) delay(100);   /* nothing to carry: look less often */
            else if (!session_open && !(((const volatile struct dcc_video_slot *)slot)->flags & DCC_VIDEO_FLAG_ACTIVE)) delay(40);   /* AID2 build: no phone picture at all: the same */
            else delay(5);
            continue;
        }
        stale = 0;
        prev_au_ms = last_au_ms;
        last_au_ms = now;
        if (!(flags & DCC_VIDEO_FLAG_ACTIVE)) { custom_stop(STOP_INACTIVE); continue; }
        ++st_au;
        if (car_mode) dcc_car_note_au(&car, now);   /* the source is alive, whether or not this unit is queued */
        if (flags & DCC_VIDEO_FLAG_IDR) ++st_au_key;
        stats_au(now, prev_au_ms, length, (flags & DCC_VIDEO_FLAG_IDR) != 0);
#ifdef DCC_FEED
        if (clock_ok && now) {
            enum dcc_phase_way way = dcc_phase_on_picture(&phase, now);
            int lost_here = prev_sequence && ((sequence - prev_sequence) & 0x80000000u) == 0u && sequence - prev_sequence > 2u;
            if (direct_wanted(now)) way = DCC_WAY_CARRY;
            if (direct_size_conn != phase.connections) {      /* a new connection: the phone may send another size now */
                direct_size_conn = phase.connections; direct_sps_w = 0; direct_sps_h = 0; direct_misfit = 0;
            }
            if (flags & DCC_VIDEO_FLAG_IDR) (void)dcc_directfit_size(access_unit, length, &direct_sps_w, &direct_sps_h);
            if (way == DCC_WAY_CARRY && !direct_misfit && dcc_directfit_match(dcc_vefeed_get_stats()->window_kind, direct_sps_w, direct_sps_h) == 0) {
                direct_misfit = 1; ++st_direct_misfit;
                gate_event("direct way: the stream has not the size of the window, decoder for this connection (count)", 1, st_direct_misfit);
            }
            if (direct_misfit) way = DCC_WAY_FACTORY;
            if (phase.connections != feed_conn_seen) {
                feed_conn_seen = phase.connections;
                feed_key = 0;
                if (feed_open) dcc_dec_flush();
                if (ext_running) ++ext->epoch;
                gate_event("phone connection counted (the number is the connection)", 1, phase.connections);
            }
            if (!feed_way_known || (int)way != feed_way_last) {
                feed_way_known = 1; feed_way_last = (int)way;
                gate_event(way == DCC_WAY_FACTORY ? "way: phone picture through the factory encoder (connection number follows)" : "way: phone stream carried as before (connection number follows)", 1, phase.connections);
                if (way == DCC_WAY_FACTORY && (session_open || custom_active || car_mode)) custom_stop(STOP_INACTIVE);   /* the carrier gives the map back to the factory */
                feed_key = 0;
                if (way == DCC_WAY_CARRY) {      /* the decoder is not needed; the stream can only start with a key frame */
                    if (ext_running) { ext_leave(); ext_start_ms = 0; }
                    have_idr = 0; raise_need(DCC_VIDEO_NEED_WAIT, now);
                }
            }
            feed_look(now);
            dcc_vefeed_enable(way == DCC_WAY_FACTORY && st_feed_hooked && !feed_dead);
            if (lost_here && way == DCC_WAY_FACTORY && st_feed_hooked && feed_fill(prev_sequence + 2u, sequence - 2u, now)) lost_here = 0;
            if (way == DCC_WAY_FACTORY && st_feed_hooked) { feed_au(access_unit, length, flags, now, lost_here); continue; }
        }
#endif
        if (!session_open) test_look(now);
        if (test_on) {
            int key = 0;
            if (test_seen++ & 3u) continue;
            length = dcc_testpic_unit(access_unit, sizeof(access_unit), test_n++, &key);
            flags = key ? (flags | DCC_VIDEO_FLAG_IDR) : (flags & ~(uint32_t)DCC_VIDEO_FLAG_IDR);
            prev_sequence = 0;          /* a gap in the phone's units does not matter here */
            have_idr = 1; need_open = 0;
            ++st_test_units;
        }
        /* Every publish adds 2 to the sequence: a bigger step means access units were overwritten before this part read them (it was not
         * scheduled for longer than a frame). A delta frame behind a lost one would be decoded against a missing reference and smear until the
         * next key frame, so it is not passed on; the picture stays as it is and a key frame is asked for. A key frame needs nothing before it. */
        if (prev_sequence && ((sequence - prev_sequence) & 0x80000000u) == 0u && sequence - prev_sequence > 2u) {
            uint32_t lost = (sequence - prev_sequence) / 2u - 1u;
            ++st_lost_events;
            st_lost_publishes += lost;
            if (st_lost_events <= 3u) gate_event("access units lost between the phone side and this part (slot sequence jumped), publishes lost", 1, lost);
            if (!(flags & DCC_VIDEO_FLAG_IDR)) {
                /* beta.25: the lost units are still in the history: fetch them, the chain is whole again and no key frame has to be asked for (the picture does not
                 * stand still for the second the phone needs to answer). Anything that does not work leaves it as it was: the chain is cut, a key frame is asked for. */
                if (have_idr && car_mode && session_open && gop_replay(0, prev_sequence + 2u, sequence - 2u, now)) {
                    if (st_gop_fill_events <= 3u) gate_event("access units lost between the phone side and this part were fetched from the history, units", 1, lost);
                } else { have_idr = 0; raise_need(DCC_VIDEO_NEED_JUMP, now); }
            }
        }
        if (!have_idr && !(flags & DCC_VIDEO_FLAG_IDR)) {
            int restarted = 0;
            /* beta.25: the chain is cut and a delta frame arrives: when the carrier itself wants a key unit (it threw its ring away, or refused a picture) and the
             * key frame of the history is young enough, start again from the history instead of waiting for the phone's next key frame; at most one try per
             * GOP_REARM_GAP_MS. A carrier that still plays its ring (want_key = 0) is not given the same pictures twice. */
            if (car_mode && session_open && car.enabled && car.want_key && (!gop_rearm_valid || (uint32_t)(now - gop_rearm_ms) >= GOP_REARM_GAP_MS)) {
                gop_rearm_valid = 1;
                gop_rearm_ms = now;
                ++st_gop_rearm_tries;
                if (gop_replay(1, 0, sequence - 2u, now)) {
                    restarted = 1;
                    have_idr = 1;
                    if (need_open) {
                        if (clock_ok && (uint32_t)(now - need_since_ms) > st_wait_max_ms) st_wait_max_ms = now - need_since_ms;
                        need_open = 0;
                    }
                    if (st_gop_rearm_ok <= 3u) gate_event("the chain was started again from the history (key frame and the units behind it), units", 1, st_gop_rearm_aus);
                }
            }
            if (!restarted) {
                ++st_au_wait_key;
                raise_need(DCC_VIDEO_NEED_WAIT, now);
                if (tsf_on) { pace(now); delay(2); }
                continue;
            }
        }
        fd = dcc_video_gate_fd();
        if (fd < 0) { ++st_au_no_fd; if (car_mode) custom_stop(STOP_NOFD); continue; }
        if (flags & DCC_VIDEO_FLAG_IDR) {
            have_idr = 1;
            if (need_open) {
                if (clock_ok && (uint32_t)(now - need_since_ms) > st_wait_max_ms) st_wait_max_ms = now - need_since_ms;
                need_open = 0;
            }
        }
        if (!session_open) session_start(access_unit, length, now);
        if (car_mode) {
            int rc = dcc_car_push_au(&car, access_unit, length, pts90k, (flags & DCC_VIDEO_FLAG_IDR) != 0, now);
            if (test_on && rc) test_n = 0;     /* the next test unit is a key unit */
            if (rc == -2) {      /* no room: the stream is behind; the chain is cut, a key frame is asked for */
                ++st_overflow; ++st_car_overflow;
                have_idr = 0;
                raise_need(DCC_VIDEO_NEED_OVERFLOW, now);
                if (st_car_overflow <= 3u) gate_event("carrier: ring full, picture refused, waiting for the next key frame", 0, 0);
            } else if (rc == -3) { have_idr = 0; raise_need(DCC_VIDEO_NEED_WAIT, now); }
            else if (rc != 0) { custom_stop(STOP_MUX); continue; }
        } else if (use_u) {
            block.fd = fd;
            block.completed = 0;
            if (dcc_ts_push_annexb(&mux, access_unit, length, pts90k, capture_packet, &block)) { custom_stop(STOP_MUX); continue; }
            if (block.completed) { st_u_blocks += block.completed; if (!custom_active) { ++st_on; gate_event("first block written (profile U): map ownership taken from the factory", 0, 0); } custom_active = 1; }
        } else if (tsf_on) {
            int key = (flags & DCC_VIDEO_FLAG_IDR) != 0;
            int rc = dcc_tsf_push_au(&tsf, access_unit, length, key);
            if (rc == -2) {
                /* The queue is full: the stream is more than a second behind. The access units that have not started to leave are dropped (the one
                 * that is in flight is finished, so no PES packet is cut in half and the packet counters stay gapless). A key frame needs no
                 * wait for the next one: it fits now; a delta frame does not, and the chain behind it is cut. */
                ++st_overflow;
                (void)dcc_tsf_drop_waiting(&tsf);
                if (key) {
                    rc = dcc_tsf_push_au(&tsf, access_unit, length, 1);
                    if (rc == -2) { dcc_tsf_flush(&tsf); rc = dcc_tsf_push_au(&tsf, access_unit, length, 1); }
                    if (rc == 0) {
                        ++st_ovf_key_fit;
                        if (st_ovf_key_fit <= 2u) gate_event("queue full: the waiting access units were dropped, the key frame went in", 0, 0);
                    }
                }
                if (rc == -2) {
                    have_idr = 0;
                    raise_need(DCC_VIDEO_NEED_OVERFLOW, now);
                    if (st_overflow <= 3u) gate_event("queue full: dropped the waiting access units, waiting for the next key frame", 0, 0);
                }
            }
            if (rc != 0 && rc != -2) { custom_stop(STOP_MUX); continue; }
            if (rc == 0 && dcc_tsf_queued(&tsf) > DCC_TSF_QUEUE_PACKETS / 2u) ++st_q_half;
            pace(now);
        }
        if (tsf_on) delay(2);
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
#ifdef DCC_FEED
    dcc_vefeed_window(dcc_aid_read_file(DCC_AID_KEEP));   /* the cluster seen at an earlier start; without one the 12.3" window until the encoder runs */
    if (guarded && clock_ok) st_feed_hooked = dcc_vefeed_install(now_ms) == 0;
#endif
    dcc_car_init(&car);
    car.extra_on = 1u;         /* AID2 build: see DCC_CAR_EXTRA_LOW */
    dcc_syncreq_init(&syncreq);
    dcc_health_init(&health);
    if (guarded) dcc_health_written(&health, now_ms(), health_write());   /* "ok": a "sat" left behind by an earlier run of this process must not stay */
    car_fd = -1; car_unknown = 1; car_mode = 0;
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
        ++st_iso_opens;
        if (fd >= 0 && car_fd < 0) { car_update_enable(0); car_open(fd, now_ms()); }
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
    if (fd >= 0 && fd == car_fd) car_close(fd, real_write, now_ms());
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
    if (fd >= 0 && fd == car_fd) {
        uint32_t ms = now_ms();
        int mode = car_enter(fd, next, ms);
        if (mode == CAR_OBSERVE) {      /* the factory's own write, untouched; what the device took is looked at afterwards */
            ssize_t done = next(fd, data, length);
            ++st_car_write_calls;
            if (done > 0) dcc_car_observe(&car, (const uint8_t *)data, (size_t)done, ms);
            car_leave();
            return done;
        }
        if (mode == CAR_FEED) {
            long done = dcc_car_feed(&car, (const uint8_t *)data, length, ms, car_sink, &car_io);
            ++st_car_write_calls;
            car_leave();
            return done < 0 ? (ssize_t)-1 : (ssize_t)length;
        }
    }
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
    if (fd >= 0 && fd == car_fd && iov && count > 0) {
        uint32_t ms = now_ms();
        write_fn wr = real_write;
        int mode = car_enter(fd, wr, ms);
        if (mode == CAR_OBSERVE) {
            ssize_t done = next(fd, iov, count);
            ++st_car_writev_calls;
            if (done > 0) {
                size_t left = (size_t)done;
                for (i = 0; i < count && left; ++i) {
                    size_t n = iov[i].iov_len < left ? iov[i].iov_len : left;
                    if (n) dcc_car_observe(&car, (const uint8_t *)iov[i].iov_base, n, ms);
                    left -= n;
                }
            }
            car_leave();
            return done;
        }
        if (mode == CAR_FEED) {
            int failed = 0;
            for (i = 0; i < count && !failed; ++i) {
                total += iov[i].iov_len;
                if (iov[i].iov_len && dcc_car_feed(&car, (const uint8_t *)iov[i].iov_base, iov[i].iov_len, ms, car_sink, &car_io) < 0) failed = 1;
            }
            ++st_car_writev_calls;
            car_leave();
            return failed ? (ssize_t)-1 : (ssize_t)total;
        }
        total = 0;
    }
    if (custom_active && tracked(fd)) {
        if (!iov || count < 0) return next(fd, iov, count);
        for (i = 0; i < count; ++i) total += iov[i].iov_len;
        return (ssize_t)total;
    }
    return next(fd, iov, count);
}
