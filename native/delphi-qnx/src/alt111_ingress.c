#include "dcc_alt111_ingress.h"
#include "dcc_qnx.h"
#include "dcc_screen.h"
#include "dcc_screen_session.h"

#define VIDEO_SLOT_PATH "/dev/shmem/mst2_eu_alt111"

typedef void (*derive_fn)(const void *, size_t, uint64_t, uint8_t *, uint8_t *);
typedef int (*ctr_init_fn)(void *, const uint8_t *, const uint8_t *);
typedef int (*ctr_update_fn)(void *, const void *, size_t, void *);
typedef void (*ctr_final_fn)(void *);

union cipher_storage { uint64_t align; uint8_t bytes[512]; };

static struct dcc_video_slot *slot;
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
static struct dcc_alt111_stats stats;
/* The counters of the session start again with every begin(); what they counted is kept here, so the numbers run over the whole process. */
static struct {
    uint32_t loss_events, oversize_frames, empty_configs, same_configs, max_seen_frame, slices[5], slices_unknown;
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
}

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
            pts_origin90k = last_pts90k ? last_pts90k + 3000u : 9000u;
            source_have = 1;
        }
        pts = pts_origin90k + source_delta90(source_origin_frac,
                                             source_origin_sec, frac, sec);
        source_last_frac = frac;
        source_last_sec = sec;
    }
    if (pts <= last_pts90k) pts = last_pts90k + 1u;
    last_pts90k = pts;
    next_pts90k = pts + 3000u;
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

static int resolve_crypto(void)
{
    derive_key = (derive_fn)dlsym(RTLD_DEFAULT,
                                  "AirPlay_DeriveAESKeySHA512ForScreen");
    ctr_init = (ctr_init_fn)dlsym(RTLD_DEFAULT, "AES_CTR_Init");
    ctr_update = (ctr_update_fn)dlsym(RTLD_DEFAULT, "AES_CTR_Update");
    ctr_final = (ctr_final_fn)dlsym(RTLD_DEFAULT, "AES_CTR_Final");
    return derive_key && ctr_init && ctr_update && ctr_final ? 0 : -1;
}

int dcc_alt111_ingress_begin(const uint8_t master_key[16],
                             uint64_t stream_connection_id)
{
    uint8_t key[16], iv[16];
    if (!master_key || !stream_connection_id || map_slot() || resolve_crypto())
        return -1;
    dcc_alt111_ingress_stop();
    derive_key(master_key, 16, stream_connection_id, key, iv);
    memset(&cipher, 0, sizeof(cipher));
    if (ctr_init(&cipher, key, iv)) {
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
