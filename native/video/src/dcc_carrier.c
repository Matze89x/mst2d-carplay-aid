#include "dcc_carrier.h"
#include "dcc_sps.h"
#include <string.h>

#define NULL_PID 0x1fffu
#define PAYLOAD 184u
#define MASK33 0x1ffffffffull
#define PROF_NONE 0xffu
#define OUT_CAP (DCC_CAR_OUT_PACKETS * DCC_CAR_PACKET)
#define CHUNK_BYTES (DCC_CAR_CHUNK_PACKETS * DCC_CAR_PACKET)
#define QUEUE_BYTES (DCC_CAR_QUEUE_MAX * DCC_CAR_PACKET)
#define LOCK_RUN 4u

static void barrier(void) { __sync_synchronize(); }

/* signed age of a time stamp: a time stamp a few ms in the future (another thread read the clock later) is not "very old" */
static int32_t age(uint32_t now, uint32_t then) { return (int32_t)(now - then); }

uint32_t dcc_car_crc32(const uint8_t *p, size_t n)
{
    uint32_t crc = 0xffffffffu;
    size_t i;
    unsigned bit;
    for (i = 0; i < n; ++i) {
        crc ^= (uint32_t)p[i] << 24;
        for (bit = 0; bit < 8; ++bit) crc = (crc & 0x80000000u) ? (crc << 1) ^ 0x04c11db7u : crc << 1;
    }
    return crc;
}

static uint64_t ts_decode(const uint8_t *b)
{
    return ((uint64_t)((b[0] >> 1) & 7u) << 30) | ((uint64_t)b[1] << 22) | ((uint64_t)(b[2] >> 1) << 15) | ((uint64_t)b[3] << 7) | (uint64_t)(b[4] >> 1);
}

static void ts_encode(uint8_t out[5], unsigned prefix, uint64_t value)
{
    value &= MASK33;
    out[0] = (uint8_t)((prefix << 4) | (((value >> 30) & 7u) << 1) | 1u);
    out[1] = (uint8_t)(value >> 22);
    out[2] = (uint8_t)(1u | (((value >> 15) & 0x7fu) << 1));
    out[3] = (uint8_t)(value >> 7);
    out[4] = (uint8_t)(1u | ((value & 0x7fu) << 1));
}

/* a - b of two 33-bit time stamps in ms, as a signed number (modular difference read as signed; clamped) */
static int32_t ts_diff_ms(uint64_t a, uint64_t b)
{
    uint64_t x = (a - b) & MASK33;
    int neg = (x & 0x100000000ull) != 0;
    uint64_t mag = neg ? (0x200000000ull - x) : x;
    uint32_t ms90 = (uint32_t)(mag > 0x7fffffffull ? 0x7fffffffull : mag) / 90u;
    return neg ? -(int32_t)ms90 : (int32_t)ms90;
}

unsigned dcc_car_backlog_out(const struct dcc_car *c) { return c ? (c->out_w - c->out_r) / DCC_CAR_PACKET : 0u; }
unsigned dcc_car_backlog_ring(const struct dcc_car *c) { return c ? c->tail - c->head : 0u; }

void dcc_car_init(struct dcc_car *c)
{
    if (!c) return;
    memset(c, 0, offsetof(struct dcc_car, meta));   /* control words and counters only: the arrays after them stay untouched */
    c->cur_prof = PROF_NONE;
    c->want_key = 1;
    c->synced = 1;
    c->pmt_gen = 1;
}

/* ====================================================================================================================================== */
/* controller / phone side                                                                                                                */
/* ====================================================================================================================================== */

void dcc_car_set_enabled(struct dcc_car *c, int on) { if (c) c->enabled = on ? 1u : 0u; }

void dcc_car_heartbeat(struct dcc_car *c, uint32_t ms)
{
    if (!c) return;
    c->ctrl_ms = ms;
    barrier();
    c->ctrl_seen = 1;
}

void dcc_car_note_au(struct dcc_car *c, uint32_t ms)
{
    if (!c) return;
    c->src_ms = ms;
    c->src_seen = 1;
}

void dcc_car_note_alive(struct dcc_car *c, uint32_t ms)
{
    if (!c) return;
    c->alive_ms = ms;
    barrier();
    c->alive_seen = 1;
    ++c->stats.alive_notes;
}

void dcc_car_session_begin(struct dcc_car *c, uint32_t ms)
{
    if (!c) return;
    c->flush_mark = c->tail;     /* what is queued now belongs to an earlier session */
    barrier();
    c->flush_gen = c->flush_gen + 1u;
    c->want_key = 1;
    c->last_pts_valid = 0;
    c->src_ms = ms;
    c->src_seen = 1;
    barrier();
    c->src_active = 1;
}

void dcc_car_session_end(struct dcc_car *c)
{
    if (!c) return;
    c->src_active = 0;
    barrier();
    c->stop_gen = c->stop_gen + 1u;
    c->want_key = 1;
}

/* index of the NAL header byte of the first NAL unit of the given type in the first bytes of the access unit, or (size_t)-1 */
static size_t find_nal(const uint8_t *au, size_t n, unsigned type)
{
    size_t limit = n < DCC_CAR_SPS_SCAN ? n : DCC_CAR_SPS_SCAN, i;
    for (i = 0; i + 3 < limit; ++i)
        if (au[i] == 0 && au[i + 1] == 0 && au[i + 2] == 1 && (au[i + 3] & 0x1fu) == type) return i + 3;
    return (size_t)-1;
}

static uint32_t nal_hash(const uint8_t *au, size_t n, size_t at, size_t max, uint32_t hash)
{
    size_t i = at, end = n < at + max ? n : at + max;
    while (i < end) {
        if (i > at && i + 2 < n && au[i] == 0 && au[i + 1] == 0 && au[i + 2] <= 1) break;   /* the next start code */
        hash ^= au[i];
        hash *= 16777619u;
        ++i;
    }
    return hash;
}

static uint8_t profile_index(struct dcc_car *c, uint8_t profile, uint8_t compat, uint8_t level)
{
    unsigned i;
    for (i = 0; i < DCC_CAR_PROFILES; ++i)
        if (c->prof[i].used && c->prof[i].profile == profile && c->prof[i].compat == compat && c->prof[i].level == level) return (uint8_t)i;
    for (i = 0; i < DCC_CAR_PROFILES; ++i)
        if (!c->prof[i].used) break;
    if (i >= DCC_CAR_PROFILES) i = DCC_CAR_PROFILES - 1u;   /* a full table: the last entry is replaced (a reader copies the values when it starts) */
    c->prof[i].profile = profile; c->prof[i].compat = compat; c->prof[i].level = level; c->prof[i].used = 1;
    memset(&c->prof[i].sps, 0, sizeof(c->prof[i].sps));
    return (uint8_t)i;
}

/* beta.25 (diagnosis only): the size of the picture the SPS describes, read from the bytes this function holds anyway. Nothing depends on it. */
static void note_sps_size(struct dcc_car *c, const uint8_t *au, size_t length, size_t sps, uint8_t prof)
{
    struct dcc_sps_info info;
    size_t end = sps + 1u, limit = length < sps + 1u + DCC_SPS_MAX_BYTES ? length : sps + 1u + DCC_SPS_MAX_BYTES;
    while (end + 2u < limit && !(au[end] == 0 && au[end + 1u] == 0 && au[end + 2u] <= 1u)) ++end;   /* the SPS ends at the next start code */
    if (end + 2u >= limit) end = limit;
    if (dcc_sps_parse(au + sps, end - sps, &info) == 0) {
        unsigned i;
        c->stats.sps_width = info.width; c->stats.sps_height = info.height;
        c->stats.sps_num_ref = info.max_num_ref_frames;
        for (i = 0; i < 4u; ++i) c->stats.sps_crop[i] = info.crop[i];
        if (prof < DCC_CAR_PROFILES) {   /* beta.26: kept with the profile entry, so that the start of TAKEOVER can tell what the picture that starts looks like */
            struct dcc_car_sps_diag *d = &c->prof[prof].sps;
            d->width = (uint16_t)(info.width > 0xffffu ? 0xffffu : info.width);
            d->height = (uint16_t)(info.height > 0xffffu ? 0xffffu : info.height);
            for (i = 0; i < 4u; ++i) d->crop[i] = info.crop[i];
            d->num_ref = info.max_num_ref_frames;
            d->valid = 1;
        }
    } else ++c->stats.sps_unreadable;
}

int dcc_car_push_au(struct dcc_car *c, const uint8_t *au, size_t length, uint64_t pts90k, int key, uint32_t ms)
{
    uint8_t header[DCC_CAR_PES_HEADER], prof;
    size_t total, pk, i, hpos = 0, apos = 0, remaining, sps;
    uint32_t tail, occ;
    if (!c) return -1;
    if (!au || !length || length > DCC_CAR_AU_MAX) { ++c->stats.au_invalid; return -1; }
    c->src_ms = ms;
    c->src_seen = 1;
    ++c->stats.au_in;
    if (key) ++c->stats.au_key;
    if (!key && c->want_key) { ++c->stats.au_waiting; return -3; }
    total = DCC_CAR_PES_HEADER + length;
    pk = (total + (PAYLOAD - 1u)) / PAYLOAD;
    if (pk > DCC_CAR_RING_LIMIT) {
        ++c->stats.au_refused_big;
        c->dropped = c->dropped + 1u;
        c->want_key = 1;
        return -2;
    }
    tail = c->tail;
    occ = tail - c->head;
    if (occ + (uint32_t)pk > DCC_CAR_RING_LIMIT) {   /* beta.26: only a unit that does not fit into the ring is refused; a backlog above DCC_CAR_QUEUE_MAX is dealt with at the output */
        ++c->stats.au_refused_full;
        c->dropped = c->dropped + 1u;
        c->want_key = 1;
        return -2;
    }
    prof = c->cur_prof;
    sps = find_nal(au, length, 7);
    if (sps != (size_t)-1 && sps + 3 < length) {
        size_t pps = find_nal(au, length, 8);
        uint32_t hash = nal_hash(au, length, sps, 64u, 2166136261u);
        if (pps != (size_t)-1) hash = nal_hash(au, length, pps, 32u, hash);
        /* beta.26: the profile index only changes when this SPS really names another profile / constraint flags / level than the one in use; a unit without an SPS keeps the last index */
        if (c->cur_prof < DCC_CAR_PROFILES && c->prof[c->cur_prof].used && c->prof[c->cur_prof].profile == au[sps + 1] &&
            c->prof[c->cur_prof].compat == au[sps + 2] && c->prof[c->cur_prof].level == au[sps + 3]) prof = c->cur_prof;
        else {
            prof = profile_index(c, au[sps + 1], au[sps + 2], au[sps + 3]);
            if (c->cur_prof != PROF_NONE && prof != c->cur_prof) ++c->stats.profile_switches;
        }
        c->cur_prof = prof;
        note_sps_size(c, au, length, sps, prof);
        if (hash != c->cfg_hash || !c->stats.cfg_gen) { c->cfg_hash = hash; ++c->stats.cfg_gen; }
        ++c->stats.sps_found;
    } else if (key) ++c->stats.sps_missing;
    if (c->last_pts_valid && pts90k <= c->last_pts) pts90k = c->last_pts + 1u;   /* the clock of the PES never stands still or runs back inside a session */
    c->last_pts = pts90k;
    c->last_pts_valid = 1;
    header[0] = 0; header[1] = 0; header[2] = 1; header[3] = 0xe0;
    header[4] = 0; header[5] = 0;            /* PES length 0: unbounded */
    header[6] = 0x80; header[7] = 0xc0; header[8] = 10;
    ts_encode(header + 9, 3, pts90k);
    ts_encode(header + 14, 1, pts90k);       /* DTS = PTS */
    remaining = total;
    for (i = 0; i < pk; ++i) {
        uint8_t *p = c->ring[(tail + (uint32_t)i) & DCC_CAR_RING_MASK];
        struct dcc_car_meta *m = &c->meta[(tail + (uint32_t)i) & DCC_CAR_RING_MASK];
        size_t cap = PAYLOAD, fill = 0, at, n;
        p[0] = 0x47;
        p[1] = (uint8_t)(i == 0 ? 0x40u : 0u);
        p[2] = 0x11;                          /* the PID is the factory's: the write path sets it */
        p[3] = 0x10;
        if (remaining < cap) {               /* the last packet: stuffing in an adaptation field */
            fill = cap - remaining;
            cap = remaining;
            p[3] = 0x30;
            p[4] = (uint8_t)(fill - 1u);
            if (fill >= 2u) { p[5] = 0; memset(p + 6, 0xff, fill - 2u); }
        }
        at = 4u + fill;
        while (cap && hpos < DCC_CAR_PES_HEADER) { p[at++] = header[hpos++]; --cap; --remaining; }
        n = length - apos;
        if (n > cap) n = cap;
        if (n) { memcpy(p + at, au + apos, n); apos += n; remaining -= n; }
        m->flags = (uint8_t)((i == 0 ? (DCC_CAR_F_START | (key ? DCC_CAR_F_KEY : 0u)) : 0u) | (i + 1u == pk ? DCC_CAR_F_END : 0u));
        if (i == 0) { m->pts_lo = (uint32_t)pts90k; m->pts_hi = (uint32_t)(pts90k >> 32); m->pk = (uint16_t)pk; m->prof = prof; }
        else { m->pts_lo = m->pts_hi = 0; m->pk = 0; m->prof = 0; }
    }
    barrier();
    c->tail = tail + (uint32_t)pk;            /* publishes the unit */
    barrier();
    if (key) { c->key_pos = tail; c->key_valid = 1; c->want_key = 0; }
    if (pk > c->stats.au_pk_max) c->stats.au_pk_max = (uint32_t)pk;
    c->stats.au_bytes_kb += (uint32_t)(length >> 10);
    return 0;
}

/* ====================================================================================================================================== */
/* write path                                                                                                                             */
/* ====================================================================================================================================== */

struct pk {
    unsigned pid, cc, afc, off;
    int pusi, payload;
};

static void pk_info(const uint8_t *p, struct pk *k)
{
    k->pid = ((unsigned)(p[1] & 0x1fu) << 8) | p[2];
    k->pusi = (p[1] & 0x40u) != 0;
    k->afc = (unsigned)(p[3] >> 4) & 3u;
    k->cc = p[3] & 15u;
    k->off = 4u;
    if (k->afc & 2u) k->off = p[4] > 183u ? DCC_CAR_PACKET : 5u + p[4];
    k->payload = (k->afc & 1u) != 0 && k->off < DCC_CAR_PACKET;
}

/* the first packet of a PES (stream id 0xe0..0xef) with a PTS: its place and time stamp */
static int pes_start(const uint8_t *p, const struct pk *k, uint64_t *pts, unsigned *at)
{
    const uint8_t *q;
    if (!k->pusi || !k->payload || k->off + 14u > DCC_CAR_PACKET) return 0;
    q = p + k->off;
    if (q[0] || q[1] || q[2] != 1 || (q[3] & 0xf0u) != 0xe0u) return 0;
    if (!(q[7] & 0x80u) || q[8] < 5u) return 0;
    if (!(q[9] & 1u) || !(q[11] & 1u) || !(q[13] & 1u)) return 0;   /* marker bits */
    *pts = ts_decode(q + 9);
    *at = k->off;
    return 1;
}

/* an IDR slice (NAL type 5) among the NAL units that start in this packet */
static int has_idr(const uint8_t *p, unsigned at)
{
    unsigned i = at + 9u + p[at + 8], t;
    for (; i + 3u < DCC_CAR_PACKET; ++i) {
        if (p[i] == 0 && p[i + 1] == 0 && p[i + 2] == 1) {
            t = p[i + 3] & 0x1fu;
            if (t == 5u) return 1;
            i += 2u;
        }
    }
    return 0;
}

static void make_null(uint8_t *p)
{
    p[0] = 0x47; p[1] = 0x1f; p[2] = 0xff; p[3] = 0x10;
    memset(p + 4, 0xff, DCC_CAR_PACKET - 4u);
}

static void set_state(struct dcc_car *c, unsigned to, unsigned reason, uint32_t ms)
{
    uint32_t i = c->trans_head;
    struct dcc_car_trans *t = &c->trans[i & (DCC_CAR_TRANS - 1u)];
    t->ms = ms; t->from = c->state; t->to = (uint8_t)to; t->reason = (uint8_t)reason;
    barrier();
    c->trans_head = i + 1u;
    c->state = (uint8_t)to;
    c->last_reason = (uint8_t)reason;
    if (reason < DCC_CAR_R_KINDS) ++c->stats.leave_reason[reason];
}

/* the ring is thrown away up to what has been published */
static void ring_discard(struct dcc_car *c)
{
    uint32_t tail = c->tail;
    barrier();
    c->head = tail;
    if (c->src_active) c->key_req = c->key_req + 1u;     /* the phone side is still there: a fresh key frame is needed to start again */
}

/* beta.26: the output is far behind the ring: the ring jumps to the newest key unit when that one has an ordinary backlog behind it (the unit that starts there needs no older ones),
 * otherwise it is thrown away and the phone side is asked for a new key frame. */
static void ring_realign(struct dcc_car *c);

/* Leaves at once, to PASS, for a reason that is not an ordinary end (the factory stream is passed on as it is). */
static void hard_exit(struct dcc_car *c, unsigned reason, uint32_t ms)
{
    if (c->state == DCC_CAR_PASS) return;
    if (c->state >= DCC_CAR_TAKEOVER) c->cc_resync = 1;   /* the factory counter has to be joined again; ARMED changed nothing */
    c->cur_unit_left = 0;
    c->arm_blocked = 1;
    c->arm_block_until = ms + DCC_CAR_BLOCK_MS;
    ++c->stats.hard_exits;
    set_state(c, DCC_CAR_PASS, reason, ms);
    ring_discard(c);
}

static void block_arming(struct dcc_car *c, uint32_t ms)
{
    c->arm_blocked = 1;
    c->arm_block_until = ms + DCC_CAR_BLOCK_MS;
}

static void leave_takeover(struct dcc_car *c, unsigned reason, uint32_t ms);

/* beta.26: an irregularity that does not need the factory stream back at once (a changed PMT, an output overflow): TAKEOVER ends like for an ordinary reason (HOLD_PHONE, then the
 * phone picture may start again at the next factory picture); in every other state nothing has to be undone. */
static void soft_end(struct dcc_car *c, unsigned reason, uint32_t ms)
{
    if (c->state == DCC_CAR_TAKEOVER) leave_takeover(c, reason, ms);
}

/* ---- the output queue ---- */

static uint8_t *out_reserve(struct dcc_car *c, size_t n, uint32_t ms)
{
    if (c->out_w + n > OUT_CAP && c->out_r > 0) {          /* what the device did not take yet moves to the front */
        size_t i, left = c->out_w - c->out_r;
        for (i = 0; i < left; ++i) c->out[i] = c->out[c->out_r + i];
        c->out_r = 0;
        c->out_w = (uint32_t)left;
    }
    if (c->out_w + n > OUT_CAP) {                          /* the device takes nothing: cut the loss here, the carrier ends */
        ++c->stats.out_overflow;
        c->out_r = c->out_w = 0;
        if (DCC_CAR_HARD_PMT_OUT) { hard_exit(c, DCC_CAR_R_OUT, ms); block_arming(c, ms); }
        else soft_end(c, DCC_CAR_R_OUT, ms);
        return NULL;
    }
    {   uint8_t *p = c->out + c->out_w;
        c->out_w += (uint32_t)n;
        return p;
    }
}

/* returns 0, or -1 when the device failed (the queue is thrown away) */
static int flush_out(struct dcc_car *c, dcc_car_sink sink, void *opaque)
{
    while (c->out_r < c->out_w) {
        size_t chunk = c->out_w - c->out_r;
        long r;
        if (chunk > CHUNK_BYTES) chunk = CHUNK_BYTES;
        if (!sink) return -1;
        r = sink(c->out + c->out_r, chunk, opaque);
        if (r < 0) { c->out_r = c->out_w = 0; return -1; }
        if (r == 0) break;
        if ((size_t)r > chunk) r = (long)chunk;
        c->out_r += (uint32_t)r;
        if ((size_t)r < chunk) { ++c->stats.out_partial; break; }
    }
    if (c->out_r == c->out_w) c->out_r = c->out_w = 0;
    {   uint32_t b = dcc_car_backlog_out(c);
        if (b > c->stats.out_backlog_max) c->stats.out_backlog_max = b;
    }
    return 0;
}

/* ---- the ring, consumer side ---- */

/* Makes the head a key unit if there is one: applies a flush of the producer, jumps to the newest key unit, skips stale units (64 at most).
 * 1 = the head is the start of a key unit that can start the phone picture. */
static int armable(const struct dcc_car_meta *m) { return (m->flags & DCC_CAR_F_START) && (m->flags & DCC_CAR_F_KEY) && m->prof != PROF_NONE && m->prof < DCC_CAR_PROFILES; }

static void apply_flush(struct dcc_car *c);
static void ring_realign(struct dcc_car *c)
{
    uint32_t head, tail;
    apply_flush(c);
    head = c->head;
    tail = c->tail;
    barrier();
    if (c->key_valid) {
        uint32_t kp = c->key_pos;
        if ((int32_t)(kp - head) > 0 && (int32_t)(tail - kp) > 0) {
            const struct dcc_car_meta *m = &c->meta[kp & DCC_CAR_RING_MASK];
            int32_t behind = (int32_t)(tail - kp) - (int32_t)m->pk;
            if (m->pk && behind >= 0 && behind <= (int32_t)DCC_CAR_STALE_PK && armable(m)) { c->head = kp; ++c->stats.ring_jumps; return; }
        }
    }
    ring_discard(c);
}

static void apply_flush(struct dcc_car *c)
{
    uint32_t gen = c->flush_gen;
    if (gen == c->seen_flush_gen) return;
    barrier();
    {   uint32_t mark = c->flush_mark, head = c->head;
        if ((int32_t)(mark - head) > 0) { c->head = mark; ++c->stats.ring_flushes; }
    }
    c->seen_flush_gen = gen;
}

static int ring_arm(struct dcc_car *c)
{
    uint32_t head, tail, skips = 0;
    apply_flush(c);
    head = c->head;
    tail = c->tail;
    barrier();
    if (c->key_valid) {
        uint32_t kp = c->key_pos;
        if ((int32_t)(kp - head) > 0 && (int32_t)(tail - kp) > 0) head = kp;   /* the newest key unit: nothing older is worth showing */
    }
    if (head != tail && armable(&c->meta[head & DCC_CAR_RING_MASK])) {
        const struct dcc_car_meta *m = &c->meta[head & DCC_CAR_RING_MASK];
        if ((int32_t)(tail - head) - (int32_t)m->pk > (int32_t)DCC_CAR_STALE_PK) {   /* the key frame waited too long: its pictures would run fast */
            ++c->stats.stale_keys;
            ring_discard(c);
            return 0;
        }
    }
    while (head != tail && skips < DCC_CAR_SKIP_MAX) {
        const struct dcc_car_meta *m = &c->meta[head & DCC_CAR_RING_MASK];
        if (!(m->flags & DCC_CAR_F_START) || !m->pk || (int32_t)(tail - head) < (int32_t)m->pk) { ++c->stats.ring_errors; head = tail; break; }
        if (armable(m)) break;
        head += m->pk;
        ++skips;
        ++c->stats.skipped_units;
    }
    if (head != c->head) c->head = head;
    return head != tail && armable(&c->meta[head & DCC_CAR_RING_MASK]);
}

static int armed_ok(struct dcc_car *c, uint32_t ms, int count)
{
    unsigned why = DCC_CAR_W_OK;
    if (!c->enabled) why = DCC_CAR_W_OFF;
    else if (!c->vpid_known || c->pcr_pid == c->video_pid) { why = DCC_CAR_W_PMT; if (count) ++c->stats.arm_fail_pmt; }
    else if (DCC_CAR_ARM_NEEDS_BLOCK && c->arm_blocked && age(ms, c->arm_block_until) < 0) { why = DCC_CAR_W_BLOCK; if (count) ++c->stats.arm_fail_block; }
    else if (DCC_CAR_ARM_NEEDS_CTRL && (!c->ctrl_seen || age(ms, c->ctrl_ms) >= (int32_t)DCC_CAR_CTRL_FRESH_MS)) { why = DCC_CAR_W_CTRL; if (count) ++c->stats.arm_fail_ctrl; }
    else if (!c->src_active || !c->src_seen || age(ms, c->src_ms) >= (int32_t)DCC_CAR_SRC_SILENT_MS) { why = DCC_CAR_W_SRC; if (count) ++c->stats.arm_fail_src; }
    else if (!ring_arm(c)) { why = DCC_CAR_W_KEY; if (count) ++c->stats.arm_fail_key; }
    c->arm_why = (uint8_t)why;
    return why == DCC_CAR_W_OK;
}

/* ---- PAT / PMT ---- */

struct pmt_info {
    unsigned pcr_pid, video_pid, version;
    unsigned sec_off, total, desc_off;     /* places in the packet; desc_off = 0 when the video stream has no AVC descriptor */
};

/* the one table section of a packet with the table id, checked: single packet, CRC ok. 0 = not usable. */
static int section_of(const uint8_t *p, const struct pk *k, unsigned table_id, unsigned *sec_off, unsigned *total, uint32_t *bad_crc)
{
    unsigned ptr, off, slen;
    const uint8_t *s;
    if (!k->pusi || !k->payload) return 0;
    ptr = p[k->off];
    off = k->off + 1u + ptr;
    if (off + 3u > DCC_CAR_PACKET) return 0;
    s = p + off;
    if (s[0] != table_id) return 0;
    slen = ((unsigned)(s[1] & 0x0fu) << 8) | s[2];
    if (slen < 9u || off + 3u + slen > DCC_CAR_PACKET) return 0;     /* a section that does not fit one packet is left alone */
    if (dcc_car_crc32(s, 3u + slen) != 0) { if (bad_crc) ++*bad_crc; return 0; }
    *sec_off = off;
    *total = 3u + slen;
    return 1;
}

static void on_pat(struct dcc_car *c, const uint8_t *p, const struct pk *k, uint32_t ms)
{
    unsigned off, total, i, pmt = 0;
    const uint8_t *s;
    if (!section_of(p, k, 0u, &off, &total, NULL)) return;
    s = p + off;
    for (i = 8u; i + 4u <= total - 4u; i += 4u) {
        unsigned program = ((unsigned)s[i] << 8) | s[i + 1];
        if (program) { pmt = ((unsigned)(s[i + 2] & 0x1fu) << 8) | s[i + 3]; break; }
    }
    if (!pmt) return;
    ++c->stats.pat_seen;
    if (c->pat_known && c->pmt_pid != pmt) {
        ++c->stats.pmt_changed;
        c->vpid_known = 0;
        if (DCC_CAR_HARD_PMT_OUT) { if (c->state != DCC_CAR_PASS) hard_exit(c, DCC_CAR_R_PMT, ms); }
        else soft_end(c, DCC_CAR_R_PMT, ms);
    }
    c->pmt_pid = (uint16_t)pmt;
    c->pat_known = 1;
}

static int parse_pmt(struct dcc_car *c, const uint8_t *p, const struct pk *k, struct pmt_info *m)
{
    unsigned off, total, i, end, pil;
    const uint8_t *s;
    int found = 0;
    if (!section_of(p, k, 2u, &off, &total, &c->stats.pmt_crc_bad)) return 0;
    s = p + off;
    if ((s[5] & 1u) == 0 || s[6] != 0 || s[7] != 0) { ++c->stats.pmt_multi; return 0; }   /* not current, or in several sections */
    m->pcr_pid = ((unsigned)(s[8] & 0x1fu) << 8) | s[9];
    m->version = (unsigned)(s[5] >> 1) & 0x1fu;
    m->sec_off = off;
    m->total = total;
    m->desc_off = 0;
    pil = ((unsigned)(s[10] & 0x0fu) << 8) | s[11];
    i = 12u + pil;
    end = total - 4u;
    while (i + 5u <= end) {
        unsigned type = s[i], pid = ((unsigned)(s[i + 1] & 0x1fu) << 8) | s[i + 2], esl = ((unsigned)(s[i + 3] & 0x0fu) << 8) | s[i + 4], d;
        if (i + 5u + esl > end) return 0;
        if (type == 0x1bu && !found) {
            found = 1;
            m->video_pid = pid;
            d = i + 5u;
            while (d + 2u <= i + 5u + esl) {
                unsigned len = s[d + 1];
                if (d + 2u + len > i + 5u + esl) break;
                if (s[d] == 0x28u && len >= 4u) { m->desc_off = off + d; break; }
                d += 2u + len;
            }
        }
        i += 5u + esl;
    }
    return found;
}

static void patch_pmt(struct dcc_car *c, uint8_t *p, const struct pmt_info *m)
{
    uint8_t *s = p + m->sec_off;
    uint32_t crc;
    p[m->desc_off + 2] = c->patch_profile;
    p[m->desc_off + 3] = c->patch_compat;
    p[m->desc_off + 4] = c->patch_level;
    s[5] = (uint8_t)((s[5] & 0xc1u) | ((((unsigned)(s[5] >> 1) + c->pmt_gen) & 0x1fu) << 1));
    crc = dcc_car_crc32(s, m->total - 4u);
    s[m->total - 4u] = (uint8_t)(crc >> 24);
    s[m->total - 3u] = (uint8_t)(crc >> 16);
    s[m->total - 2u] = (uint8_t)(crc >> 8);
    s[m->total - 1u] = (uint8_t)crc;
    ++c->stats.pmt_patched;
}

static void on_pmt(struct dcc_car *c, uint8_t *p, const struct pk *k, uint32_t ms, int rw)
{
    struct pmt_info m;
    if (!parse_pmt(c, p, k, &m)) return;
    ++c->stats.pmt_seen;
    if (!c->vpid_known || m.video_pid != c->video_pid || m.pcr_pid != c->pcr_pid) {
        if (c->vpid_known) {
            ++c->stats.pmt_changed;
            if (DCC_CAR_HARD_PMT_OUT) { if (c->state != DCC_CAR_PASS) hard_exit(c, DCC_CAR_R_PMT, ms); }
            else soft_end(c, DCC_CAR_R_PMT, ms);
        }
        c->video_pid = (uint16_t)m.video_pid;
        c->pcr_pid = (uint16_t)m.pcr_pid;
        c->vpid_known = 1;
        if (m.pcr_pid == m.video_pid) ++c->stats.pcr_on_video;
    }
    if (rw && (c->state == DCC_CAR_TAKEOVER || c->state == DCC_CAR_HOLD_PHONE)) {
        if (!m.desc_off) ++c->stats.pmt_nodesc;
        else if (!c->patch_profile || !c->patch_level) { /* nothing known to patch to */ }
        else if (!DCC_CAR_PMT_ALWAYS && p[m.desc_off + 2] == c->patch_profile && p[m.desc_off + 3] == c->patch_compat && p[m.desc_off + 4] == c->patch_level) ++c->stats.pmt_same;   /* beta.26: nothing to change */
        else patch_pmt(c, p, &m);
    }
}

static void on_pcr(struct dcc_car *c, const uint8_t *p, const struct pk *k)
{
    uint64_t base;
    if (!(k->afc & 2u) || p[4] < 7u || !(p[5] & 0x10u)) return;
    base = ((uint64_t)p[6] << 25) | ((uint64_t)p[7] << 17) | ((uint64_t)p[8] << 9) | ((uint64_t)p[9] << 1) | (uint64_t)(p[10] >> 7);
    ++c->stats.pcr_seen;
    if (c->pcr_have) {
        uint64_t d = (base - c->pcr_last) & MASK33;
        if (d < 0x80000000ull) {
            uint32_t ms = ((uint32_t)d) / 90u;
            c->stats.pcr_gap_ms_last = ms;
            if (ms > c->stats.pcr_gap_ms_max) c->stats.pcr_gap_ms_max = ms;
        }
    }
    c->pcr_last = base;
    c->pcr_have = 1;
}

/* ---- the factory video packets ---- */

/* A factory video packet that stays: the counter follows the delta that was kept since the phone picture. */
static void video_pass(struct dcc_car *c, uint8_t *p, const struct pk *k, int rw)
{
    unsigned out = k->cc;
    if (rw) {
        if (c->cc_resync) {
            c->cc_delta = c->vcc_known ? (uint8_t)((c->vcc_next - k->cc - (k->payload ? 0u : 1u)) & 15u) : 0u;
            c->cc_resync = 0;
        }
        if (c->cc_delta) {
            out = (k->cc + c->cc_delta) & 15u;
            p[3] = (uint8_t)((p[3] & 0xf0u) | out);
        }
    }
    if (k->payload) {
        if (c->cc_check && c->vcc_known && out != c->vcc_next) ++c->stats.cc_errors_out;
        c->vcc_next = (uint8_t)((out + 1u) & 15u);
        c->vcc_known = 1;
    }
}

static void leave_takeover(struct dcc_car *c, unsigned reason, uint32_t ms)
{
    ++c->stats.leaves;
    c->cur_unit_left = 0;
    c->gap_flag = 0;
    c->hold_ms = ms;
    c->seen_stop_gen = c->stop_gen;
    c->seen_dropped = c->dropped;
    set_state(c, DCC_CAR_HOLD_PHONE, reason, ms);
    if (reason == DCC_CAR_R_BACKLOG) ring_realign(c);    /* beta.26: behind at the output: on to the newest key unit, not away with the whole chain */
    else if (reason != DCC_CAR_R_PROFILE) ring_discard(c);    /* after a profile change the key frame waits at the head for the next start */
}

/* why TAKEOVER has to end at this picture boundary (0 = no reason) */
static unsigned boundary_reason(struct dcc_car *c, uint32_t ms)
{
    if (c->stop_gen != c->seen_stop_gen) return DCC_CAR_R_STOP;
    if (c->dropped != c->seen_dropped) return DCC_CAR_R_DROPPED;
    if (c->out_w - c->out_r > QUEUE_BYTES) return DCC_CAR_R_BACKLOG;
    if (c->gap_flag) return DCC_CAR_R_GAP;
    if (age(ms, c->last_consume_ms) >= (int32_t)DCC_CAR_IDLE_MS && !(c->alive_seen && age(ms, c->alive_ms) < (int32_t)DCC_CAR_IDLE_MS)) return DCC_CAR_R_IDLE;   /* beta.25: a map that stands still (the phone only sends keepalives) is not a vanished source */
    if ((DCC_CAR_ARM_NEEDS_CTRL && !c->ctrl_seen) || (c->ctrl_seen && age(ms, c->ctrl_ms) >= (int32_t)DCC_CAR_CTRL_DEAD_MS)) return DCC_CAR_R_CTRL;   /* beta.26: a controller that never reported is not "gone" */
    return 0;
}

static void note_unit_start(struct dcc_car *c, const struct dcc_car_meta *m, uint32_t ms)
{
    int32_t d;
    ++c->stats.units_out;
    if (!c->win_t0) c->win_t0 = ms ? ms : 1u;
    if (age(ms, c->win_t0) >= 10000) { c->stats.pictures_10s = c->win_units; c->win_units = 0; c->win_t0 = ms ? ms : 1u; }
    ++c->win_units;
    if (m->flags & DCC_CAR_F_KEY) {
        ++c->stats.key_units_out;
        if (c->idr_have) {
            uint32_t gap = (uint32_t)(ms - c->idr_last_ms);
            c->stats.idr_gap_ms_last = gap;
            if (gap > c->stats.idr_gap_ms_max) c->stats.idr_gap_ms_max = gap;
        }
        c->idr_last_ms = ms;
        c->idr_have = 1;
    }
    if (c->pcr_have) {   /* PTS minus PCR in ms: the room the cluster has to decode and show the picture */
        d = ts_diff_ms(c->cur_pts, c->pcr_last);
        c->stats.pts_minus_pcr_ms = d;
        if (!c->stats.pts_diag_valid) { c->stats.pts_minus_pcr_min = d; c->stats.pts_minus_pcr_max = d; c->stats.pts_diag_valid = 1; }
        if (d < c->stats.pts_minus_pcr_min) c->stats.pts_minus_pcr_min = d;
        if (d > c->stats.pts_minus_pcr_max) c->stats.pts_minus_pcr_max = d;
    }
    if (c->factory_pts_have) {   /* beta.26: the same against the time stamp of the latest factory picture */
        d = ts_diff_ms(c->cur_pts, c->factory_pts);
        c->stats.pts_minus_fpts_ms = d;
        if (!c->stats.pts_fdiag_valid) { c->stats.pts_minus_fpts_min = d; c->stats.pts_minus_fpts_max = d; c->stats.pts_fdiag_valid = 1; }
        if (d < c->stats.pts_minus_fpts_min) c->stats.pts_minus_fpts_min = d;
        if (d > c->stats.pts_minus_fpts_max) c->stats.pts_minus_fpts_max = d;
    }
}

/* Replaces the packet at p by the next ring packet. 1 = done; 0 = nothing taken (the ring is empty or TAKEOVER was left: look at the state). */
static int take_ring_packet(struct dcc_car *c, uint8_t *p, uint32_t ms)
{
    uint32_t head, tail;
    const uint8_t *src;
    if (c->cur_unit_left == 0) {
        unsigned reason = boundary_reason(c, ms);
        const struct dcc_car_meta *m;
        if (reason) { leave_takeover(c, reason, ms); return 0; }
        apply_flush(c);
        head = c->head;
        tail = c->tail;
        barrier();
        if (head == tail) return 0;
        m = &c->meta[head & DCC_CAR_RING_MASK];
        if (!(m->flags & DCC_CAR_F_START) || !m->pk || (int32_t)(tail - head) < (int32_t)m->pk) {
            ++c->stats.ring_errors;
            hard_exit(c, DCC_CAR_R_RING, ms);
            return 0;
        }
        if ((int32_t)(tail - head) - (int32_t)m->pk > (int32_t)DCC_CAR_BEHIND_MAX) { leave_takeover(c, DCC_CAR_R_BACKLOG, ms); return 0; }   /* beta.26: far behind: jump to the newest key unit */
        if ((m->flags & DCC_CAR_F_KEY) && m->prof != c->take_prof) {
            /* beta.26: only a key frame that really names another profile / constraint flags / level ends TAKEOVER */
            if (m->prof < DCC_CAR_PROFILES && c->prof[m->prof].used && c->prof[m->prof].profile == c->patch_profile && c->prof[m->prof].compat == c->patch_compat &&
                c->prof[m->prof].level == c->patch_level) ++c->stats.profile_same_triple;
            else { leave_takeover(c, DCC_CAR_R_PROFILE, ms); return 0; }
        }
        c->cur_unit_left = m->pk;
        c->cur_first = 1;
        c->cur_pts = ((((uint64_t)m->pts_hi << 32) | m->pts_lo) + c->pts_offset) & MASK33;
        c->pts_sent = 1;
        note_unit_start(c, m, ms);
    }
    head = c->head;
    src = c->ring[head & DCC_CAR_RING_MASK];
    memcpy(p, src, DCC_CAR_PACKET);
    p[1] = (uint8_t)((p[1] & 0xe0u) | ((c->video_pid >> 8) & 0x1fu));
    p[2] = (uint8_t)c->video_pid;
    p[3] = (uint8_t)((p[3] & 0x30u) | (c->vcc_next & 15u));
    c->vcc_next = (uint8_t)((c->vcc_next + 1u) & 15u);
    c->vcc_known = 1;
    if (c->cur_first) {
        struct pk k;
        pk_info(p, &k);
        if (k.payload && k.off + DCC_CAR_PES_HEADER <= DCC_CAR_PACKET && p[k.off] == 0 && p[k.off + 1] == 0 && p[k.off + 2] == 1 && p[k.off + 3] == 0xe0u &&
            p[k.off + 7] == 0xc0u && p[k.off + 8] == 10u) {
            ts_encode(p + k.off + 9, 3, c->cur_pts);    /* PTS and DTS: the same 33-bit value */
            ts_encode(p + k.off + 14, 1, c->cur_pts);
            ++c->stats.pes_rewritten;
        } else {
            ++c->stats.pes_failed;
            c->cur_unit_left = 0;
            c->vcc_next = (uint8_t)((c->vcc_next - 1u) & 15u);   /* nothing was sent with this counter: the factory counter joins at it again */
            hard_exit(c, DCC_CAR_R_PES, ms);
            make_null(p);       /* the packet is not a factory packet any more: it must not leave as a half ring packet */
            return 1;
        }
        c->cur_first = 0;
    }
    barrier();
    c->head = head + 1u;
    --c->cur_unit_left;
    c->last_consume_ms = ms;
    return 1;
}

/* Starts TAKEOVER at this factory picture (first packet of a PES with PTS) if everything is in place. */
static int try_takeover(struct dcc_car *c, uint32_t ms, uint64_t factory_pts, unsigned factory_cc, int retake)
{
    uint32_t stop, bump;
    const struct dcc_car_meta *m;
    unsigned prof;
    if (retake && age(ms, c->hold_ms) < (int32_t)DCC_CAR_RETAKE_MS) return 0;
    stop = c->stop_gen;          /* read before the source is looked at: an end of the source after this point is seen as a change of stop_gen */
    barrier();
    if (!armed_ok(c, ms, 1)) return 0;
    m = &c->meta[c->head & DCC_CAR_RING_MASK];
    prof = m->prof;
    c->pts_offset = (factory_pts - ((((uint64_t)m->pts_hi << 32) | m->pts_lo)) + DCC_CAR_PTS_LEAD) & MASK33;
    bump = 0;
    if (c->pts_sent) {   /* beta.25: an earlier TAKEOVER sent time stamps: the first one of this must not fall behind the last of that (33-bit arithmetic; a jump of more than the window is a new timeline) */
        uint64_t first = (((((uint64_t)m->pts_hi << 32) | m->pts_lo)) + c->pts_offset) & MASK33;
        uint64_t behind = (c->cur_pts + 1u - first) & MASK33;   /* 0 = the first time stamp is after the last one */
        if (behind >= 1u && behind <= DCC_CAR_PTS_BUMP_WINDOW) { c->pts_offset = (c->pts_offset + behind) & MASK33; ++c->stats.pts_bumps; bump = (uint32_t)behind; }
    }
    {   /* beta.26 (diagnosis only): what starts here */
        struct dcc_car_take *t = &c->take;
        uint64_t first = (((((uint64_t)m->pts_hi << 32) | m->pts_lo)) + c->pts_offset) & MASK33;
        uint32_t tail = c->tail;
        t->profile = c->prof[prof].profile; t->compat = c->prof[prof].compat; t->level = c->prof[prof].level;
        t->num_ref = c->prof[prof].sps.num_ref; t->width = c->prof[prof].sps.width; t->height = c->prof[prof].sps.height;
        t->crop[0] = c->prof[prof].sps.crop[0]; t->crop[1] = c->prof[prof].sps.crop[1]; t->crop[2] = c->prof[prof].sps.crop[2]; t->crop[3] = c->prof[prof].sps.crop[3];
        t->pcr_known = c->pcr_have ? 1u : 0u;
        t->pts_minus_pcr_ms = c->pcr_have ? ts_diff_ms(first, c->pcr_last) : 0;
        t->behind_pk = (uint32_t)(tail - c->head) > m->pk ? (uint32_t)(tail - c->head) - m->pk : 0u;
        t->bump_90k = bump;
        t->retake = retake ? 1u : 0u;
        barrier();
        t->gen = t->gen + 1u;
    }
    c->take_prof = (uint8_t)prof;
    c->patch_profile = c->prof[prof].profile;
    c->patch_compat = c->prof[prof].compat;
    c->patch_level = c->prof[prof].level;
    if (DCC_CAR_PMT_VER_PER_PROFILE && c->last_patch_prof_valid && c->last_patch_prof != prof) c->pmt_gen = (uint8_t)(c->pmt_gen >= 31u ? 1u : c->pmt_gen + 1u);   /* another content needs another version */
    c->last_patch_prof = (uint8_t)prof;
    c->last_patch_prof_valid = 1;
    if (!c->vcc_known) { c->vcc_next = (uint8_t)factory_cc; c->vcc_known = 1; }
    c->seen_stop_gen = stop;
    c->seen_dropped = c->dropped;
    c->cur_unit_left = 0;
    c->cur_first = 0;
    c->gap_flag = 0;
    c->last_consume_ms = ms;
    c->takeover_ms = ms;
    c->cc_check = 1;
    c->arm_blocked = 0;
    ++c->stats.takeovers;
    if (retake) ++c->stats.retakes;
    set_state(c, DCC_CAR_TAKEOVER, DCC_CAR_R_NONE, ms);
    return 1;
}

static void on_video(struct dcc_car *c, uint8_t *p, const struct pk *k, uint32_t ms, int rw)
{
    uint64_t pts = 0;
    unsigned at = 0;
    int start;
    unsigned spin;
    ++c->stats.slots_video;
    if (!rw) { video_pass(c, p, k, 0); return; }
    start = pes_start(p, k, &pts, &at);
    if (start) { c->factory_pts = pts; c->factory_pts_have = 1; }
    for (spin = 0; spin < 8u; ++spin) {
        switch (c->state) {
        case DCC_CAR_TAKEOVER:
            if (take_ring_packet(c, p, ms)) return;
            if (c->state == DCC_CAR_TAKEOVER) { make_null(p); ++c->stats.null_made; return; }   /* the ring is empty: the factory picture must not show */
            continue;                                                                         /* left: look at the new state */
        case DCC_CAR_HOLD_PHONE:
            if (age(ms, c->hold_ms) >= (int32_t)DCC_CAR_HOLD_MS) { c->ret_ms = ms; set_state(c, DCC_CAR_RETURN_HOLD, DCC_CAR_R_NONE, ms); continue; }
            if (start && try_takeover(c, ms, pts, k->cc, 1)) continue;
            make_null(p);
            ++c->stats.null_made;
            return;
        case DCC_CAR_RETURN_HOLD: {
            int32_t in = age(ms, c->ret_ms);
            int idr = 0, back = 0;
            if (start) {
                idr = has_idr(p, at);
                if (idr) ++c->stats.idr_seen_hold;
                if (idr && in >= (int32_t)DCC_CAR_RET_IDR_MS) back = 1;
                else if (in >= (int32_t)DCC_CAR_RET_PES_MS) back = 1;
            }
            if (!back && in >= (int32_t)DCC_CAR_RET_ANY_MS) back = 1;      /* beta.26: at the latest at the next video packet, whatever it is */
            if (back) {
                if (!idr) ++c->stats.returns_no_idr;
                ++c->stats.returns;
                c->cc_resync = 1;
                set_state(c, DCC_CAR_PASS, DCC_CAR_R_RETURN, ms);
                video_pass(c, p, k, 1);    /* this factory packet goes through; a new start is looked at from the next picture */
                return;
            }
            make_null(p);
            ++c->stats.null_made;
            return;
        }
        default:   /* PASS, ARMED */
            if (start && try_takeover(c, ms, pts, k->cc, 0)) continue;
            video_pass(c, p, k, 1);
            return;
        }
    }
    make_null(p);   /* (not reached in practice: the states above end the loop) the packet must not leave as a half ring packet */
    ++c->stats.null_made;
}

static void on_null(struct dcc_car *c, uint8_t *p, uint32_t ms)
{
    ++c->stats.slots_null;
    if (c->state != DCC_CAR_TAKEOVER) return;
    (void)take_ring_packet(c, p, ms);   /* an empty ring leaves the null packet as it is */
}


/* One whole packet. rw = 0: it is only looked at (p is a private copy). */
static void process(struct dcc_car *c, uint8_t *p, uint32_t ms, int rw)
{
    struct pk k;
    pk_info(p, &k);
    if (k.pid == 0u) on_pat(c, p, &k, ms);
    else if (c->pat_known && k.pid == c->pmt_pid) on_pmt(c, p, &k, ms, rw);
    if (c->vpid_known && k.pid == c->pcr_pid) on_pcr(c, p, &k);
    if (c->vpid_known && k.pid == c->video_pid) on_video(c, p, &k, ms, rw);
    else if (k.pid == NULL_PID && rw) on_null(c, p, ms);
    if (rw) ++c->stats.packets_out;
}

/* AID2 build: see DCC_CAR_EXTRA_LOW. Called behind a factory video packet that went into the output queue. */
static void add_extra(struct dcc_car *c, uint32_t ms)
{
    uint32_t have, n;
    if (!c->extra_on || c->state != DCC_CAR_TAKEOVER) return;
    have = dcc_car_backlog_ring(c);
    if (have <= DCC_CAR_EXTRA_LOW) return;
    if ((uint32_t)(ms - c->extra_ms) >= DCC_CAR_EXTRA_WINDOW_MS) { c->extra_ms = ms; c->extra_n = 0; }
    for (n = have > DCC_CAR_EXTRA_FULL ? 8u : have > DCC_CAR_EXTRA_HIGH ? 4u : 1u; n; --n) {
        uint8_t *p;
        if (c->extra_n >= DCC_CAR_EXTRA_MAX || c->state != DCC_CAR_TAKEOVER) return;
        if (c->out_w - c->out_r + DCC_CAR_PACKET > (DCC_CAR_QUEUE_MAX - DCC_CAR_CHUNK_PACKETS) * DCC_CAR_PACKET) return;   /* a device that is behind gets nothing on top */
        p = out_reserve(c, DCC_CAR_PACKET, ms);
        if (!p) return;
        if (!take_ring_packet(c, p, ms)) { c->out_w -= DCC_CAR_PACKET; return; }     /* nothing there, or TAKEOVER was left: the place is given back */
        ++c->extra_n;
        ++c->stats.extra_made;
        ++c->stats.packets_out;
    }
}

static void do_packet(struct dcc_car *c, const uint8_t *src, uint32_t ms, int emit)
{
    ++c->stats.packets_in;
    if (emit) {
        uint8_t *p = out_reserve(c, DCC_CAR_PACKET, ms);
        if (!p) return;
        memcpy(p, src, DCC_CAR_PACKET);
        process(c, p, ms, 1);   /* in the output queue itself: length and rate stay the factory's */
        if (c->vpid_known && (((unsigned)(src[1] & 0x1fu) << 8) | src[2]) == c->video_pid) add_extra(c, ms);
    } else {
        memcpy(c->scratch, src, DCC_CAR_PACKET);
        process(c, c->scratch, ms, 0);
    }
}

static void hunt_reset(struct dcc_car *c)
{
    memset(c->hunt_cnt, 0, sizeof(c->hunt_cnt));
    c->hunt_pos = 0;
    c->lock_left = 0;
}

static void lose_sync(struct dcc_car *c, uint32_t ms)
{
    ++c->stats.sync_losses;
    c->synced = 0;
    c->carry_len = 0;
    hunt_reset(c);
    hard_exit(c, DCC_CAR_R_SYNC, ms);
    block_arming(c, ms);
}

/* Without packet sync every byte goes through as it is (in order) while the sync is searched: a 0x47 at the same place of four packets in a row.
 * Returns the number of bytes taken. */
static size_t hunt(struct dcc_car *c, const uint8_t *d, size_t n, uint32_t ms, int emit)
{
    size_t i = 0;
    if (c->lock_left) {   /* the packet that was found goes through to its end, the next one is the first that is handled */
        size_t take = c->lock_left < n ? c->lock_left : n;
        if (emit) { uint8_t *p = out_reserve(c, take, ms); if (p) memcpy(p, d, take); }
        c->lock_left -= (uint32_t)take;
        if (!c->lock_left) { c->synced = 1; ++c->stats.resyncs; }
        return take;
    }
    while (i < n) {
        uint8_t b = d[i];
        unsigned r = c->hunt_pos;
        if (b == 0x47) { if (c->hunt_cnt[r] < 255u) ++c->hunt_cnt[r]; } else c->hunt_cnt[r] = 0;
        c->hunt_pos = r + 1u >= DCC_CAR_PACKET ? 0u : r + 1u;
        ++i;
        if (b == 0x47 && c->hunt_cnt[r] >= LOCK_RUN) { c->lock_left = DCC_CAR_PACKET - 1u; break; }
    }
    c->stats.garbage_bytes += (uint32_t)i;
    if (emit) { uint8_t *p = out_reserve(c, i, ms); if (p) memcpy(p, d, i); }
    return i;
}

/* The re-aligner: bytes in arbitrary pieces become whole packets. emit = 1: into the output queue (and changed there); 0: only looked at. */
static void consume(struct dcc_car *c, const uint8_t *d, size_t n, uint32_t ms, int emit)
{
    size_t pos = 0;
    while (pos < n) {
        if (!c->synced) { pos += hunt(c, d + pos, n - pos, ms, emit); continue; }
        if (c->carry_len) {
            size_t take = DCC_CAR_PACKET - c->carry_len;
            if (take > n - pos) take = n - pos;
            memcpy(c->carry + c->carry_len, d + pos, take);
            c->carry_len += (uint32_t)take;
            pos += take;
            if (c->carry_len < DCC_CAR_PACKET) break;
            c->carry_len = 0;
            do_packet(c, c->carry, ms, emit);
            continue;
        }
        if (d[pos] != 0x47) { lose_sync(c, ms); continue; }
        if (n - pos >= DCC_CAR_PACKET) { do_packet(c, d + pos, ms, emit); pos += DCC_CAR_PACKET; }
        else { memcpy(c->carry, d + pos, n - pos); c->carry_len = (uint32_t)(n - pos); pos = n; }
    }
}

static void reset_stream(struct dcc_car *c)
{
    c->carry_len = 0;
    c->vpid_known = 0; c->pat_known = 0;
    c->vcc_known = 0; c->vcc_next = 0; c->cc_delta = 0; c->cc_resync = 0; c->cc_check = 0;
    c->pcr_have = 0;
    c->factory_pts_have = 0;
    c->pts_sent = 0;   /* a new factory stream has its own time stamp line: what was sent on the old one says nothing about it */
    c->gap_flag = 0; c->write_seen = 0;
    c->cur_unit_left = 0;
    c->out_r = c->out_w = 0;
    c->arm_blocked = 0;
    c->seen_stop_gen = c->stop_gen;
    c->seen_dropped = c->dropped;
    hunt_reset(c);
}

void dcc_car_stream_open(struct dcc_car *c)
{
    if (!c) return;
    if (c->cur_unit_left) c->head = c->head + c->cur_unit_left;   /* the unit in flight is finished: the head is on a boundary again */
    if (c->state != DCC_CAR_PASS) { c->state = DCC_CAR_PASS; }
    c->engaged = 0;
    reset_stream(c);
    c->synced = 1;
}

void dcc_car_stream_unknown(struct dcc_car *c)
{
    if (!c) return;
    c->carry_len = 0;
    c->synced = 0;
    hunt_reset(c);
}

int dcc_car_engaged(struct dcc_car *c, uint32_t ms)
{
    if (!c || !c->enabled) return 0;
    if (c->write_seen && age(ms, c->last_write_ms) >= (int32_t)DCC_CAR_GAP_MS) { c->gap_flag = 1; ++c->stats.gaps; }
    c->last_write_ms = ms;
    c->write_seen = 1;
    if (c->engaged) return 1;
    if (!c->synced || c->carry_len) return 0;     /* only on a packet boundary */
    if (armed_ok(c, ms, 0)) {
        c->engaged = 1;
        c->state = DCC_CAR_ARMED;
        ++c->stats.engages;
    }
    return c->engaged;
}

void dcc_car_observe(struct dcc_car *c, const uint8_t *data, size_t length, uint32_t ms)
{
    if (!c || !data || !length || c->engaged || !c->enabled) return;
    ++c->stats.calls_observed;
    c->stats.bytes_in += (uint32_t)length;
    consume(c, data, length, ms, 0);
}

long dcc_car_feed(struct dcc_car *c, const uint8_t *data, size_t length, uint32_t ms, dcc_car_sink sink, void *opaque)
{
    size_t done = 0;
    if (!c || !c->engaged || (!data && length)) return -1;
    ++c->stats.calls_fed;
    c->stats.bytes_in += (uint32_t)length;
    if (!c->enabled) hard_exit(c, DCC_CAR_R_DISABLED, ms);
    if (c->state == DCC_CAR_PASS || c->state == DCC_CAR_ARMED) c->state = armed_ok(c, ms, 0) ? DCC_CAR_ARMED : DCC_CAR_PASS;   /* what the state file shows */
    if (c->out_r < c->out_w && flush_out(c, sink, opaque) < 0) goto failed;
    do {   /* a big call goes through in slices of 512 packets: the queue is emptied in between and cannot overflow on a healthy device */
        size_t n = length - done;
        if (n > CHUNK_BYTES) n = CHUNK_BYTES;
        if (n) consume(c, data + done, n, ms, 1);
        done += n;
        if (flush_out(c, sink, opaque) < 0) goto failed;
    } while (done < length);
    return (long)length;
failed:
    ++c->stats.sink_errors;
    hard_exit(c, DCC_CAR_R_WRITE, ms);
    block_arming(c, ms);
    c->out_r = c->out_w = 0;
    return -1;
}

void dcc_car_release(struct dcc_car *c, dcc_car_sink sink, void *opaque, uint32_t ms)
{
    if (!c || !c->engaged) return;
    if (c->carry_len) {    /* the beginning of a packet the factory has not finished: it goes on as it is */
        uint8_t *p = out_reserve(c, c->carry_len, ms);
        if (p) memcpy(p, c->carry, c->carry_len);
        c->carry_len = 0;
    }
    {   unsigned tries;   /* a device that takes the bytes in pieces gets them all: a cut inside a packet would break the stream (stops when nothing is taken) */
        for (tries = 0; tries < 4096u && c->out_r < c->out_w; ++tries) {
            uint32_t before = c->out_r;
            if (flush_out(c, sink, opaque) < 0 || c->out_r == before) break;
        }
    }
    c->out_r = c->out_w = 0;
    hard_exit(c, DCC_CAR_R_DISABLED, ms);
    c->state = DCC_CAR_PASS;
    c->cc_delta = 0; c->cc_resync = 0; c->vcc_known = 0;   /* the factory counters go to the device as they are now: no old shift may come back when the carrier starts again */
    c->engaged = 0;
    c->synced = 0;       /* nobody looks at the stream now: its position is not known any more */
    hunt_reset(c);
}
