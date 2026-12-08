#include "dcc_tsf.h"
#include <string.h>

#define PAYLOAD 184u
#define NULL_PID 0x1fffu
#define PES_HEADER_MAX 19u

static uint32_t crc32_mpeg(const uint8_t *p, size_t n)
{
    uint32_t crc = 0xffffffffu;
    size_t i;
    unsigned bit;
    for (i = 0; i < n; ++i) {
        crc ^= (uint32_t)p[i] << 24;
        for (bit = 0; bit < 8; ++bit)
            crc = (crc & 0x80000000u) ? (crc << 1) ^ 0x04c11db7u : crc << 1;
    }
    return crc;
}

static void put_crc(uint8_t *section, size_t n)
{
    uint32_t crc = crc32_mpeg(section, n);
    section[n] = (uint8_t)(crc >> 24);
    section[n + 1] = (uint8_t)(crc >> 16);
    section[n + 2] = (uint8_t)(crc >> 8);
    section[n + 3] = (uint8_t)crc;
}

void dcc_tsf_default_cfg(struct dcc_tsf_cfg *cfg)
{
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    cfg->pat_pid = 0x0000u;
    cfg->pmt_pid = 0x0010u;
    cfg->pcr_pid = 0x1000u;
    cfg->video_pid = 0x0011u;
    cfg->block_packets = 34u;
    cfg->pes_dts = 1u;
    cfg->key_rai = 0u;
    cfg->psi_repeat = 0u;
    cfg->block_ms = 13u;
    cfg->lead_90k = 28800u;
    cfg->have_tables = 0u;
    cfg->pmt_descriptors = 1u;
    cfg->avc_profile = 0u;
}

int dcc_tsf_check_cfg(const struct dcc_tsf_cfg *c)
{
    if (!c) return -1;
    if (c->block_packets < 4u || c->block_packets > DCC_TSF_MAX_BLOCK_PACKETS) return -1;
    if (c->block_ms < 1u || c->block_ms > 100u) return -1;
    if (c->pmt_pid > 0x1ffeu || c->pcr_pid > 0x1ffeu || c->video_pid > 0x1ffeu || c->pat_pid > 0x1ffeu) return -1;
    if (!c->pcr_pid || c->pcr_pid == c->video_pid || c->pcr_pid == c->pmt_pid || c->pcr_pid == c->pat_pid) return -1;
    if (!c->video_pid || c->video_pid == c->pmt_pid || c->video_pid == c->pat_pid) return -1;
    if (!c->pmt_pid || c->pmt_pid == c->pat_pid) return -1;
    if (c->lead_90k > 450000u) return -1;   /* 5 s */
    if (c->psi_repeat > 250u) return -1;
    if (c->have_tables && (c->pat[0] != 0x47 || c->pmt[0] != 0x47)) return -1;
    return 0;
}

static void packet_header(uint8_t *p, uint16_t pid, int pusi, unsigned control, unsigned cc)
{
    memset(p, 0xff, DCC_TSF_PACKET);
    p[0] = 0x47;
    p[1] = (uint8_t)(((pid >> 8) & 0x1fu) | (pusi ? 0x40u : 0u));
    p[2] = (uint8_t)pid;
    p[3] = (uint8_t)((control << 4) | (cc & 0x0fu));
}

static void build_pat(const struct dcc_tsf *t, uint8_t *out, unsigned cc)
{
    uint8_t s[16] = {0x00,0xb0,0x0d,0x00,0x01,0xc1,0x00,0x00, 0x00,0x01,0xe0,0x10, 0,0,0,0};
    s[10] = (uint8_t)(0xe0u | ((t->cfg.pmt_pid >> 8) & 0x1fu));
    s[11] = (uint8_t)t->cfg.pmt_pid;
    put_crc(s, 12);
    packet_header(out, t->cfg.pat_pid, 1, 1u, cc);
    out[4] = 0;
    memcpy(out + 5, s, sizeof(s));
}

static void build_pmt(const struct dcc_tsf *t, uint8_t *out, unsigned cc)
{
    uint8_t s[40];
    size_t n = 0, section_length;
    unsigned info = t->cfg.pmt_descriptors && t->cfg.avc_profile ? 6u : 0u;
    s[n++] = 0x02;
    s[n++] = 0xb0; s[n++] = 0;               /* section length, set below */
    s[n++] = 0x00; s[n++] = 0x01;            /* program number */
    s[n++] = 0xc1; s[n++] = 0x00; s[n++] = 0x00;
    s[n++] = (uint8_t)(0xe0u | ((t->cfg.pcr_pid >> 8) & 0x1fu)); s[n++] = (uint8_t)t->cfg.pcr_pid;
    s[n++] = 0xf0; s[n++] = 0x00;            /* program info length 0 */
    s[n++] = 0x1b;                           /* H.264 */
    s[n++] = (uint8_t)(0xe0u | ((t->cfg.video_pid >> 8) & 0x1fu)); s[n++] = (uint8_t)t->cfg.video_pid;
    s[n++] = (uint8_t)(0xf0u | (info >> 8)); s[n++] = (uint8_t)info;
    if (info) {                              /* AVC video descriptor: the profile, constraints and level of the stream's own SPS */
        s[n++] = 0x28; s[n++] = 0x04;
        s[n++] = t->cfg.avc_profile; s[n++] = t->cfg.avc_compat; s[n++] = t->cfg.avc_level; s[n++] = 0x3f;
    }
    section_length = n - 3u + 4u;
    s[1] = (uint8_t)(0xb0u | ((section_length >> 8) & 0x0fu));
    s[2] = (uint8_t)section_length;
    put_crc(s, n);
    n += 4u;
    packet_header(out, t->cfg.pmt_pid, 1, 1u, cc);
    out[4] = 0;
    memcpy(out + 5, s, n);
}

static void encode_ts(uint8_t out[5], unsigned prefix, uint64_t value)
{
    value &= 0x1ffffffffull;
    out[0] = (uint8_t)((prefix << 4) | (((value >> 30) & 7u) << 1) | 1u);
    out[1] = (uint8_t)(value >> 22);
    out[2] = (uint8_t)(1u | (((value >> 15) & 0x7fu) << 1));
    out[3] = (uint8_t)(value >> 7);
    out[4] = (uint8_t)(1u | ((value & 0x7fu) << 1));
}

static void build_pcr(const struct dcc_tsf *t, uint8_t *out)
{
    uint64_t base = t->clock90 & 0x1ffffffffull;
    packet_header(out, t->cfg.pcr_pid, 0, 2u, 0u);   /* adaptation field only; the counter of such a packet does not advance */
    out[4] = 183u;
    out[5] = 0x10u;
    out[6] = (uint8_t)(base >> 25);
    out[7] = (uint8_t)(base >> 17);
    out[8] = (uint8_t)(base >> 9);
    out[9] = (uint8_t)(base >> 1);
    out[10] = (uint8_t)(((base & 1u) << 7) | 0x7eu);   /* extension 0: the block step is a whole number of 90 kHz ticks */
    out[11] = 0;
}

static void build_null(uint8_t *out)
{
    packet_header(out, NULL_PID, 0, 1u, 0u);
}

int dcc_tsf_start(struct dcc_tsf *t, const struct dcc_tsf_cfg *cfg)
{
    if (!t || dcc_tsf_check_cfg(cfg)) return -1;
    memset(&t->stats, 0, sizeof(t->stats));
    t->cfg = *cfg;
    t->head = t->count = 0;
    t->cc_pat = t->cc_pmt = t->cc_video = 0;
    t->started = 0;
    t->blocks_since_psi = 0;
    t->clock90 = 0x100000u;
    t->last_pts = 0;
    t->sent_pts = 0;
    return 0;
}

uint64_t dcc_tsf_clock90(const struct dcc_tsf *t) { return t ? t->clock90 : 0u; }
uint32_t dcc_tsf_queued(const struct dcc_tsf *t) { return t ? t->count : 0u; }

static uint8_t *slot_at(struct dcc_tsf *t, uint32_t index)
{
    uint32_t at = t->head + index;
    if (at >= DCC_TSF_QUEUE_PACKETS) at -= DCC_TSF_QUEUE_PACKETS;
    return t->queue[at];
}

/* The packets that were queued but never left had taken counter values; give them back (the counter is 4 bits wide). Their access units had taken
 * time stamps as well: the next one goes on from the last access unit the receiver has seen the start of. */
static void give_back_counters(struct dcc_tsf *t, uint32_t dropped)
{
    t->cc_video = (uint8_t)((t->cc_video + 16u - (dropped & 15u)) & 0x0fu);
    if (dropped) t->last_pts = t->sent_pts;
}

static uint64_t decode_ts(const uint8_t *b)
{
    return ((uint64_t)((b[0] >> 1) & 7u) << 30) | ((uint64_t)b[1] << 22) | ((uint64_t)(b[2] >> 1) << 15) | ((uint64_t)b[3] << 7) | (uint64_t)(b[4] >> 1);
}

void dcc_tsf_flush(struct dcc_tsf *t)
{
    if (!t) return;
    give_back_counters(t, t->count);
    t->head = t->count = 0;
}

uint32_t dcc_tsf_drop_waiting(struct dcc_tsf *t)
{
    uint32_t keep = 0, dropped;
    if (!t || !t->count) return 0;
    if (!(slot_at(t, 0)[1] & 0x40u)) {   /* the head packet continues an access unit: part of it has left already, finish it */
        keep = 1;
        while (keep < t->count && !(slot_at(t, keep)[1] & 0x40u)) ++keep;
    }
    dropped = t->count - keep;
    give_back_counters(t, dropped);
    t->count = keep;
    if (!keep) t->head = 0;
    return dropped;
}

/* whole blocks the packets queued now take to leave (rounded up), by repeated subtraction: no division by a variable */
static uint32_t blocks_for(const struct dcc_tsf *t, uint32_t packets)
{
    uint32_t per = (uint32_t)t->cfg.block_packets - 1u, blocks = 0;
    while (packets > per) { packets -= per; ++blocks; }
    return blocks + (packets ? 1u : 0u);
}

int dcc_tsf_push_au(struct dcc_tsf *t, const uint8_t *au, size_t length, int key)
{
    uint8_t header[PES_HEADER_MAX];
    size_t hlen = 0, total, first_capacity, packets, apos = 0, hpos = 0;
    uint64_t pts, minimum;
    int first = 1, rai;
    if (!t || !au || !length || length > 0x00ffffffu || t->cfg.block_packets < 4u) return -1;
    rai = key && t->cfg.key_rai;
    pts = t->clock90 + (uint64_t)blocks_for(t, t->count) * (uint64_t)t->cfg.block_ms * 90u + t->cfg.lead_90k;
    minimum = t->last_pts + 1u;
    if (pts < minimum) pts = minimum;
    header[hlen++] = 0; header[hlen++] = 0; header[hlen++] = 1; header[hlen++] = 0xe0;
    {
        size_t optional = t->cfg.pes_dts ? 10u : 5u, pes = 3u + optional + length;
        if (pes > 0xffffu) pes = 0;            /* unbounded video PES */
        header[hlen++] = (uint8_t)(pes >> 8); header[hlen++] = (uint8_t)pes;
        header[hlen++] = 0x80u;
        header[hlen++] = t->cfg.pes_dts ? 0xc0u : 0x80u;
        header[hlen++] = (uint8_t)optional;
        encode_ts(header + hlen, t->cfg.pes_dts ? 3u : 2u, pts); hlen += 5u;
        if (t->cfg.pes_dts) { encode_ts(header + hlen, 1u, pts); hlen += 5u; }
    }
    total = hlen + length;
    first_capacity = PAYLOAD - (rai ? 2u : 0u);
    packets = total <= first_capacity ? 1u : 1u + (total - first_capacity + (PAYLOAD - 1u)) / PAYLOAD;
    if (packets > DCC_TSF_QUEUE_PACKETS || t->count + packets > DCC_TSF_QUEUE_PACKETS) { ++t->stats.overflows; return -2; }
    {
        size_t remaining = total;
        uint32_t index = t->count;
        while (remaining) {
            uint8_t *p = slot_at(t, index++);
            size_t capacity = PAYLOAD, fill = 0, at;
            packet_header(p, t->cfg.video_pid, first, 1u, t->cc_video);
            t->cc_video = (uint8_t)((t->cc_video + 1u) & 0x0fu);
            if (first && rai) { fill = 2u; capacity -= 2u; }   /* adaptation field: length byte + flags (random access indicator) */
            if (remaining < capacity) { fill += capacity - remaining; capacity = remaining; }   /* stuffing in the adaptation field */
            if (fill) {
                p[3] = (uint8_t)((p[3] & 0x0fu) | (3u << 4));
                p[4] = (uint8_t)(fill - 1u);
                if (fill >= 2u) p[5] = (first && rai) ? 0x40u : 0x00u;   /* the rest of the field stays 0xff */
            }
            at = 4u + fill;
            while (capacity && hpos < hlen) { p[at++] = header[hpos++]; --capacity; --remaining; }
            while (capacity && apos < length) { p[at++] = au[apos++]; --capacity; --remaining; }
            first = 0;
        }
        t->count += (uint32_t)packets;
    }
    t->last_pts = pts;
    ++t->stats.aus;
    if (key) ++t->stats.key_aus;
    if (packets > t->stats.max_au_packets) t->stats.max_au_packets = (uint32_t)packets;
    if (t->count > t->stats.max_queue) t->stats.max_queue = t->count;
    return 0;
}

unsigned dcc_tsf_next_block(struct dcc_tsf *t, uint8_t *out)
{
    unsigned used = 0, video = 0, capacity;
    if (!t || !out) return 0;
    capacity = t->cfg.block_packets;
    build_pcr(t, out + used * DCC_TSF_PACKET); ++used;
    if (!t->started || (t->cfg.psi_repeat && t->blocks_since_psi >= t->cfg.psi_repeat)) {
        uint8_t *pat = out + used * DCC_TSF_PACKET;
        uint8_t *pmt = out + (used + 1u) * DCC_TSF_PACKET;
        if (t->cfg.have_tables) {
            memcpy(pat, t->cfg.pat, DCC_TSF_PACKET);
            memcpy(pmt, t->cfg.pmt, DCC_TSF_PACKET);
            pat[3] = (uint8_t)((pat[3] & 0xf0u) | (t->cc_pat & 0x0fu));
            pmt[3] = (uint8_t)((pmt[3] & 0xf0u) | (t->cc_pmt & 0x0fu));
        } else {
            build_pat(t, pat, t->cc_pat);
            build_pmt(t, pmt, t->cc_pmt);
        }
        t->cc_pat = (uint8_t)((t->cc_pat + 1u) & 0x0fu);
        t->cc_pmt = (uint8_t)((t->cc_pmt + 1u) & 0x0fu);
        used += 2u;
        t->blocks_since_psi = 0;
    }
    while (used < capacity && t->count) {
        const uint8_t *packet = t->queue[t->head];
        if (packet[1] & 0x40u) {   /* the first packet of an access unit: its PES header holds the time stamp (after the adaptation field, if any) */
            unsigned at = (packet[3] & 0x20u) ? 5u + packet[4] : 4u;
            if (at + 14u <= DCC_TSF_PACKET) t->sent_pts = decode_ts(packet + at + 9u);
        }
        memcpy(out + used * DCC_TSF_PACKET, packet, DCC_TSF_PACKET);
        if (++t->head >= DCC_TSF_QUEUE_PACKETS) t->head = 0;
        --t->count;
        ++used; ++video;
    }
    while (used < capacity) { build_null(out + used * DCC_TSF_PACKET); ++used; ++t->stats.null_packets; }
    t->started = 1;
    ++t->blocks_since_psi;
    t->clock90 += (uint64_t)t->cfg.block_ms * 90u;
    ++t->stats.blocks;
    t->stats.video_packets += video;
    return video;
}
