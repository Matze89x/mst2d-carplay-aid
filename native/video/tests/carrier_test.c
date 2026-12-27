/* Host test of the carrier (src/dcc_carrier.c): the re-aligner, the packet exchange, the states, the PMT patch, the producer.
 *
 * A model of the factory writes a constant-rate stream (PAT, PMT with the AVC descriptor, PCR, video PES with PTS/DTS, null packets) in the pieces the
 * factory really uses (4 + 184 bytes, 4 + 19 + 165 for the first packet of a picture, whole packets for PAT/PMT/PCR) or in any other pieces. A model
 * of the hook decides per call between "hand to the device untouched" and "carrier". What reaches the fake device is compared packet by packet with
 * what went in: the packets of PAT, PCR and every other PID must be identical, the PMT identical or patched with a valid CRC (checked with a second,
 * table-driven CRC implementation), the video and null packets identical or exchanged, and the continuity counter of the video PID must run on
 * without a gap through every start and every return. */
#define _DEFAULT_SOURCE 1
#include "dcc_carrier.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#define PKT 188u
#define MASK33 0x1ffffffffull

static int failures, checks;
#define CHECK(cond, what) do { ++checks; if (!(cond)) { ++failures; printf("  FAIL %s  (line %d)\n", what, __LINE__); } } while (0)
#define SECTION(name) printf("%s\n", name)

/* ---- an independent CRC-32/MPEG-2 (table driven, different code path from the one under test) ---- */
static uint32_t crc_table[256];
static void crc_init(void)
{
    unsigned i, k;
    for (i = 0; i < 256; ++i) {
        uint32_t c = (uint32_t)i << 24;
        for (k = 0; k < 8; ++k) c = (c & 0x80000000u) ? (c << 1) ^ 0x04c11db7u : (c << 1);
        crc_table[i] = c;
    }
}
static uint32_t ref_crc(const uint8_t *d, size_t n)
{
    uint32_t c = 0xffffffffu;
    size_t i;
    for (i = 0; i < n; ++i) c = (c << 8) ^ crc_table[((c >> 24) ^ d[i]) & 0xffu];
    return c;
}

static uint32_t rng = 0x12345678u;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }

/* ---- time stamps ---- */
static void put_ts(uint8_t *q, unsigned prefix, uint64_t v)
{
    v &= MASK33;
    q[0] = (uint8_t)((prefix << 4) | (((v >> 30) & 7u) << 1) | 1u); q[1] = (uint8_t)(v >> 22);
    q[2] = (uint8_t)((((v >> 15) & 0x7fu) << 1) | 1u); q[3] = (uint8_t)(v >> 7); q[4] = (uint8_t)(((v & 0x7fu) << 1) | 1u);
}
static uint64_t get_ts(const uint8_t *b)
{
    return ((uint64_t)((b[0] >> 1) & 7u) << 30) | ((uint64_t)b[1] << 22) | ((uint64_t)(b[2] >> 1) << 15) | ((uint64_t)b[3] << 7) | (uint64_t)(b[4] >> 1);
}

static unsigned pid_of(const uint8_t *p) { return ((unsigned)(p[1] & 0x1fu) << 8) | p[2]; }

/* ====================================================================================================================================== */
/* the factory                                                                                                                            */
/* ====================================================================================================================================== */

#define VPID 0x11u
#define PMTPID 0x10u
#define PCRPID 0x1000u

struct fgen {
    unsigned n, vcc, pat_cc, pmt_cc;
    uint64_t pts, pcr;
    unsigned frame, left, nulls_left, pmt_version;
    unsigned vpid, pcrpid;
    unsigned idr_every, pic_pk, idr_pk, nulls;
    uint8_t profile, compat, level;
    unsigned pes_len;
    int first;            /* the packet just made is the first of a picture */
    int has_pts;
    int idr;              /* the picture just started is a key frame */
    unsigned psi_every;
};

static void fgen_init(struct fgen *g)
{
    memset(g, 0, sizeof(*g));
    g->vpid = VPID; g->pcrpid = PCRPID;
    g->pts = 900000; g->pcr = 800000;
    g->idr_every = 5; g->pic_pk = 7; g->idr_pk = 19; g->nulls = 9;
    g->profile = 0x42; g->compat = 0x80; g->level = 0x32;
    g->pes_len = 0x1234;
    g->psi_every = 40;
}

static void hdr(uint8_t *p, unsigned pid, int pusi, unsigned afc, unsigned cc)
{
    memset(p, 0xff, PKT);
    p[0] = 0x47; p[1] = (uint8_t)((pusi ? 0x40 : 0) | ((pid >> 8) & 0x1f)); p[2] = (uint8_t)pid; p[3] = (uint8_t)((afc << 4) | (cc & 15));
}

static void put_section_crc(uint8_t *s, size_t n)
{
    uint32_t c = ref_crc(s, n);
    s[n] = (uint8_t)(c >> 24); s[n + 1] = (uint8_t)(c >> 16); s[n + 2] = (uint8_t)(c >> 8); s[n + 3] = (uint8_t)c;
}

/* the PMT of our own car (measurement): PCR PID 0x1000, H.264 on 0x11 with a timing descriptor (0x2a) and the AVC descriptor (0x28) */
static void make_pmt(struct fgen *g, uint8_t *p)
{
    static const uint8_t body[] = { 0x00, 0x02, 0xb0, 0x21, 0x00, 0x01, 0xc1, 0x00, 0x00, 0xf0, 0x00, 0xf0, 0x00, 0x1b, 0xe0, 0x11, 0xf0, 0x0f,
                                    0x2a, 0x07, 0x7f, 0xff, 0x00, 0x00, 0x05, 0xdd, 0xdf, 0x28, 0x04, 0x42, 0x80, 0x32, 0x3f, 0, 0, 0, 0 };
    hdr(p, PMTPID, 1, 1, g->pmt_cc++);
    memcpy(p + 4, body, sizeof(body));
    p[4 + 6] = (uint8_t)(0xc0 | ((g->pmt_version & 31u) << 1) | 1u);
    p[4 + 9] = (uint8_t)(0xe0 | ((g->pcrpid >> 8) & 0x1f)); p[4 + 10] = (uint8_t)g->pcrpid;
    p[4 + 14] = (uint8_t)(0xe0 | ((g->vpid >> 8) & 0x1f)); p[4 + 15] = (uint8_t)g->vpid;
    p[4 + 29] = g->profile; p[4 + 30] = g->compat; p[4 + 31] = g->level;
    put_section_crc(p + 5, 3u + 0x21u - 4u);
}

static void make_pat(struct fgen *g, uint8_t *p)
{
    static const uint8_t body[] = { 0x00, 0x00, 0xb0, 0x0d, 0x00, 0x01, 0xc1, 0x00, 0x00, 0x00, 0x01, 0xe0, 0x10, 0, 0, 0, 0 };
    hdr(p, 0, 1, 1, g->pat_cc++);
    memcpy(p + 4, body, sizeof(body));
    p[4 + 11] = (uint8_t)(0xe0 | ((PMTPID >> 8) & 0x1f)); p[4 + 12] = (uint8_t)PMTPID;
    put_section_crc(p + 5, 12);
}

static void make_pcr(struct fgen *g, uint8_t *p, unsigned pid)
{
    uint64_t b = g->pcr & MASK33;
    hdr(p, pid, 0, 2, 0);
    p[4] = 183; p[5] = 0x10;
    p[6] = (uint8_t)(b >> 25); p[7] = (uint8_t)(b >> 17); p[8] = (uint8_t)(b >> 9); p[9] = (uint8_t)(b >> 1); p[10] = (uint8_t)(((b & 1) << 7) | 0x7e); p[11] = 0;
}

static void filler(uint8_t *d, size_t n) { size_t i; for (i = 0; i < n; ++i) d[i] = (uint8_t)(0x80u | (rnd() & 0x7fu)); }

/* the next packet of the factory stream */
static void fgen_next(struct fgen *g, uint8_t *p)
{
    unsigned phase = g->n % g->psi_every;
    g->first = 0; g->has_pts = 0;
    g->pcr += 155;
    if (phase == 0) { make_pat(g, p); ++g->n; return; }
    if (phase == 1) { make_pmt(g, p); ++g->n; return; }
    if (phase == 2 || phase == 21) { make_pcr(g, p, g->pcrpid); ++g->n; return; }
    ++g->n;
    if (g->left == 0 && g->nulls_left == 0) {      /* a new picture */
        g->idr = (g->frame % g->idr_every) == 0;
        g->left = g->idr ? g->idr_pk : g->pic_pk;
        g->nulls_left = g->nulls;
        g->first = 1;
    }
    if (g->left) {
        uint8_t *q;
        hdr(p, g->vpid, g->first, 1, g->vcc++);
        q = p + 4;
        filler(q, 184);
        if (g->first) {
            static const uint8_t idr_nals[] = { 0, 0, 0, 1, 0x09, 0xf0, 0, 0, 0, 1, 0x67, 0x42, 0x80, 0x32, 0xaa, 0, 0, 0, 1, 0x68, 0xce, 0x3c, 0x80, 0, 0, 0, 1, 0x65 };
            static const uint8_t p_nals[] = { 0, 0, 0, 1, 0x09, 0xf0, 0, 0, 0, 1, 0x41 };
            q[0] = 0; q[1] = 0; q[2] = 1; q[3] = 0xe0; q[4] = (uint8_t)(g->pes_len >> 8); q[5] = (uint8_t)g->pes_len; q[6] = 0x80; q[7] = 0xc0; q[8] = 10;
            put_ts(q + 9, 3, g->pts); put_ts(q + 14, 1, g->pts - 2);
            if (g->idr) memcpy(q + 19, idr_nals, sizeof(idr_nals)); else memcpy(q + 19, p_nals, sizeof(p_nals));
            g->has_pts = 1;
            g->pts += 3600;
            ++g->frame;
        }
        --g->left;
        return;
    }
    hdr(p, 0x1fff, 0, 1, 0);
    --g->nulls_left;
}

/* ====================================================================================================================================== */
/* the hook model: what goes in, what reaches the device                                                                                  */
/* ====================================================================================================================================== */

#define BIG (8u * 1024u * 1024u)

struct env {
    struct dcc_car *car;
    struct fgen g;
    uint32_t now;
    uint8_t *in;  size_t in_n;      /* what the factory wrote */
    uint8_t *dev; size_t dev_n;     /* what reached the device */
    long accept_max;                /* sink: most bytes per call (-1: all) */
    int accept_zero;                /* sink: takes nothing */
    int sink_fail;                  /* sink: fails */
    size_t sink_calls, sink_biggest;
    int raw_fail;
    int no_beat;                    /* the controller does not beat */
    long last_feed;
    int feed_errors;
    int deliver_mode;               /* 0 factory pieces, 1 whole packets, 2 random pieces, 3 single bytes, 4 big blocks */
    unsigned step_ms;
    /* what the factory delivered, packet by packet */
    unsigned pk_n;
    uint8_t *pk_in;
    uint32_t *pk_time;
    uint8_t *pk_kind;               /* bit 0: first packet of a picture with a PTS */
    uint64_t *pk_pts;
    uint8_t *pk_idr;
};

static struct env *env_new(void)
{
    struct env *e = calloc(1, sizeof(*e));
    e->car = calloc(1, sizeof(struct dcc_car));
    e->in = malloc(BIG); e->dev = malloc(BIG);
    e->pk_in = malloc(BIG); e->pk_time = calloc(BIG / PKT + 8, sizeof(uint32_t)); e->pk_kind = calloc(BIG / PKT + 8, 1);
    e->pk_pts = calloc(BIG / PKT + 8, sizeof(uint64_t)); e->pk_idr = calloc(BIG / PKT + 8, 1);
    dcc_car_init(e->car);
    fgen_init(&e->g);
    e->now = 50000;
    e->accept_max = -1;
    e->step_ms = 2;
    return e;
}
static void env_free(struct env *e)
{
    free(e->car); free(e->in); free(e->dev); free(e->pk_in); free(e->pk_time); free(e->pk_kind); free(e->pk_pts); free(e->pk_idr); free(e);
}

static long env_sink(const uint8_t *d, size_t n, void *o)
{
    struct env *e = (struct env *)o;
    size_t take = n;
    ++e->sink_calls;
    if (n > e->sink_biggest) e->sink_biggest = n;
    if (e->sink_fail) return -1;
    if (e->accept_zero) return 0;
    if (e->accept_max >= 0 && take > (size_t)e->accept_max) take = (size_t)e->accept_max;
    if (e->dev_n + take > BIG) return -1;
    memcpy(e->dev + e->dev_n, d, take);
    e->dev_n += take;
    return (long)take;
}

static void env_heartbeat(struct env *e) { dcc_car_heartbeat(e->car, e->now); }

/* one write call of the factory, handled as the hook does */
static void env_write(struct env *e, const uint8_t *d, size_t n)
{
    if (e->in_n + n > BIG) { puts("test buffer full"); exit(2); }
    memcpy(e->in + e->in_n, d, n);
    e->in_n += n;
    if (!e->car->enabled) {
        memcpy(e->dev + e->dev_n, d, n);
        e->dev_n += n;
    } else if (dcc_car_engaged(e->car, e->now)) {
        long r = dcc_car_feed(e->car, d, n, e->now, env_sink, e);
        e->last_feed = r;
        if (r < 0) ++e->feed_errors;
    } else {
        if (e->dev_n + n > BIG) { puts("device buffer full"); exit(2); }
        memcpy(e->dev + e->dev_n, d, n);
        e->dev_n += n;
        dcc_car_observe(e->car, d, n, e->now);
    }
}

/* gives the written bytes of the factory (all of them) to the carrier in the pieces of the mode */
static void deliver(struct env *e, const uint8_t *p, int pes_first)
{
    size_t off = 0;
    switch (e->deliver_mode) {
    case 0:
        if (pid_of(p) == 0 || pid_of(p) == PMTPID || pid_of(p) == PCRPID) { env_write(e, p, PKT); break; }
        env_write(e, p, 4);
        if (pes_first) { env_write(e, p + 4, 19); env_write(e, p + 23, 165); } else env_write(e, p + 4, 184);
        break;
    case 1: env_write(e, p, PKT); break;
    case 2:
        while (off < PKT) { size_t n = 1u + rnd() % 120u; if (off + n > PKT) n = PKT - off; env_write(e, p + off, n); off += n; }
        break;
    case 3: for (off = 0; off < PKT; ++off) env_write(e, p + off, 1); break;
    default: env_write(e, p, PKT); break;
    }
}

static void env_packets(struct env *e, unsigned count)
{
    unsigned i;
    for (i = 0; i < count; ++i) {
        uint8_t p[PKT];
        fgen_next(&e->g, p);
        memcpy(e->pk_in + (size_t)e->pk_n * PKT, p, PKT);
        e->pk_time[e->pk_n] = e->now;
        e->pk_kind[e->pk_n] = (uint8_t)(e->g.has_pts ? 1 : 0);
        e->pk_pts[e->pk_n] = e->g.has_pts ? e->g.pts - 3600 : 0;
        e->pk_idr[e->pk_n] = (uint8_t)(e->g.has_pts && e->g.idr);
        ++e->pk_n;
        deliver(e, p, e->g.first);
        e->now += e->step_ms;
        if (!e->no_beat && (i & 7u) == 0) env_heartbeat(e);
    }
}

/* delivers whatever is still held back (the queue) */
static void env_flush(struct env *e) { if (e->car->engaged) (void)dcc_car_feed(e->car, NULL, 0, e->now, env_sink, e); }

/* ---- the phone side ---- */
struct pushed { uint8_t *d; size_t n; uint64_t pts; int key; };
static struct pushed pushed[4000];
static unsigned pushed_n;
static uint64_t phone_pts = 5000;

static void make_au(uint8_t *au, size_t n, int key, uint8_t profile, uint8_t compat, uint8_t level)
{
    static const uint8_t k1[] = { 0, 0, 0, 1, 0x67 };
    static const uint8_t k2[] = { 0, 0, 0, 1, 0x68, 0xce, 0x3c, 0x80, 0, 0, 0, 1, 0x65 };
    size_t i = 0;
    if (key) {
        memcpy(au, k1, 5); au[5] = profile; au[6] = compat; au[7] = level; au[8] = 0xa5; au[9] = 0x91;
        memcpy(au + 10, k2, sizeof(k2)); i = 10 + sizeof(k2);
    } else { au[0] = 0; au[1] = 0; au[2] = 0; au[3] = 1; au[4] = 0x41; i = 5; }
    for (; i < n; ++i) au[i] = (uint8_t)(0x80u | (rnd() & 0x7fu));
}

static int push(struct env *e, size_t n, int key, uint8_t profile, uint8_t compat, uint8_t level)
{
    uint8_t *au = malloc(n);
    int rc;
    make_au(au, n, key, profile, compat, level);
    phone_pts += 3600;
    rc = dcc_car_push_au(e->car, au, n, phone_pts, key, e->now);
    if (rc == 0 && pushed_n < 4000) { pushed[pushed_n].d = au; pushed[pushed_n].n = n; pushed[pushed_n].pts = phone_pts; pushed[pushed_n].key = key; ++pushed_n; }
    else free(au);
    return rc;
}
static void pushed_clear(void) { unsigned i; for (i = 0; i < pushed_n; ++i) free(pushed[i].d); pushed_n = 0; }
static int push_key(struct env *e, size_t n) { return push(e, n, 1, 0x64, 0x00, 0x1f); }
static int push_delta(struct env *e, size_t n) { return push(e, n, 0, 0x64, 0x00, 0x1f); }

static void session(struct env *e)
{
    dcc_car_set_enabled(e->car, 1);
    env_heartbeat(e);
    dcc_car_session_begin(e->car, e->now);
}

/* ====================================================================================================================================== */
/* the checker                                                                                                                            */
/* ====================================================================================================================================== */

struct report {
    unsigned packets, same, video_swapped, null_swapped, nulled, pmt_patched, pmt_same;
    unsigned bad_other, bad_pmt, bad_len, cc_errors, first_swap, last_swap, pes_bad;
    unsigned ours_first[600];
    unsigned ours_first_n;
    uint64_t ours_pts[600];
    int stream_ok;
};

static int is_ours_start(const uint8_t *p)   /* the first packet of a ring unit: PES length 0 */
{
    unsigned off = (p[3] & 0x20) ? 5u + p[4] : 4u;
    return pid_of(p) == VPID && (p[1] & 0x40) && off + 19u <= PKT && p[off] == 0 && p[off + 1] == 0 && p[off + 2] == 1 && p[off + 4] == 0 && p[off + 5] == 0 && p[off + 6] == 0x80;
}

/* Compares the device stream with the input packet by packet. */
static void check_stream(struct env *e, struct report *r, int allow_pmt_patch)
{
    unsigned i, last_cc = 99;
    int have_cc = 0;
    memset(r, 0, sizeof(*r));
    r->stream_ok = (e->dev_n == e->in_n) && (e->dev_n % PKT == 0);
    r->packets = (unsigned)(e->dev_n / PKT);
    if (r->packets > e->pk_n) r->packets = e->pk_n;
    for (i = 0; i < r->packets; ++i) {
        const uint8_t *in = e->pk_in + (size_t)i * PKT, *out = e->dev + (size_t)i * PKT;
        unsigned pin = pid_of(in), pout = pid_of(out);
        if (memcmp(in, out, PKT) == 0) {
            ++r->same;
        } else if (pin == PMTPID && allow_pmt_patch) {
            const uint8_t *s = out + 5;
            unsigned total = 3u + (((unsigned)(s[1] & 15) << 8) | s[2]);
            if (pout != PMTPID || ref_crc(s, total) != 0 || memcmp(in, out, 4) != 0) ++r->bad_pmt; else ++r->pmt_patched;
            /* only the version, the three descriptor bytes and the CRC may differ */
            {   unsigned k, diff = 0;
                for (k = 5; k < PKT; ++k) if (in[k] != out[k] && !(k == 5 + 5 || (k >= 4 + 29 && k <= 4 + 31) || (k >= 5 + total - 4 && k < 5 + total))) ++diff;
                if (diff) ++r->bad_pmt;
            }
        } else if (pin == VPID || pin == 0x1fff) {
            if (pout == VPID && is_ours_start(out)) { if (!r->first_swap) r->first_swap = i + 1; r->last_swap = i + 1; if (r->ours_first_n < 600) { unsigned off = (out[3] & 0x20) ? 5u + out[4] : 4u; r->ours_first[r->ours_first_n] = i; r->ours_pts[r->ours_first_n++] = get_ts(out + off + 9); } }
            if (pout == VPID) { if (pin == VPID) ++r->video_swapped; else ++r->null_swapped; }
            else if (pout == 0x1fff && pin == VPID) ++r->nulled;
            else ++r->bad_other;
        } else ++r->bad_other;
        if (pout == VPID) {
            unsigned cc = out[3] & 15u, payload = (out[3] >> 4) & 1u;
            if (have_cc && payload && cc != ((last_cc + 1u) & 15u)) ++r->cc_errors;
            if (payload) { last_cc = cc; have_cc = 1; }
        }
    }
}

/* Reassembles the units of the ring from the device stream (PES length 0) and compares them with what was pushed. Returns the number of equal units.
 * Packets of other PIDs in between (PAT, PMT, PCR, null) do not end a unit; a unit ends at the next packet that starts a PES on the video PID. */
static unsigned verify_units(struct env *e, unsigned first_expected, unsigned *mismatches, unsigned *pts_bad, uint64_t expected_first_pts)
{
    unsigned i, equal = 0, idx = first_expected, total = (unsigned)(e->dev_n / PKT);
    uint8_t *unit = malloc(BIG / 8);
    size_t un = 0;
    int in_unit = 0, have_base = 0;
    uint64_t pts = 0, dts = 0, base_ring = 0;
    *mismatches = 0; *pts_bad = 0;
    for (i = 0; i <= total; ++i) {
        const uint8_t *p = e->dev + (size_t)i * PKT;
        int end = (i == total);
        int pusi = !end && pid_of(p) == VPID && (p[1] & 0x40);
        if ((end || pusi) && in_unit) {
            if (idx < pushed_n && un == pushed[idx].n) {
                if (memcmp(unit, pushed[idx].d, un) == 0) ++equal; else ++*mismatches;
                if (!have_base) { have_base = 1; base_ring = pushed[idx].pts; }
                if (pts != dts) ++*pts_bad;
                if (((pushed[idx].pts - base_ring + expected_first_pts) & MASK33) != pts) ++*pts_bad;
            } else ++*mismatches;
            ++idx;
            in_unit = 0; un = 0;
        }
        if (end || pid_of(p) != VPID) continue;
        {   unsigned off = (p[3] & 0x20) ? 5u + p[4] : 4u;
            if (pusi && is_ours_start(p)) {
                pts = get_ts(p + off + 9); dts = get_ts(p + off + 14);
                in_unit = 1; un = 0;
                memcpy(unit + un, p + off + 19, PKT - off - 19); un += PKT - off - 19;
            } else if (!pusi && in_unit) {
                memcpy(unit + un, p + off, PKT - off); un += PKT - off;
            }
        }
    }
    free(unit);
    return equal;
}

static unsigned count_state(const struct env *e, unsigned to)
{
    unsigned i, n = e->car->trans_head, k = 0;
    unsigned from = n > DCC_CAR_TRANS ? n - DCC_CAR_TRANS : 0;
    for (i = from; i < n; ++i) if (e->car->trans[i & (DCC_CAR_TRANS - 1u)].to == to) ++k;
    return k;
}

/* ====================================================================================================================================== */
/* the tests                                                                                                                              */
/* ====================================================================================================================================== */

static void test_crc(void)
{
    uint8_t buf[300];
    unsigned i, k;
    SECTION("CRC");
    CHECK(dcc_car_crc32((const uint8_t *)"123456789", 9) == 0x0376e6e7u, "CRC-32/MPEG-2 check value");
    CHECK(ref_crc((const uint8_t *)"123456789", 9) == 0x0376e6e7u, "the reference implementation has the check value too");
    for (i = 0; i < 200; ++i) {
        size_t n = rnd() % 300u;
        for (k = 0; k < n; ++k) buf[k] = (uint8_t)rnd();
        if (dcc_car_crc32(buf, n) != ref_crc(buf, n)) break;
    }
    CHECK(i == 200, "200 random buffers: both implementations agree");
}

/* the ring packets of one pushed access unit, taken from the ring directly */
static void test_packetizer(void)
{
    static struct dcc_car *c;
    static const size_t sizes[] = { 1, 100, 164, 165, 166, 183 - 19, 184 - 19 - 1, 184 - 19, 185 - 19, 2 * 184 - 19 - 1, 2 * 184 - 19, 2 * 184 - 18, 1000, 4607, 4608, 4609, 20000 };
    unsigned s;
    int ok = 1, ok_meta = 1, ok_hdr = 1;
    SECTION("packetizer");
    c = calloc(1, sizeof(*c));
    dcc_car_init(c);
    dcc_car_session_begin(c, 1000);
    for (s = 0; s < sizeof(sizes) / sizeof(sizes[0]); ++s) {
        size_t n = sizes[s], total = 19 + n, pk = (total + 183) / 184, got = 0;
        uint8_t *au = malloc(n), *rebuilt = malloc(total + 400);
        uint32_t t0 = c->tail;
        int rc;
        make_au(au, n < 14 ? 14 : n, 1, 0x64, 0, 0x1f);
        if (n < 24) memset(au, 0x90, n);
        rc = dcc_car_push_au(c, au, n, 123456789012ull + s * 3600, 1, 1000 + s);
        if (rc != 0) { ok = 0; free(au); free(rebuilt); continue; }
        if (c->tail - t0 != pk) ok = 0;
        {   uint32_t q;
            for (q = 0; q < pk; ++q) {
                const uint8_t *p = c->ring[(t0 + q) & DCC_CAR_RING_MASK];
                unsigned afc = (p[3] >> 4) & 3u, off = 4;
                if (p[0] != 0x47 || ((p[1] & 0x40) != 0) != (q == 0) || p[2] != 0x11 || (p[1] & 0x1f) != 0) ok_hdr = 0;
                if (q + 1 < pk && afc != 1) ok_hdr = 0;
                if (afc & 2) {
                    unsigned afl = p[4], z;
                    off = 5 + afl;
                    if (afl > 183) ok_hdr = 0;
                    if (afl >= 1 && p[5] != 0) ok_hdr = 0;
                    for (z = 6; z < off; ++z) if (p[z] != 0xff) ok_hdr = 0;
                    if (q + 1 != pk) ok_hdr = 0;
                }
                memcpy(rebuilt + got, p + off, PKT - off); got += PKT - off;
            }
        }
        if (got != total || memcmp(rebuilt, "\0\0\1\xe0\0\0\x80\xc0\x0a", 9) != 0) ok_hdr = 0;
        else {
            uint64_t pts = 123456789012ull + s * 3600;
            if (get_ts(rebuilt + 9) != (pts & MASK33) || get_ts(rebuilt + 14) != (pts & MASK33)) ok_hdr = 0;
            if ((rebuilt[9] >> 4) != 3 || (rebuilt[14] >> 4) != 1) ok_hdr = 0;
            if (memcmp(rebuilt + 19, au, n) != 0) ok_hdr = 0;
        }
        {   const struct dcc_car_meta *m = &c->meta[t0 & DCC_CAR_RING_MASK];
            if (m->pk != pk || !(m->flags & DCC_CAR_F_START) || !(m->flags & DCC_CAR_F_KEY) || m->pts_lo != (uint32_t)(123456789012ull + s * 3600) || m->pts_hi != (uint32_t)((123456789012ull + s * 3600) >> 32)) ok_meta = 0;
            if (!(c->meta[(t0 + (uint32_t)pk - 1) & DCC_CAR_RING_MASK].flags & DCC_CAR_F_END)) ok_meta = 0;
        }
        free(au); free(rebuilt);
        c->head = c->tail;   /* the test reads the ring itself */
    }
    CHECK(ok, "every size is accepted and takes ceil((19 + n) / 184) packets");
    CHECK(ok_hdr, "PUSI only on the first packet, payload only, stuffing only in the last packet, PES header 19 bytes (start code, length 0, flags 80 C0, header length 10), PTS = DTS, picture bytes unchanged");
    CHECK(ok_meta, "metadata: packet count, start/key/end flags, 64-bit PTS");
    CHECK(c->stats.au_pk_max >= 109, "largest unit counted");
    free(c);
}

static void test_sps(void)
{
    struct dcc_car *c = calloc(1, sizeof(*c));
    uint8_t au[6000];
    int rc;
    SECTION("SPS/PPS scan and profile table");
    dcc_car_init(c);
    dcc_car_session_begin(c, 10);
    make_au(au, 3000, 1, 0x64, 0x00, 0x1f);
    rc = dcc_car_push_au(c, au, 3000, 100, 1, 10);
    CHECK(rc == 0 && c->cur_prof == 0 && c->prof[0].profile == 0x64 && c->prof[0].compat == 0 && c->prof[0].level == 0x1f, "SPS values found (profile 0x64, level 0x1f)");
    CHECK(c->meta[0].prof == 0 && c->stats.cfg_gen == 1 && c->stats.sps_found == 1, "unit carries the profile index, configuration generation 1");
    c->head = c->tail;
    rc = dcc_car_push_au(c, au, 3000, 200, 1, 11);
    CHECK(rc == 0 && c->stats.cfg_gen == 1 && c->cur_prof == 0, "the same SPS/PPS: same index, same generation");
    c->head = c->tail;
    make_au(au, 3000, 1, 0x42, 0xc0, 0x28);
    rc = dcc_car_push_au(c, au, 3000, 300, 1, 12);
    CHECK(rc == 0 && c->cur_prof == 1 && c->prof[1].profile == 0x42 && c->stats.cfg_gen == 2, "another SPS: new index, generation 2");
    c->head = c->tail;
    make_au(au, 3000, 0, 0, 0, 0);
    rc = dcc_car_push_au(c, au, 3000, 400, 0, 13);
    CHECK(rc == 0 && c->meta[(c->tail - 1u) & DCC_CAR_RING_MASK].flags != 0 && c->meta[(c->tail - 17u) & DCC_CAR_RING_MASK].prof <= 1, "a delta frame without SPS keeps the current profile");
    c->head = c->tail;
    /* an SPS behind the first 4608 bytes is not seen */
    memset(au, 0x55, sizeof(au));
    make_au(au + 4700, 100, 1, 0x4d, 0, 0x1e);
    au[0] = 0; au[1] = 0; au[2] = 0; au[3] = 1; au[4] = 0x65;
    rc = dcc_car_push_au(c, au, 5000, 500, 1, 14);
    CHECK(rc == 0 && c->stats.sps_missing == 1 && c->cur_prof == 1, "SPS only after byte 4608: not found, previous profile kept, counted");
    c->head = c->tail;
    {   unsigned i;
        for (i = 0; i < 12; ++i) {
            make_au(au, 500, 1, (uint8_t)(0x40 + i), 0, 0x1f);
            (void)dcc_car_push_au(c, au, 500, 600 + i, 1, 15);
            c->head = c->tail;
        }
        CHECK(c->cur_prof < DCC_CAR_PROFILES, "a full profile table never gives an index outside the table");
    }
    free(c);
}

static void test_producer_limits(void)
{
    struct env *e = env_new();
    uint8_t *big = malloc(DCC_CAR_AU_MAX + 10);
    unsigned i;
    int rc;
    SECTION("producer limits");
    session(e);
    CHECK(dcc_car_push_au(e->car, NULL, 10, 1, 1, 0) == -1 && dcc_car_push_au(e->car, big, 0, 1, 1, 0) == -1, "no data / no length: invalid");
    memset(big, 1, DCC_CAR_AU_MAX + 10);
    CHECK(dcc_car_push_au(e->car, big, DCC_CAR_AU_MAX + 1, 1, 1, 0) == -1 && e->car->stats.au_invalid == 3, "above 12 MB: invalid, counted");
    CHECK(push_delta(e, 500) == -3 && e->car->stats.au_waiting == 1, "a delta frame while a key frame is wanted is not queued");
    CHECK(push_key(e, 2000) == 0 && e->car->want_key == 0, "key frame queued, wanted no more");
    CHECK(push_delta(e, 500) == 0, "delta frame now accepted");
    /* beta.26: a backlog above 1536 packets is NOT refused any more (the output deals with it); only a unit that does not fit into the 4096 packets of the ring is */
    rc = 0;
    for (i = 0; i < 12 && rc == 0 && dcc_car_backlog_ring(e->car) <= DCC_CAR_QUEUE_MAX; ++i) rc = push_delta(e, 50000);
    CHECK(rc == 0 && dcc_car_backlog_ring(e->car) > DCC_CAR_QUEUE_MAX && e->car->dropped == 0 && e->car->stats.au_refused_full == 0, "units are accepted above a backlog of 1536 packets");
    rc = 0;
    for (i = 0; i < 30 && rc == 0; ++i) rc = push_delta(e, 100000);
    CHECK(rc == -2 && e->car->dropped == 1 && e->car->want_key == 1 && e->car->stats.au_refused_full == 1, "backlog + unit above 4096 packets: refused, dropped counted, a key frame is wanted");
    CHECK(dcc_car_backlog_ring(e->car) <= DCC_CAR_RING_LIMIT && dcc_car_backlog_ring(e->car) + 544u > DCC_CAR_RING_LIMIT, "the backlog reached the ring (4096) and never exceeds it");
    CHECK(push_delta(e, 100) == -3, "after a refusal delta frames wait for the next key frame");
    CHECK(dcc_car_push_au(e->car, big, 1500000, 1, 1, 0) == -2 && e->car->stats.au_refused_big == 1, "a unit that can never fit is refused");
    CHECK(e->car->tail - e->car->head <= DCC_CAR_RING_LIMIT, "tail - head stays inside the ring");
    {   /* exactly the ring: a unit of 4096 packets fits into an empty ring, one byte more (4097 packets) does not */
        e->car->head = e->car->tail;
        CHECK(dcc_car_push_au(e->car, big, DCC_CAR_RING_LIMIT * 184u - DCC_CAR_PES_HEADER, 100, 1, 0) == 0 && dcc_car_backlog_ring(e->car) == DCC_CAR_RING_LIMIT, "a unit of exactly 4096 packets fits an empty ring");
        e->car->head = e->car->tail;
        CHECK(dcc_car_push_au(e->car, big, DCC_CAR_RING_LIMIT * 184u - DCC_CAR_PES_HEADER + 1u, 101, 1, 0) == -2 && e->car->stats.au_refused_big == 2, "one byte more: more packets than the ring");
    }
    {   uint32_t tail = e->car->tail;
        uint8_t k[100];
        make_au(k, 100, 1, 0x64, 0, 0x1f);
        e->car->head = e->car->tail;      /* drained */
        CHECK(dcc_car_push_au(e->car, k, 100, 10, 1, 0) == 0 && e->car->tail == tail + 1, "after a drain a key frame fits again");
    }
    {   uint8_t k[100];   /* PTS never runs back inside a session */
        const struct dcc_car_meta *m;
        make_au(k, 100, 0, 0, 0, 0);
        e->car->head = e->car->tail;
        (void)dcc_car_push_au(e->car, k, 100, 5, 0, 0);
        m = &e->car->meta[(e->car->tail - 1u) & DCC_CAR_RING_MASK];
        CHECK(m->pts_lo > 10, "a PTS that runs back is held above the last one");
    }
    free(big);
    pushed_clear();
    env_free(e);
}

/* The stream passes unchanged, whatever the pieces and whatever the device accepts, with the carrier looking or engaged. */
static void test_passthrough(void)
{
    unsigned mode;
    SECTION("pass-through in every piece size");
    for (mode = 0; mode < 5; ++mode) {
        struct env *e = env_new();
        struct report r;
        e->deliver_mode = (int)mode;
        dcc_car_set_enabled(e->car, 1);
        env_packets(e, 150);
        check_stream(e, &r, 0);
        CHECK(r.stream_ok && r.same == r.packets && e->dev_n == e->in_n && memcmp(e->dev, e->in, e->in_n) == 0, "observing only: device stream identical");
        CHECK(e->car->stats.pat_seen > 2 && e->car->stats.pmt_seen > 2 && e->car->vpid_known && e->car->video_pid == VPID && e->car->pcr_pid == PCRPID, "PAT and PMT learned (video PID 0x11, PCR PID 0x1000)");
        CHECK(e->car->stats.sync_losses == 0 && !e->car->engaged && e->car->state == DCC_CAR_PASS, "never engaged without a source");
        /* now engaged by hand (a source that is active but has no key frame: not armed) -> still not engaged */
        env_free(e);
    }
    /* engaged without any takeover: a source with a key frame but a PCR on the video PID is never taken over; here engage with the key and then forbid */
    for (mode = 0; mode < 5; ++mode) {
        struct env *e = env_new();
        struct report r;
        e->deliver_mode = (int)mode;
        e->g.pcrpid = VPID;                                                    /* beta.26: the PCR on the video PID is what keeps the carrier from starting (a block time no longer does) */
        session(e);
        env_packets(e, 60);
        CHECK(push_key(e, 3000) == 0, "key frame queued");
        env_packets(e, 150);
        check_stream(e, &r, 0);
        CHECK(r.stream_ok && memcmp(e->dev, e->in, e->in_n) == 0 && !e->car->engaged, "key frame in the ring but not startable: never engaged, stream identical");
        env_free(e);
        pushed_clear();
    }
}

/* The core: engaged, factory pieces, a takeover at the next factory picture, the phone pictures arrive, a stop, the return. */
static void run_flow(int deliver_mode, long accept_max)
{
    struct env *e = env_new();
    struct report r;
    unsigned i, equal, mism, ptsbad;
    uint64_t first_pts;
    e->deliver_mode = deliver_mode;
    e->accept_max = accept_max;
    session(e);
    env_packets(e, 120);                                    /* the factory runs alone: PAT, PMT, PCR known */
    CHECK(!e->car->engaged && e->car->state == DCC_CAR_PASS, "before a key frame: not engaged");
    CHECK(push_key(e, 6000) == 0, "key frame");
    for (i = 0; i < 6; ++i) CHECK(push_delta(e, 1500 + i * 100) == 0, "delta frame");
    env_packets(e, 200);
    CHECK(e->car->engaged && count_state(e, DCC_CAR_TAKEOVER) >= 1, "engaged and TAKEOVER reached at a factory picture");
    for (i = 0; i < 8; ++i) { (void)push_delta(e, 1200); env_packets(e, 30); }
    env_flush(e);
    check_stream(e, &r, 1);
    CHECK(r.stream_ok, "the device got exactly as many bytes as the factory wrote");
    CHECK(r.bad_other == 0 && r.bad_pmt == 0, "PAT, PCR, null and every other packet identical; PMT identical or patched with a valid CRC");
    CHECK(r.cc_errors == 0 && e->car->stats.cc_errors_out == 0, "continuity counter of the video PID gapless over the start");
    CHECK(r.video_swapped > 20 && r.null_swapped > 10, "factory video and null packets were exchanged");
    CHECK(r.pmt_patched >= 1, "PMT patched while the phone picture ran");
    {   unsigned first = r.ours_first[0];
        CHECK(first < r.packets && e->pk_kind[first] == 1, "the first ring packet sits on the first packet of a factory PES with PTS");
        first_pts = (e->pk_pts[first] + DCC_CAR_PTS_LEAD) & MASK33;
        CHECK(r.ours_first_n >= 1 && r.ours_pts[0] == first_pts, "first unit: PTS = factory PTS + 2250");
    }
    equal = verify_units(e, 0, &mism, &ptsbad, first_pts);
    CHECK(equal >= 7 && mism == 0, "picture bytes of every unit reach the device unchanged and in order");
    CHECK(ptsbad == 0, "PTS = DTS and every PTS = first + (ring PTS - ring PTS of the first unit)");
    {   unsigned k, ok = 1;     /* the PMT: version +1, profile/constraints/level of the SPS (0x64, 0x00, 0x1f) */
        for (k = 0; k < r.packets; ++k) {
            const uint8_t *o = e->dev + (size_t)k * PKT, *in = e->pk_in + (size_t)k * PKT;
            if (pid_of(o) == PMTPID && memcmp(o, in, PKT) != 0) {
                if (((o[5 + 5] >> 1) & 31) != ((in[5 + 5] >> 1) + 1u) % 32u) ok = 0;
                if (o[4 + 29] != 0x64 || o[4 + 30] != 0x00 || o[4 + 31] != 0x1f || o[4 + 32] != 0x3f) ok = 0;
                if (memcmp(o + 22, in + 22, 9) != 0) ok = 0;   /* the timing descriptor stays the factory's */
            }
        }
        CHECK(ok, "PMT: version + 1, profile 0x64 / constraints 0x00 / level 0x1f, timing descriptor unchanged");
    }
    pushed_clear();
    env_free(e);
}

static void test_takeover_flows(void)
{
    SECTION("takeover: factory pieces, whole packets, random pieces, single bytes");
    run_flow(0, -1);
    run_flow(1, -1);
    run_flow(2, -1);
    run_flow(3, -1);
    SECTION("takeover with a device that takes at most 100 / 1000 bytes per call");
    run_flow(0, 100);
    run_flow(1, 1000);
}

static void test_return(void)
{
    struct env *e = env_new();
    struct report r;
    unsigned i, before, after;
    SECTION("stop, hold and return at a factory key frame");
    session(e);
    env_packets(e, 120);
    push_key(e, 5000);
    for (i = 0; i < 4; ++i) push_delta(e, 1000);
    env_packets(e, 150);
    CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
    dcc_car_session_end(e->car);                            /* the phone stopped */
    env_packets(e, 40);
    CHECK(e->car->state == DCC_CAR_HOLD_PHONE && e->car->last_reason == DCC_CAR_R_STOP, "the stop is taken on a picture boundary: HOLD_PHONE, reason STOP");
    before = e->car->stats.null_made;
    env_packets(e, 400);                                    /* 800 ms */
    CHECK(e->car->state == DCC_CAR_HOLD_PHONE && e->car->stats.null_made > before, "factory video packets become null packets while held");
    env_packets(e, 3000);                                   /* 6.8 s in all: HOLD_PHONE lasts 8 s (beta.26) */
    CHECK(e->car->state == DCC_CAR_HOLD_PHONE, "still HOLD_PHONE after 6.8 s (it was left after 3 s before beta.26)");
    env_packets(e, 900);                                    /* 8.6 s: RETURN_HOLD since 0.6 s, a factory key frame is not enough yet (1.5 s) */
    CHECK(e->car->state == DCC_CAR_RETURN_HOLD && e->car->stats.returns == 0, "after 8 s: RETURN_HOLD, no return before 1.5 s of it");
    env_packets(e, 1200);                                   /* 11 s in all: 3 s of RETURN_HOLD, a factory key frame has come by */
    CHECK(e->car->state == DCC_CAR_PASS && e->car->last_reason == DCC_CAR_R_RETURN, "1.5 s into RETURN_HOLD, at a factory key frame: PASS");
    CHECK(e->car->stats.returns == 1 && e->car->stats.returns_no_idr == 0 && e->car->stats.idr_seen_hold >= 1, "return counted, at a key frame");
    env_packets(e, 200);
    env_flush(e);
    check_stream(e, &r, 1);
    CHECK(r.stream_ok && r.bad_other == 0 && r.bad_pmt == 0, "everything but video, null and the patched PMT is identical");
    CHECK(r.cc_errors == 0 && e->car->stats.cc_errors_out == 0, "continuity counter gapless over the hold and the return");
    {   /* the packets after the return are the factory's again, with the counter delta only */
        unsigned k, same_but_cc = 0, other = 0, last = r.packets;
        for (k = last - 100; k < last; ++k) {
            const uint8_t *o = e->dev + (size_t)k * PKT, *in = e->pk_in + (size_t)k * PKT;
            if (memcmp(o, in, PKT) == 0) continue;
            if (pid_of(o) == VPID && pid_of(in) == VPID && memcmp(o + 4, in + 4, PKT - 4) == 0 && memcmp(o, in, 3) == 0) ++same_but_cc; else ++other;
        }
        CHECK(other == 0, "after the return the factory packets are unchanged except the counter nibble");
        (void)same_but_cc;
    }
    after = (unsigned)(e->car->cc_delta);
    CHECK(after < 16, "delta is a nibble");
    /* the PMT after the return is the factory's again */
    {   unsigned k = r.packets - 1;
        while (k > 0 && pid_of(e->dev + (size_t)k * PKT) != PMTPID) --k;
        CHECK(memcmp(e->dev + (size_t)k * PKT, e->pk_in + (size_t)k * PKT, PKT) == 0, "PMT after the return is not patched");
    }
    pushed_clear();
    env_free(e);
}

static void test_leave_reasons(void)
{
    SECTION("leaving TAKEOVER: every reason, always on a picture boundary of the ring");
    {   /* a stop in the middle of a unit: the unit is finished first */
        struct env *e = env_new();
        struct report r;
        unsigned mism, ptsbad;
        e->step_ms = 1;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        push_delta(e, 100000);                              /* a long unit: 544 packets */
        env_packets(e, 120);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        env_packets(e, 50);
        dcc_car_session_end(e->car);
        env_packets(e, 20);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->cur_unit_left > 0, "a stop in the middle of a unit does not cut it");
        env_packets(e, 1200);
        CHECK(e->car->state != DCC_CAR_TAKEOVER, "left after the unit");
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(r.stream_ok && r.cc_errors == 0 && r.bad_other == 0, "stream sane");
        (void)verify_units(e, 0, &mism, &ptsbad, 0);
        CHECK(mism == 0, "both units complete and equal");
        pushed_clear(); env_free(e);
    }
    {   /* dropped */
        struct env *e = env_new();
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        for (i = 0; i < 30; ++i) if (push_delta(e, 100000) != 0) break;
        env_packets(e, 3000);
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_DROPPED] >= 1, "a refused unit ends TAKEOVER (reason DROPPED)");
        pushed_clear(); env_free(e);
    }
    {   /* backlog above 1536 packets in the output queue (device takes nothing) */
        struct env *e = env_new();
        session(e);
        e->deliver_mode = 1;
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 120);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        e->accept_zero = 1;
        env_packets(e, 1700);
        CHECK(dcc_car_backlog_out(e->car) > 1500 || e->car->stats.leave_reason[DCC_CAR_R_BACKLOG] >= 1 || e->car->stats.out_overflow >= 1, "the device takes nothing: queue grows");
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_BACKLOG] >= 1 || e->car->stats.out_overflow >= 1, "above 1536 packets TAKEOVER is left (BACKLOG), or the queue overflow ends it at once");
        e->accept_zero = 0;
        env_packets(e, 20);
        env_flush(e);
        CHECK(e->car->stats.out_partial >= 1 || e->car->stats.out_overflow >= 1, "partial writes counted");
        env_free(e); pushed_clear();
    }
    {   /* a key frame with another profile */
        struct env *e = env_new();
        struct report r;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->take_prof == 0, "TAKEOVER with profile index 0");
        push_delta(e, 800);
        push(e, 3000, 1, 0x4d, 0x00, 0x28);                 /* another SPS */
        push_delta(e, 800);
        env_packets(e, 120);
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_PROFILE] == 1, "profile change on a key frame: PROFILE");
        env_packets(e, 400);
        CHECK(e->car->stats.takeovers == 2 && e->car->stats.retakes == 1 && e->car->state == DCC_CAR_TAKEOVER && e->car->take_prof == 1, "the new profile starts again at the next factory picture (no retake delay)");
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(r.cc_errors == 0 && r.bad_other == 0 && r.bad_pmt == 0, "counters gapless over the profile change");
        {   unsigned k, v[2] = { 99, 99 }, found = 0, ok = 1;
            for (k = 0; k < r.packets; ++k) {
                const uint8_t *o = e->dev + (size_t)k * PKT;
                if (pid_of(o) == PMTPID) {
                    unsigned ver = (o[10] >> 1) & 31u;
                    if (o[4 + 29] == 0x4d) { if (v[1] == 99) v[1] = ver; else if (v[1] != ver) ok = 0; ++found; }
                    else if (o[4 + 29] == 0x64) { if (v[0] == 99) v[0] = ver; else if (v[0] != ver) ok = 0; }
                }
            }
            CHECK(found >= 1 && ok && v[0] == v[1] && v[0] == ((e->g.pmt_version + 1u) & 31u), "beta.26: the PMT with the other profile has the same version as the first one: that of the factory PMT + 1");
        }
        pushed_clear(); env_free(e);
    }
    {   /* a pause of the factory writes */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        e->now += 1500;
        env_heartbeat(e);
        env_packets(e, 40);
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_GAP] == 1 && e->car->stats.gaps == 1, "a pause of 1 s in the factory writes: GAP");
        pushed_clear(); env_free(e);
    }
    {   /* no ring packet consumed for 100 s */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        e->step_ms = 40;
        env_packets(e, 20);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER (static map from here on)");
        {   unsigned i;
            for (i = 0; i < 2600; ++i) { env_packets(e, 1); if ((i & 3) == 0) dcc_car_note_au(e->car, e->now); }
        }
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_IDLE] == 1, "a static map: nothing is left before 100 s, then IDLE");
        pushed_clear(); env_free(e);
    }
    {   /* a static map for 60 s with a source that is silent: nothing is given up */
        struct env *e = env_new();
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        e->step_ms = 40;
        env_packets(e, 20);
        for (i = 0; i < 1500; ++i) env_packets(e, 1);     /* 60 s without any phone frame, the controller beats */
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.leaves == 0, "60 s without a phone frame: TAKEOVER stays (the picture stays, null packets run)");
        pushed_clear(); env_free(e);
    }
    {   /* the controller disappears */
        struct env *e = env_new();
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        e->step_ms = 20;
        env_packets(e, 20);
        e->no_beat = 1;
        for (i = 0; i < 700; ++i) env_packets(e, 1);
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_CTRL] >= 1, "no heartbeat for 10 s: CTRL");
        pushed_clear(); env_free(e);
    }
}

static void test_hard_exits(void)
{
    SECTION("hard exits: everything goes back to the factory stream at once");
    {   /* lost sync in the middle of TAKEOVER */
        struct env *e = env_new();
        uint8_t junk[7] = { 1, 2, 3, 4, 5, 6, 7 };
        session(e);
        e->deliver_mode = 1;
        env_packets(e, 120);
        push_key(e, 3000);
        push_delta(e, 3000);
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        env_write(e, junk, sizeof(junk));
        env_packets(e, 1);
        CHECK(e->car->state == DCC_CAR_PASS && e->car->stats.sync_losses == 1 && e->car->last_reason == DCC_CAR_R_SYNC && e->car->stats.hard_exits == 1, "junk bytes in the stream: PASS at once, sync loss counted");
        env_packets(e, 20);
        CHECK(e->car->synced && e->car->stats.resyncs >= 1, "the packet sync is found again after four packets");
        env_packets(e, 3000);
        CHECK(e->car->state == DCC_CAR_PASS, "no new TAKEOVER without a new key frame (the ring was emptied by the error)");
        env_flush(e);
        CHECK(e->dev_n == e->in_n && e->car->stats.garbage_bytes >= 7, "every byte reached the device, in order");
        pushed_clear(); env_free(e);
    }
    {   /* sink error */
        struct env *e = env_new();
        session(e);
        e->deliver_mode = 1;
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        e->sink_fail = 1;
        env_packets(e, 1);
        CHECK(e->feed_errors == 1 && e->last_feed == -1 && e->car->state == DCC_CAR_PASS && e->car->stats.sink_errors == 1 && e->car->last_reason == DCC_CAR_R_WRITE, "the device fails: -1 to the caller, PASS, counted");
        e->sink_fail = 0;
        env_packets(e, 10);
        CHECK(e->car->state == DCC_CAR_PASS, "stays PASS");
        pushed_clear(); env_free(e);
    }
    {   /* the PMT changes */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        e->g.vpid = 0x21;
        env_packets(e, 90);
        CHECK(e->car->state == DCC_CAR_HOLD_PHONE && e->car->last_reason == DCC_CAR_R_PMT && e->car->stats.pmt_changed >= 1 && e->car->stats.hard_exits == 0 && e->car->video_pid == 0x21u,
              "beta.26: another video PID in the PMT ends TAKEOVER like an ordinary reason (HOLD_PHONE, no hard exit)");
        pushed_clear(); env_free(e);
    }
    {   /* switched off */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        dcc_car_set_enabled(e->car, 0);
        dcc_car_release(e->car, env_sink, e, e->now);
        CHECK(e->car->state == DCC_CAR_PASS && !e->car->engaged, "switched off and released: PASS, observing only");
        pushed_clear(); env_free(e);
    }
    {   /* a damaged ring */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        push_delta(e, 40000);
        push_delta(e, 3000);
        push_delta(e, 3000);
        env_packets(e, 60);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->cur_unit_left > 0, "TAKEOVER, a unit in flight");
        e->car->meta[(e->car->head + e->car->cur_unit_left) & DCC_CAR_RING_MASK].flags = 0;   /* the start of the next unit is gone */
        env_packets(e, 300);
        CHECK(e->car->state == DCC_CAR_PASS && e->car->last_reason == DCC_CAR_R_RING && e->car->stats.ring_errors >= 1, "a unit without a start flag: RING, PASS");
        pushed_clear(); env_free(e);
    }
    {   /* a ring packet without a PES header where one belongs */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        push_delta(e, 3000);
        e->car->ring[(e->car->head + 0) & DCC_CAR_RING_MASK][11] = 0x55;   /* the PES flags byte of the first packet */
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_PASS && e->car->last_reason == DCC_CAR_R_PES && e->car->stats.pes_failed == 1, "damaged PES header: PASS, no half ring packet leaves");
        {   struct report r;
            env_flush(e);
            check_stream(e, &r, 1);
            CHECK(r.bad_other == 0 || r.nulled > 0, "the damaged packet left as a null packet");
        }
        pushed_clear(); env_free(e);
    }
}

static void test_arming(void)
{
    SECTION("the conditions of the start");
    {   /* PCR on the video PID */
        struct env *e = env_new();
        e->g.pcrpid = VPID;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 300);
        CHECK(e->car->stats.takeovers == 0 && e->car->stats.pcr_on_video >= 1, "PCR on the video PID: never started");
        pushed_clear(); env_free(e);
    }
    {   /* controller stale */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        e->now += 3500;
        push_key(e, 3000);
        e->no_beat = 1;
        e->car->ctrl_ms = e->now - 3100;
        e->step_ms = 0;
        env_packets(e, 300);
        CHECK(e->car->stats.takeovers == 1 && e->car->arm_why != DCC_CAR_W_CTRL, "beta.26: a controller beat older than 3 s does not hold the start back");
        pushed_clear(); env_free(e);
    }
    {   /* source silent */
        struct env *e = env_new();
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        e->car->src_ms = e->now - 8100;
        e->step_ms = 0;
        env_packets(e, 300);
        CHECK(e->car->stats.takeovers == 0 && !e->car->engaged && e->car->arm_why == DCC_CAR_W_SRC, "source silent for 8 s: not started");
        pushed_clear(); env_free(e);
    }
    {   /* no key frame */
        struct env *e = env_new();
        session(e);
        env_packets(e, 300);
        CHECK(e->car->stats.takeovers == 0 && !e->car->engaged && e->car->arm_why == DCC_CAR_W_KEY, "no key frame: not started");
        CHECK(push_delta(e, 500) == -3, "a delta frame does not make a key frame");
        pushed_clear(); env_free(e);
    }
    {   /* disabled */
        struct env *e = env_new();
        session(e);
        dcc_car_set_enabled(e->car, 0);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 300);
        CHECK(e->car->stats.takeovers == 0 && !e->car->engaged && e->car->stats.calls_observed == 0, "switched off: nothing happens, nothing is observed");
        pushed_clear(); env_free(e);
    }
    {   /* no PMT seen */
        struct env *e = env_new();
        session(e);
        e->g.psi_every = 100000;       /* PAT at packet 0 only, never a PMT after the first: make the first PMT never come */
        e->g.n = 5;                    /* start inside the cycle */
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 300);
        CHECK(e->car->stats.takeovers == 0, "no PMT seen: not started");
        pushed_clear(); env_free(e);
    }
    {   /* a bad PMT CRC is not believed, not patched */
        struct env *e = env_new();
        struct fgen g;
        uint8_t p[PKT];
        fgen_init(&g);
        dcc_car_set_enabled(e->car, 1);
        make_pat(&g, p); env_write(e, p, PKT);
        make_pmt(&g, p);
        p[5 + 20] ^= 0x10;            /* the CRC no longer fits */
        env_write(e, p, PKT);
        CHECK(!e->car->vpid_known && e->car->stats.pmt_crc_bad == 1, "a PMT with a bad CRC is not used");
        env_free(e);
    }
    {   /* the arm block after an error ends after 5 s */
        struct env *e = env_new();
        uint8_t junk[3] = { 9, 9, 9 };
        session(e);
        e->deliver_mode = 1;
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        env_write(e, junk, 3);
        env_packets(e, 40);
        CHECK(e->car->state == DCC_CAR_PASS, "error: PASS");
        e->now += 6000;
        env_heartbeat(e); dcc_car_note_au(e->car, e->now);
        push_key(e, 3000);
        env_packets(e, 200);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "after 5 s the next key frame starts a new TAKEOVER");
        env_flush(e);
        pushed_clear(); env_free(e);
    }
}

static void test_alignment_start(void)
{
    SECTION("engaging only on a packet boundary");
    {   struct env *e = env_new();
        uint8_t p[PKT];
        session(e);
        env_packets(e, 60);
        /* the factory has written the 4-byte header of a packet when the phone delivers its key frame */
        fgen_next(&e->g, p);
        memcpy(e->pk_in + (size_t)e->pk_n * PKT, p, PKT); ++e->pk_n;
        env_write(e, p, 4);
        push_key(e, 3000);
        env_write(e, p + 4, 184);
        CHECK(!e->car->engaged && e->car->carry_len == 0, "armed in the middle of a packet: the packet is finished unobserved-free, not engaged");
        env_packets(e, 1);
        CHECK(e->car->engaged, "engaged at the next boundary");
        env_packets(e, 100);
        env_flush(e);
        CHECK(e->dev_n == e->in_n && e->car->state == DCC_CAR_TAKEOVER, "stream complete, TAKEOVER running");
        pushed_clear(); env_free(e);
    }
}

static void test_wrap(void)
{
    SECTION("33-bit time stamp wrap");
    {   struct env *e = env_new();
        struct report r;
        unsigned mism, ptsbad;
        e->g.pts = MASK33 - 4000;      /* the factory PTS wraps during the first pictures */
        session(e);
        phone_pts = 0xfffffff00ull;    /* the phone clock is also large */
        env_packets(e, 120);
        push_key(e, 3000);
        push_delta(e, 1000); push_delta(e, 1000);
        env_packets(e, 150);
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(r.ours_first_n >= 1 && r.ours_pts[0] == (((e->pk_pts[r.ours_first[0]]) + 2250) & MASK33), "PTS offset computed modulo 2^33");
        (void)verify_units(e, 0, &mism, &ptsbad, r.ours_pts[0]);
        CHECK(mism == 0 && ptsbad == 0, "the following units keep their distance across the wrap");
        phone_pts = 5000;
        pushed_clear(); env_free(e);
    }
}

static void test_512(void)
{
    SECTION("at most 512 packets per real write");
    {   struct env *e = env_new();
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 40);
        CHECK(e->car->engaged, "engaged");
        e->sink_biggest = 0; e->sink_calls = 0;
        {   uint8_t *blk = malloc(1300u * PKT);
            struct env *x = e;
            size_t before = x->dev_n;
            for (i = 0; i < 1300; ++i) { fgen_next(&x->g, blk + (size_t)i * PKT); memcpy(x->pk_in + (size_t)x->pk_n * PKT, blk + (size_t)i * PKT, PKT); x->pk_time[x->pk_n] = x->now; x->pk_kind[x->pk_n] = 0; ++x->pk_n; }
            env_write(x, blk, 1300u * PKT);
            CHECK(x->sink_biggest == 512u * PKT && x->sink_calls == 3 && x->dev_n - before == 1300u * PKT, "1300 packets in one write: 512 + 512 + 276 packets, the first two of exactly 96256 bytes");
            free(blk);
        }
        env_flush(e);
        pushed_clear(); env_free(e);
    }
}

static void test_partial_backlog(void)
{
    SECTION("partial writes: the rest waits and goes out in order");
    {   struct env *e = env_new();
        struct report r;
        session(e);
        e->deliver_mode = 0;
        env_packets(e, 120);
        push_key(e, 3000);
        push_delta(e, 1500);
        e->accept_max = 40;
        env_packets(e, 160);
        CHECK(e->car->stats.out_partial > 0 && dcc_car_backlog_out(e->car) > 0, "a device that takes 40 bytes per call: a backlog builds");
        e->accept_max = 40;
        { unsigned n; for (n = 0; n < 20000 && e->car->out_r < e->car->out_w; ++n) env_flush(e); }
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(r.stream_ok && r.bad_other == 0 && r.cc_errors == 0, "all bytes arrive, in order, nothing lost");
        CHECK(e->car->out_r == 0 && e->car->out_w == 0, "queue empty at the end");
        pushed_clear(); env_free(e);
    }
}

static void test_release_and_open(void)
{
    SECTION("release and a new stream");
    {   struct env *e = env_new();
        uint8_t p[PKT];
        session(e);
        e->deliver_mode = 1;
        env_packets(e, 120);
        push_key(e, 3000);
        push_delta(e, 3000);
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        fgen_next(&e->g, p);
        env_write(e, p, 100);                  /* the factory has written 100 bytes of a packet when the device is closed */
        dcc_car_release(e->car, env_sink, e, e->now);
        CHECK(!e->car->engaged && e->car->carry_len == 0 && e->car->state == DCC_CAR_PASS, "released");
        CHECK(e->dev_n >= 100, "the partial packet went to the device as it was");
        dcc_car_stream_open(e->car);
        CHECK(e->car->synced && !e->car->vpid_known && e->car->state == DCC_CAR_PASS && e->car->cur_unit_left == 0, "a new stream starts from scratch");
        pushed_clear(); env_free(e);
    }
}

static void test_observe_readonly(void)
{
    SECTION("observing never writes into the factory buffer");
    {   struct env *e = env_new();
        uint8_t *region = mmap(0, 4096 * 2, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        struct fgen g;
        unsigned i;
        fgen_init(&g);
        dcc_car_set_enabled(e->car, 1);
        for (i = 0; i < 120; ++i) {
            fgen_next(&g, region);
            mprotect(region, 4096, PROT_READ);
            dcc_car_observe(e->car, region, PKT, e->now);   /* a write into the page would crash the test */
            mprotect(region, 4096, PROT_READ | PROT_WRITE);
        }
        CHECK(e->car->stats.packets_in == 120 && e->car->vpid_known, "120 packets looked at in a read-only page");
        munmap(region, 4096 * 2);
        env_free(e);
    }
}


static void test_return_without_key(void)
{
    SECTION("return when the factory sends no key frame");
    {   struct env *e = env_new();
        struct report r;
        session(e);
        e->g.idr_every = 1000000;                          /* the first picture is a key frame, no other ever */
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        dcc_car_session_end(e->car);
        env_packets(e, 4500);                              /* 9 s: HOLD_PHONE (8 s) is over, RETURN_HOLD since 1 s */
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD, "after 8 s: RETURN_HOLD, waiting for a factory key frame");
        env_packets(e, 900);                               /* 10.8 s: 2.8 s of RETURN_HOLD */
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD && e->car->stats.returns == 0, "no factory key frame and less than 3 s of RETURN_HOLD: still held");
        env_packets(e, 300);                               /* 11.4 s: more than 3 s of RETURN_HOLD */
        CHECK(e->car->state == DCC_CAR_PASS && e->car->stats.returns_no_idr == 1 && e->car->stats.idr_seen_hold == 0, "3 s into RETURN_HOLD: back at a factory picture without a key frame, counted");
        env_packets(e, 100);
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(r.stream_ok && r.cc_errors == 0 && r.bad_other == 0, "gapless counters");
        pushed_clear(); env_free(e);
    }
}

static void test_patch_window(void)
{
    SECTION("the PMT is only patched while the phone picture runs or is held");
    {   struct env *e = env_new();
        struct report r;
        unsigned k, before = 0, within = 0, after = 0, first = 0, last = 0;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        dcc_car_session_end(e->car);
        env_packets(e, 7000);
        env_packets(e, 200);
        env_flush(e);
        check_stream(e, &r, 1);
        for (k = 0; k < r.packets; ++k) {
            const uint8_t *o = e->dev + (size_t)k * PKT, *in = e->pk_in + (size_t)k * PKT;
            if (pid_of(in) == PMTPID) {
                int patched = memcmp(o, in, PKT) != 0;
                if (patched) { if (!first) first = k; last = k; ++within; }
                else if (!first) ++before; else ++after;
            }
        }
        CHECK(before >= 1 && within >= 1 && after >= 1, "PMT before the start: factory; during: patched; after the return: factory");
        CHECK(first > r.first_swap && last > first, "the first patched PMT comes after the first picture swap started (not before)");
        (void)after;
        pushed_clear(); env_free(e);
    }
}

static void test_retake_after_drop(void)
{
    SECTION("the picture comes back after a refused unit");
    {   struct env *e = env_new();
        struct report r;
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        for (i = 0; i < 30; ++i) if (push_delta(e, 100000) != 0) break;
        env_packets(e, 2000);
        push_key(e, 3000);
        env_packets(e, 600);
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_DROPPED] >= 1 && e->car->stats.takeovers >= 2 && e->car->state == DCC_CAR_TAKEOVER, "refused unit: HOLD, the next key frame starts TAKEOVER again");
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(r.stream_ok && r.cc_errors == 0 && r.bad_other == 0 && r.bad_pmt == 0, "gapless counters, nothing else changed");
        pushed_clear(); env_free(e);
    }
}

static void test_session_flush(void)
{
    SECTION("a new session starts from its own key frame, not from what is left");
    {   struct env *e = env_new();
        struct report r;
        unsigned mism, ptsbad, equal;
        session(e);
        env_packets(e, 120);
        /* old session: queued but never played (the factory stream is not engaged yet because ... the carrier IS armed) -> play it */
        push_key(e, 3000);
        env_packets(e, 150);
        dcc_car_session_end(e->car);
        env_packets(e, 60);
        e->now += 100;
        session(e);
        push_key(e, 4000);
        push_delta(e, 1000);
        env_packets(e, 1200);
        env_flush(e);
        check_stream(e, &r, 1);
        equal = verify_units(e, 0, &mism, &ptsbad, 0);
        (void)ptsbad;
        CHECK(e->car->stats.takeovers >= 2 && pushed_n == 3 && equal == 3 && mism == 0, "units of both sessions reach the device in order and unchanged");
        CHECK(r.cc_errors == 0 && r.bad_other == 0, "gapless counters");
        pushed_clear(); env_free(e);
    }
}


/* ====================================================================================================================================== */
/* beta.26: the carrier behaves like the measured factory behaviour at the edges (ring limit, hold times, no block, profile index, PMT)    */
/* ====================================================================================================================================== */

static size_t make_real_au(uint8_t *au, const uint8_t *nal, size_t nal_len, int with_pps);

static void send_plain_video_packet(struct env *e)   /* a factory video packet that does not start a PES */
{
    uint8_t p[PKT];
    hdr(p, VPID, 0, 1, e->g.vcc++);
    filler(p + 4, 184);
    env_write(e, p, PKT);
}

static void test_beta26_timers(void)
{
    SECTION("beta.26: HOLD_PHONE 8 s; RETURN_HOLD: key frame after 1.5 s, any picture after 3 s, any packet after 6 s (the clock is moved by hand)");
    {   struct env *e = env_new();
        uint32_t t0, r0;
        e->deliver_mode = 1; e->step_ms = 0; e->g.idr_every = 1;             /* every factory picture is a key frame */
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        dcc_car_session_end(e->car);
        env_packets(e, 60);
        CHECK(e->car->state == DCC_CAR_HOLD_PHONE, "HOLD_PHONE");
        t0 = e->car->hold_ms;
        e->now = t0 + 7900; env_heartbeat(e); env_packets(e, 40);
        CHECK(e->car->state == DCC_CAR_HOLD_PHONE, "7.9 s: still HOLD_PHONE");
        e->now = t0 + 8000; env_heartbeat(e); env_packets(e, 40);
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD && e->car->ret_ms == t0 + 8000u, "8 s: RETURN_HOLD");
        r0 = e->car->ret_ms;
        e->now = r0 + 1400; env_heartbeat(e); env_packets(e, 60);
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD && e->car->stats.returns == 0 && e->car->stats.idr_seen_hold >= 1, "1.4 s into RETURN_HOLD: a factory key frame comes by and is not enough yet");
        e->now = r0 + 1500; env_heartbeat(e); env_packets(e, 60);
        CHECK(e->car->state == DCC_CAR_PASS && e->car->stats.returns == 1 && e->car->stats.returns_no_idr == 0 && e->car->last_reason == DCC_CAR_R_RETURN, "1.5 s: back to the factory at a key frame");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();
        uint32_t t0, r0;
        e->deliver_mode = 1; e->step_ms = 0; e->g.idr_every = 1000000;      /* the first picture is a key frame, no other ever */
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        dcc_car_session_end(e->car);
        env_packets(e, 60);
        t0 = e->car->hold_ms;
        e->now = t0 + 8000; env_heartbeat(e); env_packets(e, 40);
        r0 = e->car->ret_ms;
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD && r0 == t0 + 8000u, "RETURN_HOLD");
        e->now = r0 + 2900; env_heartbeat(e); env_packets(e, 60);
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD, "2.9 s, no key frame: still held");
        e->now = r0 + 3000; env_heartbeat(e); env_packets(e, 60);
        CHECK(e->car->state == DCC_CAR_PASS && e->car->stats.returns_no_idr == 1, "3 s: back at a factory picture of any kind, counted");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();      /* a factory that shows no picture start at all: after 6 s the next video packet ends the hold */
        uint32_t t0, r0;
        e->deliver_mode = 1; e->step_ms = 0;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        dcc_car_session_end(e->car);
        env_packets(e, 60);
        t0 = e->car->hold_ms;
        e->now = t0 + 8000; env_heartbeat(e); send_plain_video_packet(e);
        r0 = e->car->ret_ms;
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD && r0 == t0 + 8000u, "RETURN_HOLD");
        e->now = r0 + 5900; env_heartbeat(e); send_plain_video_packet(e);
        CHECK(e->car->state == DCC_CAR_RETURN_HOLD, "5.9 s: a packet that starts no picture does not end it");
        e->now = r0 + 6000; env_heartbeat(e); send_plain_video_packet(e);
        CHECK(e->car->state == DCC_CAR_PASS && e->car->stats.returns == 1 && e->car->stats.returns_no_idr == 1, "6 s: the next video packet, whatever it is, ends it");
        pushed_clear(); env_free(e);
    }
    SECTION("beta.26: no waiting time before a new TAKEOVER, no block after an error, a controller that never reported does not stop it");
    {   struct env *e = env_new();
        e->deliver_mode = 1;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        dcc_car_session_end(e->car);
        env_packets(e, 40);
        CHECK(e->car->state == DCC_CAR_HOLD_PHONE, "HOLD_PHONE after the stop");
        e->now += 5; session(e);
        push_key(e, 3000);
        env_packets(e, 60);                                       /* 120 ms */
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.retakes == 1, "a new key frame starts TAKEOVER again within 120 ms (the delay of 500 ms is gone)");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();
        e->deliver_mode = 1;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 100);
        e->sink_fail = 1;
        env_packets(e, 1);
        CHECK(e->car->state == DCC_CAR_PASS && e->car->stats.sink_errors == 1 && e->car->stats.hard_exits == 1, "the device fails: PASS");
        e->sink_fail = 0;
        env_packets(e, 10);
        push_key(e, 3000);
        env_packets(e, 100);                                      /* 200 ms */
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.takeovers == 2 && e->car->stats.arm_fail_block == 0, "beta.26: the next key frame starts TAKEOVER again at once (no 5 s block after an error)");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();
        e->deliver_mode = 1; e->no_beat = 1;
        dcc_car_set_enabled(e->car, 1);                           /* the controller never reports */
        dcc_car_session_begin(e->car, e->now);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 400);
        CHECK(!e->car->ctrl_seen && e->car->state == DCC_CAR_TAKEOVER && e->car->stats.leave_reason[DCC_CAR_R_CTRL] == 0 && e->car->stats.arm_fail_ctrl == 0, "a controller that never reported neither stops the start nor ends TAKEOVER");
        pushed_clear(); env_free(e);
    }
}

static void test_beta26_ring_backlog(void)
{
    SECTION("beta.26: a backlog behind the output ends TAKEOVER with a jump to the newest key unit (or empties the ring when there is none), no unit is refused for it");
    {   struct env *e = env_new();
        unsigned i;
        uint32_t req;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        for (i = 0; i < 75; ++i) CHECK(push_delta(e, 8000) == 0, "a delta frame is queued although the backlog grows beyond DCC_CAR_BEHIND_MAX packets");
        CHECK(push_key(e, 3000) == 0, "the newest key frame is queued too");
        for (i = 0; i < 3; ++i) (void)push_delta(e, 1000);
        req = e->car->key_req;
        CHECK(dcc_car_backlog_ring(e->car) > DCC_CAR_BEHIND_MAX + 100u, "ring backlog above the limit");
        env_packets(e, 100);
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_BACKLOG] == 1 && e->car->stats.ring_jumps == 1 && e->car->dropped == 0 && e->car->key_req == req, "left for BACKLOG, the ring jumped to the key unit, nothing refused, no new key frame asked for");
        env_packets(e, 600);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.takeovers == 2 && e->car->stats.key_units_out == 2, "TAKEOVER again at the newest key unit");
        CHECK(e->car->stats.units_out < 15u, "the old units between were skipped, not played");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();
        unsigned i;
        uint32_t req;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        for (i = 0; i < 75; ++i) (void)push_delta(e, 8000);        /* no newer key unit */
        req = e->car->key_req;
        env_packets(e, 100);
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_BACKLOG] == 1 && e->car->stats.ring_jumps == 0 && e->car->key_req == req + 1u && dcc_car_backlog_ring(e->car) == 0, "no newer key unit: the ring is emptied and a key frame is asked for");
        pushed_clear(); env_free(e);
    }
}

/* AID2 build: a factory stream that is smaller than the phone's picture (values of the car log: 35 packets a picture, the phone's 55 to 110, key frames of 390). */
static void test_extra(void)
{
    unsigned on;
    SECTION("AID2 build: packets are added when the factory stream is smaller than the phone's picture");
    for (on = 0; on < 2u; ++on) {
        struct env *e = env_new();
        unsigned i, k, late = 0, mism = 0, bad = 0, equal, pics = 400, cc = 0, have = 0, cc_bad = 0, others_in = 0, others_out = 0, same = 0, at = 0;
        e->g.pic_pk = 35; e->g.idr_pk = 60; e->g.nulls = 1; e->step_ms = 2;
        pushed_clear();
        session(e);
        e->car->extra_on = on;
        env_packets(e, 200);
        push_key(e, 71000);
        for (i = 0; i < pics; ++i) {
            env_packets(e, 38);
            if (i % 60u == 59u) (void)push_key(e, 71000); else (void)push_delta(e, 9000u + rnd() % 6000u);
            if (dcc_car_backlog_ring(e->car) > late) late = dcc_car_backlog_ring(e->car);
        }
        env_packets(e, 900); env_flush(e);
        if (!on) { CHECK(e->car->stats.leave_reason[DCC_CAR_R_BACKLOG] >= 2u && e->car->stats.extra_made == 0, "without: TAKEOVER is left again and again (the fault of the car log)"); pushed_clear(); env_free(e); continue; }
        CHECK(e->car->stats.leaves == 0 && e->car->stats.takeovers == 1 && e->car->dropped == 0 && e->car->state == DCC_CAR_TAKEOVER, "with: one TAKEOVER, never left, nothing refused");
        CHECK(late < 900u && dcc_car_backlog_ring(e->car) == 0 && dcc_car_backlog_out(e->car) == 0, "the ring stays short and is empty at the end");
        CHECK(e->car->stats.extra_made > 5000u && e->dev_n == e->in_n + (size_t)e->car->stats.extra_made * PKT, "the device got the factory's length plus the added packets, whole packets");
        equal = verify_units(e, 0, &mism, &bad, 0);
        CHECK(equal == pushed_n && mism == 0, "every picture of the phone arrived complete and in order");
        for (i = 0; i < e->dev_n / PKT; ++i) {
            const uint8_t *p = e->dev + (size_t)i * PKT;
            if (p[0] != 0x47) { ++cc_bad; break; }
            if (pid_of(p) == VPID) { if (have && (p[3] & 15u) != ((cc + 1u) & 15u)) ++cc_bad; cc = p[3] & 15u; have = 1; }
            else if (pid_of(p) != 0x1fffu) ++others_out;
        }
        for (k = 0; k < e->pk_n; ++k) if (pid_of(e->pk_in + (size_t)k * PKT) != VPID && pid_of(e->pk_in + (size_t)k * PKT) != 0x1fffu) {
            const uint8_t *q = e->pk_in + (size_t)k * PKT;
            ++others_in;
            while (at < e->dev_n / PKT && (pid_of(e->dev + (size_t)at * PKT) == VPID || pid_of(e->dev + (size_t)at * PKT) == 0x1fffu)) ++at;
            if (at < e->dev_n / PKT && (pid_of(q) == PMTPID ? pid_of(e->dev + (size_t)at * PKT) == PMTPID : !memcmp(q, e->dev + (size_t)at * PKT, PKT))) ++same;
            ++at;
        }
        CHECK(cc_bad == 0 && others_in == others_out && same == others_in, "video counter without a gap; PAT, PMT and PCR all there, in order, unchanged");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();      /* a device that takes nothing: nothing is added, the queue does not run over because of it */
        unsigned i;
        e->g.pic_pk = 35; e->g.idr_pk = 60; e->g.nulls = 1;
        session(e); e->car->extra_on = 1;
        env_packets(e, 200); push_key(e, 71000);
        for (i = 0; i < 10; ++i) (void)push_delta(e, 14000);
        env_packets(e, 60);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        e->accept_zero = 1; env_packets(e, 900);
        CHECK(dcc_car_backlog_out(e->car) <= DCC_CAR_OUT_PACKETS && e->car->stats.out_overflow == 0, "a device that stands still: no overflow");
        e->accept_zero = 0; env_packets(e, 60); env_flush(e);
        CHECK(dcc_car_backlog_out(e->car) == 0 && e->dev_n % PKT == 0, "it goes on: the queue is emptied");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();      /* the bursts of the car at 15 pictures per second: 1046 KB within one second, every ten seconds, beside a small factory stream (800 packets per second) */
        unsigned ms, frame = 0, acc = 0, longest = 0;
        e->g.pic_pk = 35; e->g.idr_pk = 60; e->g.nulls = 0; e->step_ms = 0;
        session(e); e->car->extra_on = 1;
        env_packets(e, 200);
        for (ms = 0; ms < 40000; ++ms) {
            e->now++;
            if (ms % 67u == 0) {
                int burst = (ms / 1000u) % 10u == 5u, rc = frame % 150u == 0 ? push_key(e, 100000) : push_delta(e, burst ? 1046u * 1024u / 15u : 7000u + rnd() % 6000u);
                if (rc) break;
                ++frame; pushed_clear();
            }
            for (acc += 800u; acc >= 1000u; acc -= 1000u) env_packets(e, 1);
            if (dcc_car_backlog_ring(e->car) > longest) longest = dcc_car_backlog_ring(e->car);
            if (ms % 500u == 0) { e->in_n = e->dev_n = 0; e->pk_n = 0; }
        }
        CHECK(ms == 40000 && e->car->stats.leaves == 0 && e->car->stats.takeovers == 1 && e->car->dropped == 0, "bursts of 1 MB in a second: the picture never breaks off");
        CHECK(longest > 600u && longest < DCC_CAR_BEHIND_MAX, "the ring took them");
        env_free(e);
    }
}

static void test_beta26_profile_index(void)
{
    SECTION("beta.26: the profile index only changes for an SPS that names another profile; a unit without an SPS keeps it");
    {   struct env *e = env_new();
        uint8_t au[400];
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->take_prof == 0, "TAKEOVER with profile index 0");
        au[0] = 0; au[1] = 0; au[2] = 0; au[3] = 1; au[4] = 0x65;
        for (i = 5; i < sizeof(au); ++i) au[i] = (uint8_t)(0x80u | (rnd() & 0x7fu));
        phone_pts += 3600;
        CHECK(dcc_car_push_au(e->car, au, sizeof(au), phone_pts, 1, e->now) == 0, "a key frame without an SPS is queued");
        CHECK(e->car->meta[(e->car->tail - 3u) & DCC_CAR_RING_MASK].prof == 0 && e->car->cur_prof == 0 && e->car->stats.sps_missing == 1 && !e->car->prof[1].used, "it keeps the profile index 0, no entry is made");
        CHECK(push_key(e, 3000) == 0 && e->car->cur_prof == 0 && !e->car->prof[1].used && e->car->stats.profile_switches == 0, "an SPS with the same profile / constraints / level: index 0, no new entry");
        env_packets(e, 300);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.leave_reason[DCC_CAR_R_PROFILE] == 0, "TAKEOVER goes on, no PROFILE leave");
        /* an index that differs while the values do not (a replaced table entry): no leave */
        {   uint32_t at = e->car->tail;
            phone_pts += 3600;
            CHECK(dcc_car_push_au(e->car, au, sizeof(au), phone_pts, 1, e->now) == 0, "a key frame is queued");
            e->car->prof[1].profile = 0x64; e->car->prof[1].compat = 0x00; e->car->prof[1].level = 0x1f; e->car->prof[1].used = 1;
            e->car->meta[at & DCC_CAR_RING_MASK].prof = 1;
        }
        env_packets(e, 300);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.profile_same_triple == 1 && e->car->stats.leave_reason[DCC_CAR_R_PROFILE] == 0, "another index with the same values: counted, no leave");
        push(e, 3000, 1, 0x4d, 0x00, 0x28);                    /* a real change */
        env_packets(e, 300);
        CHECK(e->car->stats.profile_switches == 1 && e->car->stats.leave_reason[DCC_CAR_R_PROFILE] == 1, "another profile / level: a new index and the PROFILE leave");
        pushed_clear(); env_free(e);
    }
}

static void test_beta26_pmt(void)
{
    SECTION("beta.26: the PMT is only patched when the descriptor differs");
    {   struct env *e = env_new();
        struct report r;
        e->g.profile = 0x64; e->g.compat = 0x00; e->g.level = 0x1f;     /* the factory already announces what the phone picture is */
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 400);
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.pmt_patched == 0 && e->car->stats.pmt_same >= 3, "PMTs that carry the values already are left as they are, counted");
        CHECK(r.stream_ok && r.pmt_patched == 0 && r.bad_pmt == 0 && r.bad_other == 0 && r.cc_errors == 0, "the stream shows the factory PMT, version unchanged");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();
        e->g.pmt_version = 5;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 400);
        env_flush(e);
        {   unsigned k, patched = 0, ok = 1;
            for (k = 0; k < e->dev_n / PKT; ++k) {
                const uint8_t *o = e->dev + (size_t)k * PKT, *in = e->pk_in + (size_t)k * PKT;
                if (pid_of(o) == PMTPID && memcmp(o, in, PKT) != 0) { ++patched; if (((o[10] >> 1) & 31u) != 6u) ok = 0; }
            }
            CHECK(patched >= 2 && ok, "a PMT that differs is patched with the version of the factory PMT + 1, every time");
        }
        pushed_clear(); env_free(e);
    }
}

static void test_beta26_diagnosis(void)
{
    static const uint8_t iphone[] = { 0x27, 0x64, 0x00, 0x1e, 0xac, 0x13, 0x14, 0x50, 0x10, 0x03, 0x1e, 0x22, 0x59, 0xb8, 0x08, 0x68, 0x30, 0x36, 0x82, 0x21, 0x19, 0x60 };
    struct env *e = env_new();
    uint8_t au[100];
    size_t n;
    SECTION("beta.26: what the phone picture looks like is recorded at the start of TAKEOVER (diagnosis only)");
    session(e);
    env_packets(e, 120);
    n = make_real_au(au, iphone, sizeof(iphone), 1);
    phone_pts += 3600;
    CHECK(dcc_car_push_au(e->car, au, n, phone_pts, 1, e->now) == 0, "key frame with the SPS of the iPhone");
    CHECK(e->car->stats.sps_num_ref == 4u && e->car->stats.sps_crop[1] == 7u && e->car->stats.sps_crop[3] == 4u && e->car->stats.sps_crop[0] == 0u && e->car->stats.sps_crop[2] == 0u, "reference pictures and cropping of the last SPS in the counters");
    env_packets(e, 150);
    CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->take.gen == 1u, "TAKEOVER, one record");
    CHECK(e->car->take.profile == 0x64 && e->car->take.compat == 0x00 && e->car->take.level == 0x1e && e->car->take.width == 1010u && e->car->take.height == 376u && e->car->take.num_ref == 4u &&
          e->car->take.crop[0] == 0u && e->car->take.crop[1] == 7u && e->car->take.crop[2] == 0u && e->car->take.crop[3] == 4u, "profile, constraints, level, size, reference pictures and cropping of the picture that starts");
    CHECK(e->car->take.pcr_known && e->car->take.behind_pk == 0u && e->car->take.bump_90k == 0u && e->car->take.retake == 0u && e->car->take.pts_minus_pcr_ms > -2000 && e->car->take.pts_minus_pcr_ms < 2000, "time stamp minus PCR, backlog behind the key unit, bump: plausible");
    CHECK(e->car->stats.pts_fdiag_valid && e->car->stats.pts_minus_fpts_min <= 25 && e->car->stats.pts_minus_fpts_max >= 25, "per picture: the time stamp minus the factory picture's (the first one is the lead of 25 ms)");
    pushed_clear(); env_free(e);
}

static unsigned cov_takeovers, cov_returns, cov_delta, cov_leaves, cov_hold_nulls;

static void test_stale_key(void)
{
    SECTION("a key frame that waited too long is not played; the ring is emptied and a fresh key frame is asked for");
    {   struct env *e = env_new();
        unsigned i, req;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        for (i = 0; i < 150; ++i) push_delta(e, 2000);                          /* 150 x 11 packets behind the key: 1650 > 1536 */
        req = e->car->key_req;
        env_packets(e, 300);
        CHECK(e->car->stats.stale_keys >= 1 && e->car->key_req > req && e->car->stats.takeovers == 0, "more than 1536 packets behind the key: stale, ring emptied, key frame asked for");
        CHECK(dcc_car_backlog_ring(e->car) == 0, "ring empty");
        pushed_clear(); env_free(e);
    }
    {   /* beta.26: 640..1536 packets behind the key frame is no longer stale: the chain is played, nothing is thrown away */
        struct env *e = env_new();
        unsigned i, req;
        struct report r;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        for (i = 0; i < 100; ++i) push_delta(e, 2000);                          /* 100 x 11 = 1100 packets behind the key: above the old limit of 640, below 1536 */
        req = e->car->key_req;
        env_packets(e, 300);
        CHECK(e->car->stats.stale_keys == 0 && e->car->key_req == req && e->car->stats.takeovers == 1 && e->car->dropped == 0, "1100 packets behind the key: not stale, TAKEOVER starts, nothing thrown away");
        env_packets(e, 3000);
        env_flush(e);
        check_stream(e, &r, 1);
        CHECK(r.stream_ok && r.cc_errors == 0 && r.bad_other == 0 && r.bad_pmt == 0, "the long chain plays with gapless counters");
        pushed_clear(); env_free(e);
    }
    {   struct env *e = env_new();
        unsigned req;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
        req = e->car->key_req;
        e->car->arm_blocked = 0;
        {   uint8_t junk[3] = { 9, 9, 9 };
            env_write(e, junk, 3);
        }
        CHECK(e->car->key_req == req + 1 && e->car->state == DCC_CAR_PASS, "a hard exit empties the ring and counts a key frame request");
        dcc_car_session_end(e->car);
        req = e->car->key_req;
        env_packets(e, 40);
        CHECK(e->car->key_req == req, "no request while the source is not active");
        pushed_clear(); env_free(e);
    }
}

static void test_hunt(void)
{
    SECTION("sync search: garbage between packets");
    {   struct env *e = env_new();
        unsigned i, k;
        uint8_t junk[300];
        dcc_car_set_enabled(e->car, 1);
        e->deliver_mode = 1;
        env_packets(e, 40);
        for (k = 0; k < 300; ++k) junk[k] = (uint8_t)(rnd() | 1u);
        junk[0] = 0x00;
        env_write(e, junk, 300);
        env_packets(e, 30);
        CHECK(e->car->stats.sync_losses >= 1 && e->car->synced && e->car->stats.resyncs >= 1, "lost, found again");
        CHECK(e->dev_n == e->in_n && memcmp(e->dev, e->in, e->in_n) == 0, "observing: the stream, junk included, is passed on byte for byte");
        for (i = 0; i < 5; ++i) env_packets(e, 40);
        CHECK(e->car->stats.pmt_seen > 3, "the PMT is read again");
        env_free(e);
    }
}

static void test_random(void)
{
    unsigned round;
    SECTION("random runs (any pieces, any device, any phone behaviour)");
    for (round = 0; round < 60; ++round) {
        struct env *e = env_new();
        unsigned step, ok = 1;
        struct report r;
        e->deliver_mode = (int)(rnd() % 4u);
        e->step_ms = 1 + rnd() % 4u;
        session(e);
        for (step = 0; step < 400; ++step) {
            unsigned a = rnd() % 100u;
            if (a < 8) push_key(e, 500 + rnd() % 40000u);
            else if (a < 40) push_delta(e, 100 + rnd() % 8000u);
            else if (a < 42) dcc_car_session_end(e->car);
            else if (a < 44) dcc_car_session_begin(e->car, e->now);
            else if (a < 46) e->accept_max = (long)(rnd() % 3u ? -1 : (long)(1 + rnd() % 3000u));
            else if (a < 47) e->accept_max = -1;
            else if (a < 48) e->g.pes_len = rnd() & 0xffffu;
            env_packets(e, 1 + rnd() % 60u);
            if (e->car->state > DCC_CAR_RETURN_HOLD) ok = 0;
            if (dcc_car_backlog_out(e->car) > DCC_CAR_OUT_PACKETS) ok = 0;
            if (dcc_car_backlog_ring(e->car) > DCC_CAR_RING_LIMIT) ok = 0;
        }
        e->accept_max = -1;
        env_packets(e, 3);
        env_flush(e);
        check_stream(e, &r, 1);
        if (!(r.stream_ok && r.bad_other == 0 && r.bad_pmt == 0 && r.cc_errors == 0 && e->car->stats.cc_errors_out == 0)) {
            printf("  round %u: stream_ok=%d bad_other=%u bad_pmt=%u cc=%u/%u mode=%d\n", round, r.stream_ok, r.bad_other, r.bad_pmt, r.cc_errors, e->car->stats.cc_errors_out, e->deliver_mode);
            ok = 0;
        }
        cov_takeovers += e->car->stats.takeovers; cov_returns += e->car->stats.returns; cov_leaves += e->car->stats.leaves; cov_hold_nulls += e->car->stats.null_made; if (e->car->cc_delta) ++cov_delta;
        CHECK(ok, "random run: stream length, PAT/PCR identity, PMT CRC, gapless counters, states and queues in range");
        pushed_clear();
        env_free(e);
    }
}

/* a write that is bigger than the output queue (1800 packets in one call) must not lose a byte */
static void test_big_write(void)
{
    struct env *e = env_new();
    unsigned i, n = 1800;
    uint8_t *buf = malloc((size_t)n * PKT);
    size_t in0, dev0;
    SECTION("one write of 1800 packets while engaged: sliced, nothing lost");
    e->deliver_mode = 1;
    session(e);
    env_packets(e, 120);
    push_key(e, 6000);
    for (i = 0; i < 3; ++i) push_delta(e, 1500);
    env_packets(e, 200);
    CHECK(e->car->engaged, "engaged");
    in0 = e->in_n; dev0 = e->dev_n;
    for (i = 0; i < n; ++i) { fgen_next(&e->g, buf + (size_t)i * PKT); e->now += 2; }
    env_heartbeat(e);
    memcpy(e->in + e->in_n, buf, (size_t)n * PKT);
    e->in_n += (size_t)n * PKT;
    CHECK(dcc_car_feed(e->car, buf, (size_t)n * PKT, e->now, env_sink, e) == (long)n * (long)PKT, "the whole length is reported as consumed");
    env_flush(e);
    CHECK(e->dev_n - dev0 == e->in_n - in0, "every byte reached the device");
    CHECK(e->car->stats.out_overflow == 0 && e->car->stats.hard_exits == 0, "no overflow, no hard exit");
    free(buf);
    pushed_clear();
    env_free(e);
}

static long slow_sink(const uint8_t *d, size_t n, void *o)
{
    struct env *e = (struct env *)o;
    size_t take = n > 100u ? 100u : n;
    memcpy(e->dev + e->dev_n, d, take);
    e->dev_n += take;
    return (long)take;
}

/* the release (switch off, close) with a device that takes 100 bytes per call: the queue is not cut inside a packet */
static void test_release_slow_device(void)
{
    struct env *e = env_new();
    unsigned i;
    SECTION("release with a device that takes the bytes in pieces: everything held arrives");
    e->deliver_mode = 1;
    session(e);
    env_packets(e, 120);
    push_key(e, 6000);
    for (i = 0; i < 3; ++i) push_delta(e, 1500);
    env_packets(e, 200);
    e->accept_zero = 1;
    env_packets(e, 30);
    e->accept_zero = 0;
    CHECK(e->car->engaged && dcc_car_backlog_out(e->car) >= 29, "a backlog of about 30 packets");
    dcc_car_release(e->car, slow_sink, e, e->now);
    CHECK(e->dev_n == e->in_n, "the device got every byte the factory wrote");
    pushed_clear();
    env_free(e);
}

/* a damaged ring packet (no PES header where one belongs): the counter must not skip */
static void test_pes_failure_counter(void)
{
    struct env *e = env_new();
    struct report r;
    unsigned i;
    uint32_t h;
    SECTION("damaged ring packet: back to the factory stream without a counter gap");
    e->deliver_mode = 1;
    session(e);
    env_packets(e, 120);
    push_key(e, 3000);
    for (i = 0; i < 6; ++i) push_delta(e, 1500);
    env_packets(e, 160);
    CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
    push_delta(e, 1500);
    push_delta(e, 1500);
    for (h = e->car->head + e->car->cur_unit_left; h != e->car->tail; ++h)
        if (e->car->meta[h & DCC_CAR_RING_MASK].flags & DCC_CAR_F_START) e->car->ring[h & DCC_CAR_RING_MASK][7] = 0x55;
    env_packets(e, 400);
    env_flush(e);
    CHECK(e->car->stats.pes_failed == 1 && e->car->state == DCC_CAR_PASS, "the damage was found, PASS");
    check_stream(e, &r, 1);
    CHECK(r.cc_errors == 0 && r.stream_ok, "continuity counter of the video PID without a gap, same number of bytes");
    pushed_clear();
    env_free(e);
}

/* switch off after a return (the counter delta is not 0), then on again: the old shift must not come back */
static void test_release_clears_delta(void)
{
    struct env *e = env_new();
    unsigned i;
    SECTION("release clears the counter delta");
    e->deliver_mode = 0;
    session(e);
    env_packets(e, 120);
    push_key(e, 5000);
    for (i = 0; i < 4; ++i) push_delta(e, 1000);
    env_packets(e, 150);
    CHECK(e->car->state == DCC_CAR_TAKEOVER, "TAKEOVER");
    dcc_car_session_end(e->car);
    env_packets(e, 6000);
    CHECK(e->car->state == DCC_CAR_PASS && e->car->cc_delta != 0, "returned with a counter delta");
    dcc_car_release(e->car, env_sink, e, e->now);
    CHECK(e->car->cc_delta == 0 && !e->car->engaged, "after the release: no delta, observing");
    dcc_car_set_enabled(e->car, 0);
    env_packets(e, 100);
    dcc_car_set_enabled(e->car, 1);
    dcc_car_stream_unknown(e->car);
    env_heartbeat(e);
    env_packets(e, 40);
    CHECK(e->car->cc_delta == 0, "after switching on again: still no delta");
    pushed_clear();
    env_free(e);
}

/* ====================================================================================================================================== */
/* beta.25: a picture that stands still, the size in the SPS, time stamps over a second takeover                                          */
/* ====================================================================================================================================== */

/* A standing picture: the phone sends no new picture while the map does not change, only keepalive packets (the video gate worker sees the counter move and calls dcc_car_note_alive).
 * Up to beta.24 only the ring counted as "the source is there": 100 s without a ring packet ended TAKEOVER and the factory map came back although the phone was fine. */
static void test_standing_picture(void)
{
    SECTION("a standing picture: keepalives keep the takeover, silence still ends it");
    {   /* a note every 4 s for 200 s: TAKEOVER stays, nothing is left */
        struct env *e = env_new();
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        e->step_ms = 40;
        env_packets(e, 20);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->alive_seen == 0 && e->car->stats.alive_notes == 0, "TAKEOVER, no sign of life noted yet");
        for (i = 0; i < 5000; ++i) { env_packets(e, 1); if ((i & 3) == 0) dcc_car_note_au(e->car, e->now); if ((i % 100) == 0) dcc_car_note_alive(e->car, e->now); }
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.leaves == 0 && e->car->stats.leave_reason[DCC_CAR_R_IDLE] == 0, "200 s with nothing in the ring but a sign of life every 4 s: TAKEOVER stays, no IDLE");
        CHECK(e->car->stats.alive_notes == 50u && e->car->alive_seen == 1u, "the signs of life are counted");
        /* then the phone is gone: 100 s after the last sign of life it ends, as it did before */
        for (i = 0; i < 2400; ++i) env_packets(e, 1);        /* 96 s */
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.leave_reason[DCC_CAR_R_IDLE] == 0, "96 s after the last sign of life: not yet");
        for (i = 0; i < 400; ++i) env_packets(e, 1);         /* 16 s more */
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_IDLE] == 1, "more than 100 s after the last sign of life: IDLE");
        pushed_clear(); env_free(e);
    }
    {   /* one sign of life 8 s into the silence: IDLE is 100 s after THAT, not after the last ring packet (the later of the two counts) */
        struct env *e = env_new();
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        e->step_ms = 40;
        env_packets(e, 20);
        for (i = 0; i < 200; ++i) env_packets(e, 1);         /* 8 s */
        dcc_car_note_alive(e->car, e->now);
        for (i = 0; i < 2400; ++i) env_packets(e, 1);        /* 96 s: the ring has been silent for 104 s, the sign of life is 96 s old */
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->stats.leave_reason[DCC_CAR_R_IDLE] == 0, "ring silent for 104 s, sign of life 96 s ago: no IDLE");
        for (i = 0; i < 300; ++i) env_packets(e, 1);         /* 12 s more: 108 s after the sign of life */
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_IDLE] == 1, "100 s after the sign of life: IDLE");
        pushed_clear(); env_free(e);
    }
    {   /* a sign of life that is OLDER than the ring packets changes nothing (both must be older than 100 s) */
        struct env *e = env_new();
        unsigned i;
        session(e);
        dcc_car_note_alive(e->car, e->now);                  /* long before the takeover */
        env_packets(e, 120);
        push_key(e, 3000);
        e->step_ms = 40;
        env_packets(e, 20);
        for (i = 0; i < 2600; ++i) { env_packets(e, 1); if ((i & 3) == 0) dcc_car_note_au(e->car, e->now); }
        CHECK(e->car->stats.leave_reason[DCC_CAR_R_IDLE] == 1, "an old sign of life does not hold a takeover that has been silent for 100 s");
        pushed_clear(); env_free(e);
    }
    {   /* a sign of life never starts or ends anything by itself: no ring, no takeover; the stream stays what the factory wrote */
        struct env *e = env_new();
        struct report r;
        session(e);
        dcc_car_note_alive(e->car, e->now);
        env_packets(e, 400);
        dcc_car_note_alive(e->car, e->now);
        env_packets(e, 400);
        check_stream(e, &r, 0);
        CHECK(e->car->stats.takeovers == 0 && !e->car->engaged && r.stream_ok && e->dev_n == e->in_n && memcmp(e->dev, e->in, e->in_n) == 0, "signs of life without a picture: the factory stream goes through untouched");
        pushed_clear(); env_free(e);
    }
    dcc_car_note_alive(NULL, 5);                            /* harmless without a carrier */
}

/* An AU with a REAL SPS: nal is the SPS with its NAL header, followed by a PPS and the start of an IDR slice */
static size_t make_real_au(uint8_t *au, const uint8_t *nal, size_t nal_len, int with_pps)
{
    static const uint8_t sc[] = { 0, 0, 0, 1 };
    static const uint8_t pps[] = { 0, 0, 0, 1, 0x68, 0xce, 0x3c, 0x80 };
    static const uint8_t idr[] = { 0, 0, 0, 1, 0x65, 0x88, 0x84, 0x21, 0xa0, 0x11, 0x22, 0x33 };
    size_t n = 0;
    memcpy(au, sc, 4); n = 4;
    memcpy(au + n, nal, nal_len); n += nal_len;
    if (with_pps) { memcpy(au + n, pps, sizeof(pps)); n += sizeof(pps); }
    memcpy(au + n, idr, sizeof(idr)); n += sizeof(idr);
    return n;
}

static void test_sps_size(void)
{
    /* the SPS of the 41-byte avcC the iPhone sent in the car (native/video/tests/avc_test.c): coded 1024 x 384, cropped to 1010 x 376; NAL header 0x27 (nal_ref_idc 1) */
    static const uint8_t iphone[] = { 0x27, 0x64, 0x00, 0x1e, 0xac, 0x13, 0x14, 0x50, 0x10, 0x03, 0x1e, 0x22, 0x59, 0xb8, 0x08, 0x68, 0x30, 0x36, 0x82, 0x21, 0x19, 0x60 };
    /* a baseline 800 x 480 (libx264) */
    static const uint8_t base31[] = { 0x67, 0x42, 0xc0, 0x1f, 0xda, 0x03, 0x20, 0xf6, 0xc0, 0x44, 0x00, 0x00, 0x03, 0x00, 0x04, 0x00, 0x00, 0x03, 0x00, 0xc8, 0x3c, 0x60, 0xca, 0x80 };
    struct dcc_car *c = calloc(1, sizeof(*c));
    uint8_t au[400];
    size_t n;
    SECTION("the size of the picture, read from the SPS of a key frame (diagnosis only)");
    dcc_car_init(c);
    dcc_car_session_begin(c, 10);
    CHECK(c->stats.sps_width == 0 && c->stats.sps_height == 0 && c->stats.sps_unreadable == 0, "nothing read yet");
    n = make_real_au(au, iphone, sizeof(iphone), 1);
    CHECK(dcc_car_push_au(c, au, n, 100, 1, 10) == 0, "the key frame with the iPhone's SPS is queued");
    CHECK(c->stats.sps_width == 1010u && c->stats.sps_height == 376u && c->stats.sps_unreadable == 0u, "1010 x 376 after cropping (the SPS codes 1024 x 384)");
    CHECK(c->prof[0].profile == 0x64 && c->prof[0].level == 0x1e && c->stats.sps_found == 1, "the profile table still gets profile and level");
    c->head = c->tail;
    n = make_real_au(au, base31, sizeof(base31), 1);
    CHECK(dcc_car_push_au(c, au, n, 200, 1, 11) == 0 && c->stats.sps_width == 800u && c->stats.sps_height == 480u, "another SPS: the size follows (800 x 480)");
    c->head = c->tail;
    /* the SPS is the last NAL of the unit: it is read to the end of the data */
    memcpy(au, "\0\0\0\1", 4); memcpy(au + 4, iphone, sizeof(iphone));
    CHECK(dcc_car_push_au(c, au, 4 + sizeof(iphone), 300, 1, 12) == 0 && c->stats.sps_width == 1010u && c->stats.sps_height == 376u, "an SPS at the very end of the unit is read too");
    c->head = c->tail;
    /* a delta frame has no SPS: the size stays */
    make_au(au, 200, 0, 0, 0, 0);
    CHECK(dcc_car_push_au(c, au, 200, 400, 0, 13) == 0 && c->stats.sps_width == 1010u && c->stats.sps_height == 376u && c->stats.sps_unreadable == 0u, "a delta frame: size unchanged");
    c->head = c->tail;
    /* an SPS cut off before the size: counted, the last good size stays */
    {   static const uint8_t cut[] = { 0x67, 0x64, 0x00, 0x1e, 0xac };
        n = make_real_au(au, cut, sizeof(cut), 1);
        CHECK(dcc_car_push_au(c, au, n, 500, 1, 14) == 0 && c->stats.sps_unreadable == 1u && c->stats.sps_width == 1010u && c->stats.sps_height == 376u, "an SPS that cannot be read: counted, the last size stays");
        c->head = c->tail;
    }
    /* an SPS that goes on with zeros is cut at the next start code and refused, not shown */
    {   uint8_t junk[40];
        memset(junk, 0, sizeof(junk)); junk[0] = 0x67; junk[1] = 0x64; junk[2] = 0; junk[3] = 0x1e;
        n = make_real_au(au, junk, sizeof(junk), 0);
        CHECK(dcc_car_push_au(c, au, n, 600, 1, 15) == 0 && c->stats.sps_unreadable == 2u && c->stats.sps_width == 1010u, "zeros behind a valid profile header: counted, size unchanged");
    }
    free(c);
}

/* The takeover that follows a takeover (a profile change, a refused unit, a stop): its first time stamp must not fall behind the last one that was sent. */
struct retake {
    int left;                       /* TAKEOVER was left after the first takeover */
    unsigned bumps, takeovers;
    uint64_t last_before;           /* the last time stamp of the first takeover */
    uint64_t first_after;           /* the first time stamp of the second one, as it left the device */
    uint64_t second_after;          /* the second unit of the second takeover */
    uint64_t factory_there;         /* PTS of the factory picture the first unit of the second takeover replaced */
    unsigned units_after;
};

static void retake_run(uint64_t start_pts, int poke, uint64_t ref, int64_t rel, struct retake *out)
{
    struct env *e = env_new();
    struct report r0, r1;
    unsigned n = 0, n0;
    memset(out, 0, sizeof(*out));
    e->g.pts = start_pts;
    session(e);
    env_packets(e, 120);
    push_key(e, 3000);
    env_packets(e, 150);
    push_delta(e, 800);
    push(e, 3000, 1, 0x4d, 0x00, 0x28);                         /* another profile: the first takeover ends at this key frame */
    push_delta(e, 800);
    while (e->car->state == DCC_CAR_TAKEOVER && n++ < 800) env_packets(e, 1);
    out->left = e->car->state != DCC_CAR_TAKEOVER;
    out->last_before = e->car->cur_pts;
    check_stream(e, &r0, 1);
    n0 = r0.ours_first_n;
    if (poke) e->car->cur_pts = (ref + (uint64_t)rel) & MASK33;
    env_packets(e, 700);
    env_flush(e);
    check_stream(e, &r1, 1);
    out->bumps = e->car->stats.pts_bumps;
    out->takeovers = e->car->stats.takeovers;
    out->units_after = r1.ours_first_n > n0 ? r1.ours_first_n - n0 : 0;
    if (r1.ours_first_n > n0 + 1) {
        out->first_after = r1.ours_pts[n0];
        out->second_after = r1.ours_pts[n0 + 1];
        out->factory_there = e->pk_pts[r1.ours_first[n0]] & MASK33;
    }
    pushed_clear(); env_free(e);
}

static void test_pts_bump(void)
{
    struct retake a, b;
    uint64_t n1, delta, start;
    unsigned k;
    static const struct { int64_t rel; int bump; const char *what; } cases[] = {
        { -1, 0, "the last one is just before the new one (behind 0): nothing to do" },
        { 0, 1, "the same time stamp as the last one: raised by 1" },
        { 1000, 1, "1000 ticks ahead: raised to last + 1" },
        { 44998, 1, "44998 ticks ahead (the deficit is 44999, the window): raised" },
        { 44999, 0, "44999 ticks ahead (the deficit is 45000, outside the window): a new timeline, not raised" },
        { 200000, 0, "200000 ticks ahead: a new timeline, not raised" },
        { -5, 0, "the new one is 5 ticks after the last one: nothing to do (33-bit arithmetic)" },
        { -100000, 0, "100000 ticks after: nothing to do" },
    };
    SECTION("time stamps over a second takeover: never behind the last one sent");
    retake_run(900000, 0, 0, 0, &a);
    CHECK(a.left && a.takeovers == 2 && a.units_after >= 2, "the profile change ends the takeover and the picture comes back");
    CHECK(a.bumps == 0, "the normal path: no bump");
    CHECK(a.first_after == ((a.factory_there + DCC_CAR_PTS_LEAD) & MASK33), "the normal path: the first picture of the second takeover is the factory picture + 2250, as before");
    CHECK(a.second_after == a.first_after + 3600u, "the units keep their distance");
    CHECK(((a.first_after - a.last_before) & MASK33) >= 1u && ((a.first_after - a.last_before) & MASK33) < 0x80000000u, "the second takeover starts after the last time stamp of the first one without help");
    n1 = a.first_after;
    delta = n1 - 900000u;
    for (k = 0; k < sizeof(cases) / sizeof(cases[0]); ++k) {
        retake_run(900000, 1, n1, cases[k].rel, &b);
        CHECK(b.takeovers == 2 && b.units_after >= 2, cases[k].what);
        CHECK(b.bumps == (unsigned)cases[k].bump, cases[k].what);
        if (cases[k].bump) {
            CHECK(b.first_after == ((n1 + (uint64_t)cases[k].rel + 1u) & MASK33), "the first time stamp is the last one + 1");
            CHECK(b.second_after == b.first_after + 3600u, "the offset moved as a whole: the units keep their distance");
        } else {
            CHECK(b.first_after == n1, "not raised: the factory time stamp + 2250, as before");
        }
    }
    /* over the 33-bit wrap: the factory clock is just below 2^33 when the second takeover starts */
    start = (MASK33 - 500u - delta) & MASK33;
    retake_run(start, 0, 0, 0, &a);
    CHECK(a.takeovers == 2 && a.bumps == 0 && a.first_after == ((start + delta) & MASK33) && a.first_after == MASK33 - 500u, "wrap: the normal path is the same near 2^33");
    retake_run(start, 1, a.first_after, 1000, &b);
    CHECK(b.bumps == 1 && b.first_after == 500u && b.second_after == b.first_after + 3600u, "wrap: the last one is just above 0, the new one just below 2^33: raised across the wrap");
    retake_run(start, 1, a.first_after, -1000, &b);
    CHECK(b.bumps == 0 && b.first_after == a.first_after, "wrap: the last one is before the new one (both below 2^33): nothing to do");
    {   /* a new factory stream starts from scratch: what was sent on the old one does not count */
        struct env *e = env_new();
        unsigned i;
        session(e);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 150);
        CHECK(e->car->state == DCC_CAR_TAKEOVER && e->car->pts_sent == 1u && e->car->stats.pts_bumps == 0, "the first takeover sent time stamps, nothing was raised");
        e->car->cur_pts = (e->g.pts + 1000u) & MASK33;       /* "the last one" is far ahead of this stream's clock */
        dcc_car_stream_open(e->car);
        CHECK(e->car->pts_sent == 0u, "a new factory stream: nothing sent yet");
        for (i = 0; i < 3; ++i) push_delta(e, 500);
        env_packets(e, 120);
        push_key(e, 3000);
        env_packets(e, 300);
        CHECK(e->car->stats.takeovers >= 2 && e->car->state == DCC_CAR_TAKEOVER && e->car->stats.pts_bumps == 0, "the takeover on the new stream is not raised by the old stream's last time stamp");
        pushed_clear(); env_free(e);
    }
}

int main(void)
{
    crc_init();
    printf("struct dcc_car: %lu bytes\n", (unsigned long)sizeof(struct dcc_car));
    test_crc();
    test_packetizer();
    test_sps();
    test_producer_limits();
    test_passthrough();
    test_takeover_flows();
    test_return();
    test_leave_reasons();
    test_hard_exits();
    test_arming();
    test_alignment_start();
    test_wrap();
    test_512();
    test_partial_backlog();
    test_release_and_open();
    test_observe_readonly();
    test_return_without_key();
    test_patch_window();
    test_retake_after_drop();
    test_session_flush();
    test_stale_key();
    test_hunt();
    test_big_write();
    test_release_slow_device();
    test_pes_failure_counter();
    test_release_clears_delta();
    test_standing_picture();
    test_sps_size();
    test_pts_bump();
    test_beta26_timers();
    test_beta26_ring_backlog();
    test_extra();
    test_beta26_profile_index();
    test_beta26_pmt();
    test_beta26_diagnosis();
    test_random();
    CHECK(cov_takeovers >= 60 && cov_returns >= 5 && cov_leaves >= 30 && cov_delta >= 3 && cov_hold_nulls > 1000, "the random runs reached takeovers, leaves, returns and a counter delta");
    printf("random runs: %u takeovers, %u leaves, %u returns, %u runs ended with a counter delta, %u null packets made\n", cov_takeovers, cov_leaves, cov_returns, cov_delta, cov_hold_nulls);
    printf("%d checks, %d failed\n", checks, failures);
    puts(failures ? "CARRIER TEST FAILED" : "CARRIER TEST PASSED");
    return failures ? 1 : 0;
}
