#include "dcc_qnx.h"
#include "dcc_resolve.h"
#include "dcc_ts.h"
#include "dcc_tsf.h"
#include "dcc_tsconf.h"
#include "dcc_video_slot.h"
#include "dcc_guard.h"
#include "dcc_fcap.h"
#include "dcc_stage.h"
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

/* ---- beta.15: the map stream. Two profiles: W (default, dcc_tsf: factory-like, constant bit rate, paced by the clock of the radio) and
 * U (dcc_ts: the profile of beta.5 to beta.14, written as the access units arrive). The settings file mst2-eu-ts.conf on the card selects the
 * profile and can replace every number of W (dcc_tsconf.h). Without a clock the worker falls back to U (pacing needs a clock). */
#define CONF_PATH_1 "/sdc1/mst2d-carplay-aid/mst2-eu-ts.conf"
#define CONF_PATH_0 "/sdc0/mst2d-carplay-aid/mst2-eu-ts.conf"
#define STALE_MS 2000u
#define WAIT_KEY_MS 5000u   /* a picture that cannot continue without a key frame is not held longer than this: the factory has the map again */
#define STAGE_PERIOD_MS 1000u

enum { STOP_NONE = 0, STOP_SLOT = 1, STOP_INACTIVE = 2, STOP_STALE = 3, STOP_WRITE = 4, STOP_MUX = 5, STOP_KILL = 6, STOP_NOFD = 7, STOP_NOKEY = 8, STOP_KINDS = 9 };
static const char *const stop_text[STOP_KINDS] = {
    "?", "map stream ended, the factory has the map again: the shared slot was reset", "map stream ended, the factory has the map again: the phone stopped the video",
    "map stream ended, the factory has the map again: no new video frame for 2 s", "map stream ended, the factory has the map again: writing to isoTX failed",
    "map stream ended, the factory has the map again: packetizer error", "map stream ended, the factory has the map again: kill switch",
    "map stream ended, the factory has the map again: isoTX closed",
    "map stream ended, the factory has the map again: no key frame came after the request"
};

static struct dcc_tsf tsf;
static uint8_t block_out[DCC_TSF_MAX_BLOCK_PACKETS * DCC_TSF_PACKET];
static struct dcc_tsf_cfg conf_cfg;
static int use_u;            /* 1: profile U in this session */
static int tsf_on;           /* profile W session running */
static int session_open;     /* a map stream session of either profile is running */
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

static void gate_event(const char *text, int have_number, uint32_t number)
{
    dcc_stage_event("gate", now_ms(), text, have_number, number);
}

static void stage_flush_gate(uint32_t ms)
{
    struct dcc_stage_item items[72];
    unsigned n = 0;
#define ITEM(label, val) do { items[n].name = (label); items[n].value = (uint32_t)(val); ++n; } while (0)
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
    ITEM("stop_slot_reset", st_stops[STOP_SLOT]);
    ITEM("stop_phone_stopped", st_stops[STOP_INACTIVE]);
    ITEM("stop_no_frames_2s", st_stops[STOP_STALE]);
    ITEM("stop_write_failed", st_stops[STOP_WRITE]);
    ITEM("stop_packetizer", st_stops[STOP_MUX]);
    ITEM("stop_kill_switch", st_stops[STOP_KILL]);
    ITEM("stop_isotx_closed", st_stops[STOP_NOFD]);
    ITEM("stop_no_key_frame", st_stops[STOP_NOKEY]);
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

/* Hands the map back to the factory path and forgets the session. Only a session that had begun is counted and logged (a reset slot or a
 * stop marker before any video is normal and says nothing); the kill switch is always logged once. */
static void custom_stop(unsigned why)
{
    int was = custom_active || session_open;
    if (custom_active) ++st_off;
    if (why < STOP_KINDS && (was || why == STOP_KILL)) gate_event(stop_text[why], 0, 0);
    custom_active = 0;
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

static void session_start(const uint8_t *au, size_t n, uint32_t ms)
{
    struct dcc_tsf_cfg cfg;
    conf_load();
    session_open = 1;
    ++st_sessions;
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
        if (!clock_ok) ++spin;
        if ((clock_ok && (uint32_t)(now - last_stage) >= STAGE_PERIOD_MS) || (!clock_ok && (spin & 255u) == 1u)) { last_stage = now; stage_flush_gate(now); }
        if ((clock_ok && (uint32_t)(now - last_kill) >= 500u) || (!clock_ok && (spin & 63u) == 1u)) {
            last_kill = now;
            if (dcc_guard_killed()) { if (!killed) { killed = 1; custom_stop(STOP_KILL); } }
            else killed = 0;
        }
        if (killed) { delay(250); continue; }
        stats_tick(now);
        if (need_open && custom_active && clock_ok && (uint32_t)(now - need_since_ms) > WAIT_KEY_MS) {
            custom_stop(STOP_NOKEY);   /* a picture that cannot go on is not held: the factory has the map again; the next key frame starts it */
            continue;
        }
        if (!slot) {
            slot = map_video_slot();
            if (!slot) { delay(200); continue; }
            st_slot_mapped = 1;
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
            if (tsf_on) { pace(now); delay(2); } else delay(5);
            continue;
        }
        stale = 0;
        prev_au_ms = last_au_ms;
        last_au_ms = now;
        if (!(flags & DCC_VIDEO_FLAG_ACTIVE)) { custom_stop(STOP_INACTIVE); continue; }
        ++st_au;
        if (flags & DCC_VIDEO_FLAG_IDR) ++st_au_key;
        stats_au(now, prev_au_ms, length, (flags & DCC_VIDEO_FLAG_IDR) != 0);
        /* Every publish adds 2 to the sequence: a bigger step means access units were overwritten before this part read them (it was not
         * scheduled for longer than a frame). A delta frame behind a lost one would be decoded against a missing reference and smear until the
         * next key frame, so it is not passed on; the picture stays as it is and a key frame is asked for. A key frame needs nothing before it. */
        if (prev_sequence && ((sequence - prev_sequence) & 0x80000000u) == 0u && sequence - prev_sequence > 2u) {
            uint32_t lost = (sequence - prev_sequence) / 2u - 1u;
            ++st_lost_events;
            st_lost_publishes += lost;
            if (st_lost_events <= 3u) gate_event("access units lost between the phone side and this part (slot sequence jumped), publishes lost", 1, lost);
            if (!(flags & DCC_VIDEO_FLAG_IDR)) { have_idr = 0; raise_need(DCC_VIDEO_NEED_JUMP, now); }
        }
        if (!have_idr && !(flags & DCC_VIDEO_FLAG_IDR)) {
            ++st_au_wait_key;
            raise_need(DCC_VIDEO_NEED_WAIT, now);
            if (tsf_on) { pace(now); delay(2); }
            continue;
        }
        fd = dcc_video_gate_fd();
        if (fd < 0) { ++st_au_no_fd; continue; }
        if (flags & DCC_VIDEO_FLAG_IDR) {
            have_idr = 1;
            if (need_open) {
                if (clock_ok && (uint32_t)(now - need_since_ms) > st_wait_max_ms) st_wait_max_ms = now - need_since_ms;
                need_open = 0;
            }
        }
        if (!session_open) session_start(access_unit, length, now);
        if (use_u) {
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
