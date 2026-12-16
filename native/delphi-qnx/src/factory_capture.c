/* Structure-only capture of the factory stream written to the cluster video device. See include/dcc_fcap.h.
 * No libc, no 64-bit division (the radio's libc is not linked for __aeabi_* helpers), no allocation. */
#include "dcc_fcap.h"

#define EV_CAP 520u          /* all events ever recorded; no wrap-around, so a reader never sees a record being overwritten */
#define EV_RESERVE 8u        /* the last slots are kept for open/close events */
#define BURST_FIRST 300u     /* detail events after the first write */
#define BURST_AGAIN 100u     /* ... after the 60th second of a stream, and after a pause of 5 s or more */
#define GAP_MS 5000u
#define WIN2_MS 60000u
#define OPENS_MAX 24u
#define BLOB_CAP 32u
#define HIST 6u
#define MAX_PK 512u          /* packets inspected per write (96 KB); more is counted, not inspected */
#define SUMMARY_MS 10000u
#define SUMMARY_MAX 150u
#define NOSYNC ((size_t)-1)

enum { K_OPEN = 1, K_CLOSE, K_WRITE, K_PCR, K_PES };
enum { B_PAT = 1, B_PMT, B_SPS, B_PPS, B_FIRST, B_RAW, B_PATH };
static const uint8_t blob_max[8] = { 0, 2, 2, 2, 2, 4, 6, 12 };
static const char *const blob_name[8] = { "?", "PAT", "PMT", "SPS", "PPS", "FIRST", "RAW", "PATH" };

struct ev {
    volatile uint32_t valid;
    uint32_t ms;
    uint8_t kind, a, b, c;
    uint16_t pid, x;
    uint32_t v1, v2, v3, v4;
    uint64_t t1, t2;
    uint16_t hp[HIST], hn[HIST];
};

struct blob {
    volatile uint32_t valid;
    uint32_t ms;
    uint8_t what, len;
    uint16_t pid;
    uint8_t data[188];
};

struct cur {                 /* the write in progress */
    uint32_t ms;
    uint32_t len, npk, nulls, ccerr, badsync, left, nosync, segs, analysed, trunc;
    int32_t sync0;
    int slot;
    struct ev *wev;
    uint16_t hp[HIST], hn[HIST];
    uint32_t hother;
};

struct totals {
    uint32_t writes, bytes, pk, nulls, pes, pcr, ccerr, badsync;
    uint32_t len_min, len_max, len_n, gap_min, gap_max, gap_sum, gap_n;
};

static struct ev evs[EV_CAP];
static struct blob blobs[BLOB_CAP];
static volatile uint32_t ev_head, blob_head;
static uint32_t ev_done, blob_done;
static uint8_t blob_count[8];
static uint32_t t0;
static int t0_set, clock_ok, header_done;
static volatile int busy, active;
static struct cur cur;
static struct totals tot, last_sum;
static uint32_t sum_ms, sums_printed, opens_logged, burst_left, stream_start, last_write_ms, skipped;
static int sum_init, have_write, win2_done, first_stream_done;
static uint16_t pmt_pid = 0xffffu;
static uint16_t cc_pid[8];
static uint8_t cc_last[8], cc_seen[8];
/* A packet that was split over several writes (the factory writes a 4-byte header and 184 bytes of payload one after the other). */
static uint8_t asm_buf[188];
static uint32_t asm_len;
static int asm_ok, asm_slot = -1;
static volatile int asm_lost;

static void fence(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }

static uint32_t udiv32(uint32_t a, uint32_t b)
{
    uint32_t q = 0, r = 0;
    int i;
    if (!b) return 0;
    for (i = 31; i >= 0; --i) {
        r = (r << 1) | ((a >> i) & 1u);
        if (r >= b) { r -= b; q |= 1u << i; }
    }
    return q;
}

/* ---------- text output ---------- */

struct fb { char *p; size_t n, cap; };

static void fb_c(struct fb *f, char c) { if (f->n + 2 < f->cap) f->p[f->n++] = c; }
static void fb_s(struct fb *f, const char *s) { while (*s) fb_c(f, *s++); }

static void fb_u(struct fb *f, uint64_t v)
{
    char tmp[24];
    unsigned n = 0;
    uint32_t limb[4];
    int i;
    if (v == 0) { fb_c(f, '0'); return; }
    limb[0] = (uint32_t)((v >> 48) & 0xffffu);
    limb[1] = (uint32_t)((v >> 32) & 0xffffu);
    limb[2] = (uint32_t)((v >> 16) & 0xffffu);
    limb[3] = (uint32_t)(v & 0xffffu);
    while (limb[0] | limb[1] | limb[2] | limb[3]) {
        uint32_t rem = 0;
        for (i = 0; i < 4; ++i) {
            uint32_t value = (rem << 16) | limb[i];
            uint32_t q = (uint32_t)(((uint64_t)value * 0xCCCCCCCDull) >> 35);   /* value / 10 for every 32-bit value */
            limb[i] = q;
            rem = value - q * 10u;
        }
        tmp[n++] = (char)('0' + rem);
    }
    while (n) fb_c(f, tmp[--n]);
}

static void fb_h(struct fb *f, uint32_t v)
{
    int shift = 28;
    if (v == 0) { fb_c(f, '0'); return; }
    while (shift > 0 && !((v >> shift) & 0xfu)) shift -= 4;
    for (; shift >= 0; shift -= 4) fb_c(f, "0123456789abcdef"[(v >> shift) & 0xfu]);
}

static void fb_hex2(struct fb *f, uint8_t b)
{
    fb_c(f, "0123456789abcdef"[b >> 4]);
    fb_c(f, "0123456789abcdef"[b & 15u]);
}

static void fb_kv(struct fb *f, const char *key, uint64_t v)
{
    fb_c(f, ' '); fb_s(f, key); fb_c(f, '='); fb_u(f, v);
}

static size_t fb_end(struct fb *f)
{
    if (f->cap < 2) return 0;
    if (f->n + 1 >= f->cap) f->n = f->cap - 2;
    f->p[f->n++] = '\n';
    f->p[f->n] = 0;
    return f->n;
}

static uint32_t rel(uint32_t ms) { return (uint32_t)(ms - t0); }

/* ---------- producer side ---------- */

static struct ev *reserve_ev(uint8_t kind, uint32_t ms)
{
    uint32_t i;
    if (!t0_set) { t0 = ms; t0_set = 1; }
    i = ev_head;
    if (kind >= K_WRITE) {
        if (i + EV_RESERVE >= EV_CAP || burst_left == 0) return 0;
        --burst_left;
    } else if (i >= EV_CAP) return 0;
    ev_head = i + 1;
    {   struct ev *e = &evs[i];
        e->valid = 0; e->ms = ms; e->kind = kind; e->a = e->b = e->c = 0; e->pid = e->x = 0;
        e->v1 = e->v2 = e->v3 = e->v4 = 0; e->t1 = e->t2 = 0;
        for (i = 0; i < HIST; ++i) { e->hp[i] = 0; e->hn[i] = 0; }
        return e;
    }
}

static void publish_ev(struct ev *e) { if (e) { fence(); e->valid = 1; } }

static void add_blob(uint8_t what, uint32_t ms, uint16_t pid, const uint8_t *d, size_t n)
{
    struct blob *b;
    size_t i;
    uint32_t k;
    if (what >= 8 || blob_count[what] >= blob_max[what]) return;
    k = blob_head;
    if (k >= BLOB_CAP || !d) return;
    if (n > sizeof(b->data)) n = sizeof(b->data);
    blob_count[what]++;
    blob_head = k + 1;
    b = &blobs[k];
    b->valid = 0;
    b->ms = ms; b->what = what; b->pid = pid; b->len = (uint8_t)n;
    for (i = 0; i < n; ++i) b->data[i] = d[i];
    fence();
    b->valid = 1;
}

static void hist_add(uint16_t pid)
{
    unsigned i;
    for (i = 0; i < HIST; ++i) {
        if (cur.hn[i] && cur.hp[i] == pid) { cur.hn[i]++; return; }
        if (!cur.hn[i]) { cur.hp[i] = pid; cur.hn[i] = 1; return; }
    }
    cur.hother++;
}

static void cc_check(uint16_t pid, unsigned cc, int disc)
{
    unsigned i;
    for (i = 0; i < 8; ++i) {
        if (cc_seen[i] && cc_pid[i] == pid) {
            if (!disc && cc != (unsigned)((cc_last[i] + 1u) & 15u) && cc != cc_last[i]) { cur.ccerr++; tot.ccerr++; }
            cc_last[i] = (uint8_t)cc;
            return;
        }
    }
    for (i = 0; i < 8; ++i) if (!cc_seen[i]) { cc_seen[i] = 1; cc_pid[i] = pid; cc_last[i] = (uint8_t)cc; return; }
}

static uint64_t pts_of(const uint8_t *q)
{
    return ((uint64_t)((q[0] >> 1) & 7u) << 30) | ((uint64_t)q[1] << 22) | ((uint64_t)(q[2] >> 1) << 15) |
           ((uint64_t)q[3] << 7) | (uint64_t)(q[4] >> 1);
}

static void scan_nals(const uint8_t *q, size_t from, size_t qn, uint32_t ms, struct ev *e)
{
    size_t i;
    uint32_t packed = 0;
    unsigned count = 0;
    for (i = from; i + 3 < qn; ++i) {
        if (q[i] == 0 && q[i + 1] == 0 && q[i + 2] == 1) {
            uint8_t type = (uint8_t)(q[i + 3] & 0x1fu);
            if (count < 4) packed |= (uint32_t)type << (8u * count);
            ++count;
            if (type == 7 || type == 8) {
                size_t end = i + 3, limit = i + 3 + 64;
                if (limit > qn) limit = qn;
                while (end < limit && !(end + 2 < qn && q[end] == 0 && q[end + 1] == 0 && q[end + 2] <= 1 && end > i + 3)) ++end;
                add_blob(type == 7 ? B_SPS : B_PPS, ms, 0, q + i + 3, end - (i + 3));
            }
            i += 2;
        }
    }
    if (e) { e->v2 = packed; e->x = (uint16_t)count; }
}

static void process_packet(const uint8_t *p)
{
    uint16_t pid = (uint16_t)(((unsigned)(p[1] & 0x1fu) << 8) | p[2]);
    int pusi = (p[1] & 0x40) != 0, disc = 0, rai = 0;
    unsigned afc = (unsigned)(p[3] >> 4) & 3u, cc = p[3] & 15u;
    size_t off = 4, qn;
    const uint8_t *q;
    uint32_t index = cur.npk;
    ++cur.npk; ++tot.pk;
    hist_add(pid);
    if (pid == 0x1fffu) { ++cur.nulls; ++tot.nulls; return; }
    if (afc & 2u) {
        unsigned afl = p[4];
        if (afl > 183u) afl = 183u;
        off = 5u + afl;
        if (afl >= 1) {
            unsigned flags = p[5];
            disc = (flags & 0x80u) != 0;
            rai = (flags & 0x40u) != 0;
            if ((flags & 0x10u) && afl >= 7) {
                uint64_t base = ((uint64_t)p[6] << 25) | ((uint64_t)p[7] << 17) | ((uint64_t)p[8] << 9) | ((uint64_t)p[9] << 1) | (uint64_t)(p[10] >> 7);
                uint32_t ext = ((uint32_t)(p[10] & 1u) << 8) | p[11];
                struct ev *e = reserve_ev(K_PCR, cur.ms);
                ++tot.pcr;
                if (e) {
                    e->pid = pid; e->t1 = base * 300u + ext; e->v1 = index; e->b = (uint8_t)disc;
                    publish_ev(e);
                }
            }
        }
    }
    if (afc & 1u) cc_check(pid, cc, disc);
    if (!(afc & 1u) || off >= 188u) return;
    q = p + off;
    qn = 188u - off;
    if (!pusi) return;
    if (pid == 0 && qn >= 12u) {
        size_t s = 1u + q[0];
        if (s + 12u <= qn) {
            const uint8_t *sec = q + s;
            size_t slen = ((size_t)(sec[1] & 0x0fu) << 8) | sec[2], k;
            if (sec[0] == 0 && slen >= 9u) {
                for (k = 8; k + 4 <= 3u + slen - 4u && s + k + 4u <= qn; k += 4) {
                    uint16_t program = (uint16_t)(((unsigned)sec[k] << 8) | sec[k + 1]);
                    if (program != 0) { pmt_pid = (uint16_t)(((unsigned)(sec[k + 2] & 0x1fu) << 8) | sec[k + 3]); break; }
                }
            }
        }
        add_blob(B_PAT, cur.ms, pid, p, 188);
        return;
    }
    if (pid == pmt_pid) { add_blob(B_PMT, cur.ms, pid, p, 188); return; }
    if (qn >= 9u && q[0] == 0 && q[1] == 0 && q[2] == 1) {
        struct ev *e = reserve_ev(K_PES, cur.ms);
        unsigned flags = q[7] >> 6, hl = q[8];
        uint64_t pts = 0, dts = 0;
        if ((flags & 2u) && qn >= 14u) pts = pts_of(q + 9);
        if (flags == 3u && qn >= 19u) dts = pts_of(q + 14);
        ++tot.pes;
        if (e) {
            e->pid = pid; e->a = q[3]; e->b = (uint8_t)flags; e->c = (uint8_t)rai;
            e->t1 = pts; e->t2 = dts; e->v1 = ((uint32_t)q[4] << 8) | q[5]; e->v3 = index;
            if ((q[3] & 0xf0u) == 0xe0u) scan_nals(q, 9u + hl, qn, cur.ms, e);
            publish_ev(e);
        } else if ((q[3] & 0xf0u) == 0xe0u) scan_nals(q, 9u + hl, qn, cur.ms, 0);
    }
}

static size_t find_sync(const uint8_t *d, size_t n)
{
    size_t i, limit = n < 188u ? n : 188u;
    for (i = 0; i < limit; ++i) {
        if (d[i] != 0x47) continue;
        if (i + 188u < n && d[i + 188u] != 0x47) continue;
        if (i + 376u < n && d[i + 376u] != 0x47) continue;
        return i;
    }
    return NOSYNC;
}

static void grant(uint32_t n)
{
    uint32_t room = ev_head + EV_RESERVE >= EV_CAP ? 0 : EV_CAP - EV_RESERVE - ev_head;
    burst_left = n < room ? n : room;
}

void dcc_fcap_set_clock(int ok) { clock_ok = ok != 0; }

static void asm_reset(void) { asm_len = 0; asm_ok = 0; asm_slot = -1; asm_lost = 0; }

void dcc_fcap_open(uint32_t ms, int slot, int iso, const char *path)
{
    struct ev *e;
    if (busy) { ++skipped; asm_lost = 1; return; }
    busy = 1;
    asm_reset();
    if (opens_logged < OPENS_MAX) {
        e = reserve_ev(K_OPEN, ms);
        ++opens_logged;
        if (e) {
            e->a = (uint8_t)slot; e->b = (uint8_t)(iso != 0);
            if (path) {
                uint8_t text[48];
                size_t n = 0;
                while (path[n] && n < sizeof(text)) { text[n] = (uint8_t)path[n]; ++n; }
                add_blob(B_PATH, ms, (uint16_t)slot, text, n);
            }
            publish_ev(e);
        }
    }
    busy = 0;
}

void dcc_fcap_close(uint32_t ms, int slot)
{
    struct ev *e;
    if (busy) { ++skipped; asm_lost = 1; return; }
    busy = 1;
    asm_reset();
    if (opens_logged < OPENS_MAX) {
        e = reserve_ev(K_CLOSE, ms);
        ++opens_logged;
        if (e) { e->a = (uint8_t)slot; publish_ev(e); }
    }
    busy = 0;
}

int dcc_fcap_begin(uint32_t ms, int slot, int segments)
{
    unsigned i;
    if (busy) { ++skipped; asm_lost = 1; return 0; }
    busy = 1;
    if (asm_lost || asm_slot != slot) { asm_reset(); asm_slot = slot; }   /* a write was not seen, or another descriptor: no carried bytes */
    if (!t0_set) { t0 = ms; t0_set = 1; }
    cur.ms = ms; cur.slot = slot;
    cur.len = cur.npk = cur.nulls = cur.ccerr = cur.badsync = cur.left = cur.nosync = cur.analysed = cur.trunc = cur.hother = 0;
    cur.segs = (uint32_t)(segments < 0 ? 0 : segments);
    cur.sync0 = -1;
    for (i = 0; i < HIST; ++i) { cur.hp[i] = 0; cur.hn[i] = 0; }
    if (!have_write || (uint32_t)(ms - last_write_ms) >= GAP_MS) {
        stream_start = ms; win2_done = 0;
        grant(first_stream_done ? BURST_AGAIN : BURST_FIRST);
        first_stream_done = 1;
    } else if (!win2_done && (uint32_t)(ms - stream_start) >= WIN2_MS) {
        win2_done = 1;
        grant(BURST_AGAIN);
    }
    cur.wev = reserve_ev(K_WRITE, ms);
    active = 1;
    return 1;
}

/* One whole packet; at most MAX_PK per write are looked at, the rest is counted. */
static void feed_packet(const uint8_t *p)
{
    if (cur.npk >= MAX_PK) { ++cur.trunc; return; }
    process_packet(p);
}

void dcc_fcap_segment(const void *data, size_t length)
{
    const uint8_t *d = (const uint8_t *)data;
    size_t off = 0, pos, i;
    if (!active) return;
    cur.len += (uint32_t)length;
    if (!d || length == 0) return;
    if (tot.writes < 2 && cur.analysed == 0) add_blob(B_FIRST, cur.ms, 0, d, length < 96u ? length : 96u);
    if (asm_len) {                                   /* finish the packet the previous piece started */
        size_t take = 188u - asm_len;
        if (take > length) take = length;
        for (i = 0; i < take; ++i) asm_buf[asm_len + i] = d[i];
        asm_len += (uint32_t)take;
        off = take;
        if (asm_len < 188u) { cur.left = asm_len; return; }
        asm_len = 0;
        if (asm_buf[0] == 0x47) {
            if (cur.analysed == 0) cur.sync0 = 0;
            ++cur.analysed;
            feed_packet(asm_buf);
        } else { ++cur.badsync; ++tot.badsync; asm_ok = 0; }
    }
    if (off >= length) { cur.left = 0; return; }
    if (asm_ok && d[off] == 0x47) {
        pos = off;
        if (cur.analysed == 0) cur.sync0 = (int32_t)off;
    } else {
        size_t s;
        if (asm_ok) { ++cur.badsync; ++tot.badsync; asm_ok = 0; }
        s = find_sync(d + off, length - off);
        if (s == NOSYNC) {
            ++cur.nosync;
            add_blob(B_RAW, cur.ms, 0, d + off, length - off < 64u ? length - off : 64u);
            cur.left = 0;
            return;
        }
        pos = off + s;
        if (cur.analysed == 0) cur.sync0 = (int32_t)pos;
    }
    asm_ok = 1;
    ++cur.analysed;
    while (length - pos >= 188u) {
        if (cur.npk >= MAX_PK) {                     /* the rest of this write is counted, not looked at */
            size_t more = (length - pos) / 188u;
            cur.trunc += (uint32_t)more;
            pos += more * 188u;
            break;
        }
        if (d[pos] != 0x47) { ++cur.badsync; ++tot.badsync; asm_ok = 0; break; }
        process_packet(d + pos);
        pos += 188u;
    }
    if (asm_ok && pos < length) {
        asm_len = (uint32_t)(length - pos);
        for (i = 0; i < asm_len; ++i) asm_buf[i] = d[pos + i];
    }
    cur.left = asm_len;
}

void dcc_fcap_end(void)
{
    struct ev *e;
    unsigned i;
    if (!active) return;
    ++tot.writes;
    tot.bytes += cur.len;
    if (tot.len_n == 0 || cur.len < tot.len_min) tot.len_min = cur.len;
    if (cur.len > tot.len_max) tot.len_max = cur.len;
    ++tot.len_n;
    if (have_write) {
        uint32_t gap = (uint32_t)(cur.ms - last_write_ms);
        if (gap < GAP_MS) {
            if (tot.gap_n == 0 || gap < tot.gap_min) tot.gap_min = gap;
            if (gap > tot.gap_max) tot.gap_max = gap;
            tot.gap_sum += gap; ++tot.gap_n;
        }
    }
    have_write = 1;
    last_write_ms = cur.ms;
    e = cur.wev;
    if (e) {
        e->a = (uint8_t)cur.slot;
        e->b = (uint8_t)(cur.segs > 255u ? 255u : cur.segs);
        e->c = (uint8_t)(cur.ccerr > 255u ? 255u : cur.ccerr);
        e->pid = (uint16_t)(cur.badsync > 0xffffu ? 0xffffu : cur.badsync);
        e->x = (uint16_t)(cur.hother > 0xffffu ? 0xffffu : cur.hother);
        e->v1 = cur.len; e->v2 = cur.npk; e->v3 = cur.left;
        e->v4 = cur.nosync | (cur.trunc ? 0x80000000u : 0);
        e->t1 = (uint64_t)(uint32_t)cur.sync0;
        for (i = 0; i < HIST; ++i) { e->hp[i] = cur.hp[i]; e->hn[i] = cur.hn[i]; }
        publish_ev(e);
    }
    cur.wev = 0;
    active = 0;
    busy = 0;
}

uint32_t dcc_fcap_events(void) { return ev_head; }

/* Start from nothing (host tests; the radio never calls it). */
void dcc_fcap_reset(void)
{
    unsigned char *p;
    size_t i;
    p = (unsigned char *)evs; for (i = 0; i < sizeof(evs); ++i) p[i] = 0;
    p = (unsigned char *)blobs; for (i = 0; i < sizeof(blobs); ++i) p[i] = 0;
    p = (unsigned char *)&cur; for (i = 0; i < sizeof(cur); ++i) p[i] = 0;
    p = (unsigned char *)&tot; for (i = 0; i < sizeof(tot); ++i) p[i] = 0;
    p = (unsigned char *)&last_sum; for (i = 0; i < sizeof(last_sum); ++i) p[i] = 0;
    for (i = 0; i < 8; ++i) { blob_count[i] = 0; cc_seen[i] = 0; cc_last[i] = 0; cc_pid[i] = 0; }
    ev_head = blob_head = 0; ev_done = blob_done = 0; t0 = 0; t0_set = 0; header_done = 0; busy = 0; active = 0;
    sum_ms = sums_printed = opens_logged = burst_left = stream_start = last_write_ms = skipped = 0;
    sum_init = have_write = win2_done = first_stream_done = 0;
    pmt_pid = 0xffffu;
    asm_reset();
}

/* ---------- consumer side (worker thread) ---------- */

static void fmt_blob(struct fb *f, const struct blob *b)
{
    size_t i;
    fb_s(f, "B t="); fb_u(f, rel(b->ms));
    fb_s(f, " what="); fb_s(f, blob_name[b->what < 8 ? b->what : 0]);
    if (b->what == B_PATH) {
        fb_s(f, " slot="); fb_u(f, b->pid); fb_s(f, " path=");
        for (i = 0; i < b->len; ++i) fb_c(f, b->data[i] >= 0x20 && b->data[i] < 0x7f ? (char)b->data[i] : '?');
        return;
    }
    fb_s(f, " pid="); fb_h(f, b->pid);
    fb_kv(f, "n", b->len);
    fb_s(f, " hex=");
    for (i = 0; i < b->len; ++i) fb_hex2(f, b->data[i]);
}

static void fmt_ev(struct fb *f, const struct ev *e)
{
    unsigned i;
    switch (e->kind) {
    case K_OPEN:
        fb_s(f, "O t="); fb_u(f, rel(e->ms)); fb_kv(f, "slot", e->a); fb_kv(f, "iso", e->b);
        break;
    case K_CLOSE:
        fb_s(f, "X t="); fb_u(f, rel(e->ms)); fb_kv(f, "slot", e->a);
        break;
    case K_WRITE:
        fb_s(f, "W t="); fb_u(f, rel(e->ms)); fb_kv(f, "slot", e->a); fb_kv(f, "n", e->v1); fb_kv(f, "seg", e->b); fb_kv(f, "pk", e->v2);
        fb_s(f, " sync=");
        if ((int32_t)(uint32_t)e->t1 < 0) fb_s(f, "none"); else fb_u(f, (uint32_t)e->t1);
        fb_kv(f, "left", e->v3); fb_kv(f, "cc", e->c); fb_kv(f, "bad", e->pid); fb_kv(f, "nosync", e->v4 & 0x7fffffffu);
        if (e->v4 & 0x80000000u) fb_s(f, " trunc=1");
        fb_s(f, " pids=");
        for (i = 0; i < HIST && e->hn[i]; ++i) {
            if (i) fb_c(f, ',');
            fb_h(f, e->hp[i]); fb_c(f, ':'); fb_u(f, e->hn[i]);
        }
        if (e->x) { fb_s(f, ",other:"); fb_u(f, e->x); }
        break;
    case K_PCR:
        fb_s(f, "C t="); fb_u(f, rel(e->ms)); fb_s(f, " pid="); fb_h(f, e->pid); fb_kv(f, "pcr", e->t1); fb_kv(f, "pk", e->v1); fb_kv(f, "disc", e->b);
        break;
    case K_PES:
        fb_s(f, "P t="); fb_u(f, rel(e->ms)); fb_s(f, " pid="); fb_h(f, e->pid); fb_s(f, " sid="); fb_h(f, e->a);
        if (e->b & 2u) fb_kv(f, "pts", e->t1); else fb_s(f, " pts=-");
        if ((e->b & 3u) == 3u) fb_kv(f, "dts", e->t2); else fb_s(f, " dts=-");
        fb_kv(f, "f", e->b); fb_kv(f, "rai", e->c); fb_kv(f, "len", e->v1); fb_kv(f, "pk", e->v3);
        fb_s(f, " nal=");
        for (i = 0; i < e->x && i < 4u; ++i) { if (i) fb_c(f, ','); fb_h(f, (e->v2 >> (8u * i)) & 0xffu); }
        if (e->x > 4u) { fb_s(f, ",+"); fb_u(f, e->x - 4u); }
        break;
    default:
        fb_s(f, "? kind="); fb_u(f, e->kind);
    }
}

size_t dcc_fcap_next_line(char *out, size_t cap)
{
    struct fb f;
    f.p = out; f.n = 0; f.cap = cap;
    if (!out || cap < 2) return 0;
    if (!header_done) {
        header_done = 1;
        fb_s(&f, "# mst2-eu factory-stream capture v1: structure only (headers, timestamps, PAT/PMT, SPS/PPS), no picture data. clock=");
        fb_s(&f, clock_ok ? "ok" : "none");
        return fb_end(&f);
    }
    if (blob_done < blob_head && blob_done < BLOB_CAP && blobs[blob_done].valid) {
        fence();
        fmt_blob(&f, &blobs[blob_done]);
        ++blob_done;
        return fb_end(&f);
    }
    if (ev_done < ev_head && ev_done < EV_CAP && evs[ev_done].valid) {
        fence();
        fmt_ev(&f, &evs[ev_done]);
        ++ev_done;
        return fb_end(&f);
    }
    return 0;
}

size_t dcc_fcap_summary_line(char *out, size_t cap, uint32_t ms)
{
    struct fb f;
    struct totals now = tot;
    uint32_t dt;
    f.p = out; f.n = 0; f.cap = cap;
    if (!out || cap < 2 || !t0_set) return 0;
    if (!sum_init) { sum_init = 1; sum_ms = ms; last_sum = now; return 0; }
    dt = (uint32_t)(ms - sum_ms);
    if (dt < SUMMARY_MS) return 0;
    sum_ms = ms;
    if (now.writes == last_sum.writes || sums_printed >= SUMMARY_MAX) { last_sum = now; tot.gap_n = tot.gap_sum = tot.gap_min = tot.gap_max = 0; tot.len_min = tot.len_max = tot.len_n = 0; return 0; }
    ++sums_printed;
    fb_s(&f, "S t="); fb_u(&f, rel(ms)); fb_kv(&f, "dt", dt);
    fb_kv(&f, "w", now.writes - last_sum.writes); fb_kv(&f, "B", now.bytes - last_sum.bytes);
    fb_kv(&f, "pk", now.pk - last_sum.pk); fb_kv(&f, "null", now.nulls - last_sum.nulls);
    fb_kv(&f, "pes", now.pes - last_sum.pes); fb_kv(&f, "pcr", now.pcr - last_sum.pcr);
    fb_kv(&f, "cc", now.ccerr - last_sum.ccerr); fb_kv(&f, "bad", now.badsync - last_sum.badsync);
    fb_s(&f, " len="); fb_u(&f, now.len_min); fb_c(&f, '-'); fb_u(&f, now.len_max);
    fb_s(&f, " gap="); fb_u(&f, now.gap_min); fb_c(&f, '-'); fb_u(&f, now.gap_max); fb_c(&f, '/'); fb_u(&f, udiv32(now.gap_sum, now.gap_n));
    fb_kv(&f, "skipped", skipped);
    last_sum = now;
    tot.gap_n = tot.gap_sum = tot.gap_min = tot.gap_max = 0;
    tot.len_min = tot.len_max = tot.len_n = 0;
    return fb_end(&f);
}
