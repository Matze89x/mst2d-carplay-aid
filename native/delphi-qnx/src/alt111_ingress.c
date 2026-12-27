#include "dcc_alt111_ingress.h"
#include "dcc_qnx.h"
#include "dcc_runtime_hook.h"
#include "dcc_screen.h"
#include "dcc_screen_session.h"
#include "dcc_video_gop.h"
#include "dcc_recent.h"
#include "dcc_avc.h"

#define VIDEO_SLOT_PATH "/dev/shmem/mst2_eu_alt111"

typedef void (*derive_fn)(const void *, size_t, uint64_t, uint8_t *, uint8_t *);
typedef int (*ctr_init_fn)(void *, const uint8_t *, const uint8_t *);
typedef int (*ctr_update_fn)(void *, const void *, size_t, void *);
typedef void (*ctr_final_fn)(void *);

union cipher_storage { uint64_t align; uint8_t bytes[512]; };

static struct dcc_video_slot *slot;
static struct dcc_gop *gop;              /* beta.25: the history of the access units since the last key frame (NULL = none, the slot works alone) */
static struct dcc_screen_parser parser;
static struct dcc_screen_session session;
static union cipher_storage cipher;
static derive_fn derive_key;
static ctr_init_fn ctr_init;
static ctr_update_fn ctr_update;
static ctr_final_fn ctr_final;
static uint8_t body[DCC_VIDEO_SLOT_CAPACITY];
static uint8_t annexb[DCC_VIDEO_SLOT_CAPACITY];
static uint64_t packet_now_ms;
static uint64_t packet_pts90k;
static uint64_t next_pts90k;
static uint64_t last_pts90k;
static uint64_t pts_origin90k;
static uint32_t source_origin_frac, source_origin_sec;
static uint32_t source_last_frac, source_last_sec;
static int source_have;
static int cipher_valid;
static int assumed_fps = DCC_ALT111_FPS_DEFAULT;
static uint32_t pts_step90k = 90000u / DCC_ALT111_FPS_DEFAULT;   /* ticks of the 90 kHz clock between two pictures without a time stamp */
static struct dcc_alt111_stats stats;
/* The counters of the session start again with every begin(); what they counted is kept here, so the numbers run over the whole process. */
static struct {
    uint32_t loss_events, oversize_frames, empty_configs, same_configs, max_seen_frame, slices[5], slices_unknown;
    uint32_t keepalive_seen, keepalive_flag_writes;
} carry;

static void fold_session(void)
{
    unsigned i;
    carry.loss_events += session.loss_events;
    carry.oversize_frames += session.oversize_frames;
    carry.empty_configs += session.empty_configs;
    carry.same_configs += session.same_configs;
    if (session.max_seen_frame > carry.max_seen_frame) carry.max_seen_frame = session.max_seen_frame;
    for (i = 0; i < 5u; ++i) carry.slices[i] += session.slices[i];
    carry.slices_unknown += session.slices_unknown;
    carry.keepalive_seen += session.keepalive_seen;
    carry.keepalive_flag_writes += session.keepalive_flag_writes;
}

void dcc_alt111_ingress_set_fps(int fps)
{
    if (fps < 1 || fps > 121) fps = DCC_ALT111_FPS_DEFAULT;
    assumed_fps = fps;
    pts_step90k = dcc_alt111_ticks_per_picture((uint32_t)fps);
}

int dcc_alt111_ingress_fps(void) { return assumed_fps; }

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint64_t source_delta90(uint32_t origin_frac, uint32_t origin_sec,
                               uint32_t frac, uint32_t sec)
{
    uint32_t borrow = frac < origin_frac ? 1u : 0u;
    uint32_t seconds = sec - origin_sec - borrow;
    uint32_t fraction = frac - origin_frac;
    return (uint64_t)seconds * 90000u +
           (((uint64_t)fraction * 90000u + 0x80000000u) >> 32);
}

static uint64_t frame_pts(const struct dcc_screen_header *header)
{
    uint32_t frac = le32(header->params), sec = le32(header->params + 4);
    uint64_t pts;
    if (!frac && !sec) {
        pts = next_pts90k ? next_pts90k : 9000u;
    } else {
        if (!source_have || sec < source_last_sec ||
            (sec == source_last_sec && frac < source_last_frac)) {
            source_origin_frac = frac;
            source_origin_sec = sec;
            pts_origin90k = last_pts90k ? last_pts90k + pts_step90k : 9000u;
            source_have = 1;
        }
        pts = pts_origin90k + source_delta90(source_origin_frac,
                                             source_origin_sec, frac, sec);
        source_last_frac = frac;
        source_last_sec = sec;
    }
    if (pts <= last_pts90k) pts = last_pts90k + 1u;
    last_pts90k = pts;
    next_pts90k = pts + pts_step90k;
    return pts;
}

static int decrypt_frame(uint8_t *bytes, size_t length, void *opaque)
{
    (void)opaque;
    if (!cipher_valid || !ctr_update) return -1;
    return ctr_update(&cipher, bytes, length, bytes);
}

static int on_packet(const struct dcc_screen_header *header, uint8_t *bytes,
                     size_t length, void *opaque)
{
    int result;
    uint32_t before, config_noise;
    (void)opaque;
    if (header->opcode == DCC_SCREEN_VIDEO_FRAME) packet_pts90k = frame_pts(header);
    before = (uint32_t)session.accepted_frames;
    config_noise = session.empty_configs + session.same_configs;
    result = dcc_screen_session_packet(&session, header, bytes, length,
                                       packet_now_ms, packet_pts90k);
    if (result < 0 && header->opcode == DCC_SCREEN_VIDEO_CONFIG && length && length <= 256u) {
        /* beta.23: the first configuration of a connection to the radio was refused in beta.22 (41 bytes, opcode 1; the phone had connected and sent data for the
         * first time). Keep its first bytes for the log, then try it once more as an ENCRYPTED body: the cipher is applied to a COPY of the cipher state; only if
         * that reading is accepted the advanced state is kept (the counter of AES-CTR must follow the stream, whichever packets it covers). */
        uint8_t copy[256];
        union cipher_storage trial;
        size_t i;
        if (!stats.refused_length) {
            for (i = 0; i < length && i < sizeof(stats.refused_bytes); ++i) stats.refused_bytes[i] = bytes[i];
            stats.refused_length = (uint32_t)length;
        }
        dcc_avc_loose(1);   /* the same bytes once more, now tolerating extra bytes after the PPS */
        if (dcc_screen_session_packet(&session, header, bytes, length, packet_now_ms, packet_pts90k) >= 0) { ++stats.config_loose; result = 1; }
        if (result < 0 && cipher_valid && ctr_update) {
            for (i = 0; i < length; ++i) copy[i] = bytes[i];
            memcpy(&trial, &cipher, sizeof(trial));
            if (!ctr_update(&trial, copy, length, copy) &&
                dcc_screen_session_packet(&session, header, copy, length, packet_now_ms, packet_pts90k) >= 0) {
                memcpy(&cipher, &trial, sizeof(cipher));
                ++stats.config_decrypted;
                result = 1;
                for (i = 0; i < length; ++i) bytes[i] = copy[i];
            }
        }
        dcc_avc_loose(0);
        if (result < 0) ++stats.config_refused;
    }
    ++stats.packets;
    if (result < 0) { stats.last_fail_opcode = header->opcode; stats.last_fail_size = (uint32_t)length; }
    switch (header->opcode) {
    case DCC_SCREEN_VIDEO_CONFIG:
        if (result < 0) ++stats.config_errors;
        else if (session.empty_configs + session.same_configs != config_noise) {
            /* a configuration without a body, or the one in force again: the session counted it, nothing is new (and the log is not filled with repeats) */
        } else {
            size_t i, n = length < sizeof(stats.config_bytes) ? length : sizeof(stats.config_bytes);
            ++stats.configs;
            if (length >= 4u) { stats.cfg_profile = bytes[1]; stats.cfg_level = bytes[3]; }
            for (i = 0; i < n; ++i) stats.config_bytes[i] = bytes[i];
            stats.config_length = (uint32_t)n;
        }
        break;
    case DCC_SCREEN_VIDEO_FRAME:
        ++stats.frames;
        if (result < 0) ++stats.frame_errors;
        else if (result == 0) ++stats.dropped;
        else if ((uint32_t)session.accepted_frames != before) {
            ++stats.published;
            if (slot && (slot->flags & DCC_VIDEO_FLAG_IDR)) ++stats.idr;
            stats.last_frame = slot ? slot->length : 0u;
            if (stats.last_frame > stats.max_frame) stats.max_frame = stats.last_frame;
        }
        break;
    case DCC_SCREEN_KEEPALIVE:
    case DCC_SCREEN_FORCE_KEYFRAME:
    case DCC_SCREEN_KEEPALIVE_BODY:
        ++stats.keepalives;
        break;
    default:
        if (result < 0) ++stats.other_errors;
        break;
    }
    return result < 0 ? -1 : 0;
}

void dcc_alt111_ingress_stats(struct dcc_alt111_stats *out)
{
    if (!out) return;
    *out = stats;
    out->need_events = slot ? dcc_video_slot_need_events(slot) : 0u;
    out->need_reasons = slot ? dcc_video_slot_need_reasons(slot) : 0u;
    out->loss_events = carry.loss_events + session.loss_events;
    out->oversize_frames = carry.oversize_frames + session.oversize_frames;
    out->empty_configs = carry.empty_configs + session.empty_configs;
    out->same_configs = carry.same_configs + session.same_configs;
    out->max_seen_frame = carry.max_seen_frame > session.max_seen_frame ? carry.max_seen_frame : session.max_seen_frame;
    out->slices_p = carry.slices[0] + session.slices[0];
    out->slices_b = carry.slices[1] + session.slices[1];
    out->slices_i = carry.slices[2] + session.slices[2];
    out->slices_other = carry.slices[3] + session.slices[3] + carry.slices[4] + session.slices[4];
    out->slices_unknown = carry.slices_unknown + session.slices_unknown;
    out->keepalive_seen = carry.keepalive_seen + session.keepalive_seen;
    out->keepalive_flag_writes = carry.keepalive_flag_writes + session.keepalive_flag_writes;
}

static int map_slot(void)
{
    int fd;
    void *mapping;
    if (slot) return 0;
    fd = open(VIDEO_SLOT_PATH, O_RDWR | O_CREAT, 0666);
    if (fd < 0) return -1;
    if (ftruncate(fd, (off_t)sizeof(struct dcc_video_slot))) {
        close(fd);
        return -1;
    }
    mapping = mmap(NULL, sizeof(struct dcc_video_slot),
                   PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (mapping == MAP_FAILED) return -1;
    slot = (struct dcc_video_slot *)mapping;
    dcc_video_slot_init(slot);
    return 0;
}

/* The history file (dcc_video_gop.h): mapped once, emptied at every begin. Anything that goes wrong leaves gop NULL and counts; the slot is not affected.
 * The RAM switch DCC_GOP_OFF_FILE is looked at here, at the start of every stream: with it present nothing is written. */
static struct dcc_gop *gop_mem;          /* the mapping (kept for the whole process) */
static void map_gop(void)
{
    int fd, off;
    void *mapping;
    gop = NULL;
    stats.gop_mapped = 0;
    off = open(DCC_GOP_OFF_FILE, O_RDONLY);
    if (off >= 0) { close(off); ++stats.gop_off; return; }
    if (!gop_mem) {
        fd = open(DCC_GOP_FILE, O_RDWR | O_CREAT, 0666);
        if (fd < 0) { ++stats.gop_map_fail; return; }
        if (ftruncate(fd, (off_t)sizeof(struct dcc_gop))) { close(fd); ++stats.gop_map_fail; return; }
        mapping = mmap(NULL, sizeof(struct dcc_gop), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        if (mapping == MAP_FAILED) { ++stats.gop_map_fail; return; }
        gop_mem = (struct dcc_gop *)mapping;
        dcc_gop_init(gop_mem);
    } else {
        dcc_gop_reset(gop_mem);
    }
    gop = gop_mem;
    stats.gop_mapped = 1;
}

/* The last units one by one (dcc_recent.h), emptied at every begin; anything that goes wrong leaves it out, the slot is not affected. */
static struct dcc_recent *recent;
static void map_recent(void)
{
    int fd;
    void *mapping;
    if (!recent) {
        fd = open(DCC_RECENT_FILE, O_RDWR | O_CREAT, 0666);
        if (fd < 0) return;
        if (ftruncate(fd, (off_t)sizeof(struct dcc_recent))) { close(fd); return; }
        mapping = mmap(NULL, sizeof(struct dcc_recent), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        close(fd);
        if (mapping == MAP_FAILED) return;
        recent = (struct dcc_recent *)mapping;
    }
    dcc_recent_init(recent);
}

/* AID2 build: one key frame as a file (the colour test, dcc_colour.h) */
static const char *volatile picture_path;
static volatile uint32_t picture_count;
void dcc_alt111_ingress_picture(const char *path) { picture_path = path; }
uint32_t dcc_alt111_ingress_pictures(void) { return picture_count; }
static void picture_write(const uint8_t *au, size_t length)
{
    const char *path = picture_path;
    int fd = path ? open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666) : -1;
    int whole;
    picture_path = NULL;
    if (fd < 0) return;
    whole = write(fd, au, length) == (ssize_t)length;
    close(fd);
    if (whole) ++picture_count;
}

/* What reaches the slot also goes into the history (called by the screen session right after the publish). */
static void gop_tap(void *opaque, int event, const uint8_t *au, size_t length, uint64_t pts90k, uint32_t flags, uint32_t slot_seq)
{
    int r;
    (void)opaque;
    if (recent && event == DCC_SCREEN_TAP_UNIT) dcc_recent_put(recent, au, length, flags, slot_seq);
    if (picture_path && event == DCC_SCREEN_TAP_UNIT && (flags & DCC_VIDEO_FLAG_IDR)) picture_write(au, length);
    if (!gop) return;
    if (event == DCC_SCREEN_TAP_STOP) { dcc_gop_reset(gop); ++stats.gop_resets; return; }
    if (event != DCC_SCREEN_TAP_UNIT) return;
    r = dcc_gop_append(gop, au, length, pts90k, flags, slot_seq);
    if (r == 0) {
        ++stats.gop_appended;
        if (flags & DCC_VIDEO_FLAG_IDR) ++stats.gop_restarts;
        if (gop->count > stats.gop_entries_max) stats.gop_entries_max = gop->count;
        if (gop->used > stats.gop_bytes_max) stats.gop_bytes_max = gop->used;
    } else if (r == 1) ++stats.gop_broken;
    else if (r == 2) ++stats.gop_skipped;
    else ++stats.gop_errors;
}

/* Why the last begin failed (bit mask, 0 = it did not fail): 1 bad arguments, 2 slot file could not be mapped, 4/8/16/32 the functions
 * AirPlay_DeriveAESKeySHA512ForScreen / AES_CTR_Init / AES_CTR_Update / AES_CTR_Final were not found, 64 the cipher refused its start. */
static uint32_t last_error;

uint32_t dcc_alt111_ingress_last_error(void) { return last_error; }

/* beta.19: the radio's dlsym(RTLD_DEFAULT) does not see the symbols of libAirPlay.so (measured in beta.17/18: the hook targets were found
 * only through the handle of the main program, hook_resolve_via=1; here the same lookup failed and the receiver never started, reason 3).
 * dcc_airplay_find asks RTLD_DEFAULT, then the main handle, then the named library. */
static int resolve_crypto(void)
{
    uint32_t missing = 0;
    derive_key = (derive_fn)dcc_airplay_find("libAirPlay.so", "AirPlay_DeriveAESKeySHA512ForScreen", NULL);
    ctr_init = (ctr_init_fn)dcc_airplay_find("libAirPlaySupport.so", "AES_CTR_Init", NULL);
    ctr_update = (ctr_update_fn)dcc_airplay_find("libAirPlaySupport.so", "AES_CTR_Update", NULL);
    ctr_final = (ctr_final_fn)dcc_airplay_find("libAirPlaySupport.so", "AES_CTR_Final", NULL);
    if (!derive_key) missing |= 4u;
    if (!ctr_init) missing |= 8u;
    if (!ctr_update) missing |= 16u;
    if (!ctr_final) missing |= 32u;
    if (missing) { last_error |= missing; return -1; }
    return 0;
}

int dcc_alt111_ingress_begin(const uint8_t master_key[16],
                             uint64_t stream_connection_id)
{
    uint8_t key[16], iv[16];
    last_error = 0;
    if (!master_key || !stream_connection_id) { last_error = 1u; return -1; }
    if (map_slot()) { last_error = 2u; return -1; }
    if (resolve_crypto()) return -1;
    dcc_alt111_ingress_stop();
    derive_key(master_key, 16, stream_connection_id, key, iv);
    memset(&cipher, 0, sizeof(cipher));
    if (ctr_init(&cipher, key, iv)) {
        last_error = 64u;
        memset(key, 0, sizeof(key));
        memset(iv, 0, sizeof(iv));
        return -1;
    }
    memset(key, 0, sizeof(key));
    memset(iv, 0, sizeof(iv));
    cipher_valid = 1;
    ++stats.begins;
    fold_session();
    dcc_screen_session_init(&session, slot, annexb, sizeof(annexb),
                            decrypt_frame, NULL, 2000u);
    map_gop();
    map_recent();
    session.tap = gop_tap;
    session.tap_opaque = NULL;
    dcc_screen_parser_init(&parser, body, sizeof(body), on_packet, NULL);
    next_pts90k = 0;
    last_pts90k = pts_origin90k = 0;
    source_have = 0;
    return 0;
}

int dcc_alt111_ingress_feed(const uint8_t *bytes, size_t length,
                            uint64_t now_ms, uint64_t first_pts90k)
{
    if (!cipher_valid) return -1;
    packet_now_ms = now_ms;
    if (!next_pts90k) next_pts90k = first_pts90k ? first_pts90k : 9000u;
    packet_pts90k = next_pts90k;
    ++stats.feeds;
    stats.fed_bytes += (uint32_t)length;
    if (dcc_screen_parser_feed(&parser, bytes, length)) { ++stats.feed_errors; return -1; }
    return 0;
}

int dcc_alt111_ingress_poll(uint64_t now_ms)
{
    if (!cipher_valid) return 0;
    return dcc_screen_session_poll(&session, now_ms);
}

void dcc_alt111_ingress_stop(void)
{
    if (slot) dcc_screen_session_stop(&session);
    if (cipher_valid && ctr_final) ctr_final(&cipher);
    memset(&cipher, 0, sizeof(cipher));
    cipher_valid = 0;
    next_pts90k = 0;
    last_pts90k = pts_origin90k = 0;
    source_have = 0;
    dcc_screen_parser_reset(&parser);
}
