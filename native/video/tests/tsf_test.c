/* Host test for the factory-like TS profile (src/dcc_tsf.c). An independent reader takes the blocks apart again and checks the shape that the
 * profile promises: block size and cadence of the clock, PCR packet first, PAT/PMT in the first block (and the PIDs they name), null padding,
 * continuity counters, PES header (PTS/DTS), reassembly of the access unit byte for byte, stuffing at every length around a packet boundary,
 * overflow, the "take over PAT/PMT" option and the invalid configurations. */
#include "dcc_tsf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static void check(int ok, const char *what)
{
    printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}

static struct dcc_tsf tsf;   /* 288 KB: static */

static unsigned pid_of(const uint8_t *p) { return ((unsigned)(p[1] & 0x1fu) << 8) | p[2]; }
static int has_payload(const uint8_t *p) { return (p[3] & 0x10u) != 0; }
static int has_adapt(const uint8_t *p) { return (p[3] & 0x20u) != 0; }
static unsigned payload_offset(const uint8_t *p) { return has_adapt(p) ? 5u + p[4] : 4u; }

static uint64_t read_ts(const uint8_t *b)
{
    return ((uint64_t)((b[0] >> 1) & 7u) << 30) | ((uint64_t)b[1] << 22) | ((uint64_t)(b[2] >> 1) << 15) | ((uint64_t)b[3] << 7) | (uint64_t)(b[4] >> 1);
}

static uint64_t read_pcr(const uint8_t *p)   /* PCR base of a packet whose adaptation field carries it */
{
    return ((uint64_t)p[6] << 25) | ((uint64_t)p[7] << 17) | ((uint64_t)p[8] << 9) | ((uint64_t)p[9] << 1) | (uint64_t)(p[10] >> 7);
}

static uint8_t au_bytes[300000];
static uint8_t block[DCC_TSF_MAX_BLOCK_PACKETS * DCC_TSF_PACKET];
static uint8_t reassembled[300000 + 64];

static void make_au(size_t n, unsigned seed)
{
    size_t i;
    unsigned x = seed * 2654435761u + 1u;
    au_bytes[0] = 0; au_bytes[1] = 0; au_bytes[2] = 0; au_bytes[3] = 1;
    for (i = 4; i < n; ++i) { x = x * 1664525u + 1013904223u; au_bytes[i] = (uint8_t)(x >> 24); }
}

/* Drains the queue block by block; reassembles the video PES and returns its length; 0 when the structure is wrong. */
struct drained {
    size_t pes_len;
    unsigned blocks;
    int structure_ok;
    int cc_ok;
    unsigned null_packets;
    int pcr_ok;
    int block_size_ok;
};

static struct drained drain(struct dcc_tsf *t, unsigned expect_video_pid)
{
    struct drained d;
    unsigned last_cc = 0xffu;
    uint64_t last_pcr = 0;
    int have_pcr = 0;
    memset(&d, 0, sizeof(d));
    d.structure_ok = d.cc_ok = d.pcr_ok = d.block_size_ok = 1;
    while (dcc_tsf_queued(t) || d.blocks == 0) {
        unsigned i, video = dcc_tsf_next_block(t, block), n = t->cfg.block_packets;
        ++d.blocks;
        for (i = 0; i < n; ++i) {
            const uint8_t *p = block + i * DCC_TSF_PACKET;
            unsigned pid = pid_of(p);
            if (p[0] != 0x47) d.structure_ok = 0;
            if (i == 0) {
                if (pid != t->cfg.pcr_pid || has_payload(p) || !has_adapt(p) || p[4] != 183u || !(p[5] & 0x10u)) d.structure_ok = 0;
                if (have_pcr && read_pcr(p) != last_pcr + (uint64_t)t->cfg.block_ms * 90u) d.pcr_ok = 0;
                last_pcr = read_pcr(p); have_pcr = 1;
            } else if (pid == 0x1fffu) {
                ++d.null_packets;
                if (!has_payload(p) || has_adapt(p)) d.structure_ok = 0;
            } else if (pid == expect_video_pid) {
                unsigned off = payload_offset(p), cc = p[3] & 15u;
                if (last_cc != 0xffu && cc != ((last_cc + 1u) & 15u)) d.cc_ok = 0;
                last_cc = cc;
                if (off > 188u) { d.structure_ok = 0; continue; }
                if (p[1] & 0x40u) {   /* a new PES: the previous one must have been complete (checked by the caller through lengths) */
                    if (memcmp(p + off, "\x00\x00\x01\xe0", 4) != 0) d.structure_ok = 0;
                }
                memcpy(reassembled + d.pes_len, p + off, 188u - off);
                d.pes_len += 188u - off;
            }
        }
        (void)video;
        if (dcc_tsf_queued(t) == 0) break;
    }
    if (d.blocks && t->cfg.block_packets * DCC_TSF_PACKET != (unsigned)(t->cfg.block_packets) * 188u) d.block_size_ok = 0;
    return d;
}

static void check_pes(const uint8_t *au, size_t n, int dts, uint64_t *pts_out, const char *name)
{
    size_t hlen = dts ? 19u : 14u, declared = ((size_t)reassembled[4] << 8) | reassembled[5];
    char what[160];
    uint64_t pts, d_;
    snprintf(what, sizeof(what), "%s: PES header (start code, flags, header length)", name);
    check(reassembled[0] == 0 && reassembled[1] == 0 && reassembled[2] == 1 && reassembled[3] == 0xe0 && reassembled[6] == 0x80 &&
          reassembled[7] == (dts ? 0xc0 : 0x80) && reassembled[8] == (dts ? 10 : 5), what);
    snprintf(what, sizeof(what), "%s: PES length field (0 only for a PES larger than 65535 bytes)", name);
    check(n + 3 + (dts ? 10 : 5) > 0xffff ? declared == 0 : declared == n + 3 + (dts ? 10u : 5u), what);
    pts = read_ts(reassembled + 9);
    snprintf(what, sizeof(what), "%s: PTS marker prefix %s", name, dts ? "0011" : "0010");
    check((reassembled[9] >> 4) == (dts ? 3u : 2u), what);
    if (dts) {
        d_ = read_ts(reassembled + 14);
        snprintf(what, sizeof(what), "%s: DTS equals PTS, prefix 0001", name);
        check(d_ == pts && (reassembled[14] >> 4) == 1u, what);
    }
    snprintf(what, sizeof(what), "%s: access unit reassembled byte for byte (%u bytes)", name, (unsigned)n);
    check(memcmp(reassembled + hlen, au, n) == 0, what);
    if (pts_out) *pts_out = pts;
}


/* ---- beta.17: a receiver that looks at the stream block by block, as the cluster does: continuity of the video PID, complete PES packets, time stamps going up */
struct rx {
    unsigned last_cc, cc_errors, pes_errors, pes_starts, pts_back;
    long declared, got;
    uint64_t last_pts, first_pts[64];
};

static void rx_init(struct rx *r) { memset(r, 0, sizeof(*r)); r->last_cc = 0xffu; r->declared = -1; }

static void rx_close_pes(struct rx *r)
{
    if (r->declared > 0 && r->got != r->declared + 6) ++r->pes_errors;   /* a bounded PES must have exactly the bytes it declares (6 for start code, stream id, length) */
    r->declared = -1;
}

static void rx_block(struct rx *r, const uint8_t *blk, unsigned packets, unsigned video_pid)
{
    unsigned i;
    for (i = 0; i < packets; ++i) {
        const uint8_t *p = blk + i * DCC_TSF_PACKET;
        unsigned off, cc;
        if (pid_of(p) != video_pid) continue;
        cc = p[3] & 15u;
        if (r->last_cc != 0xffu && cc != ((r->last_cc + 1u) & 15u)) ++r->cc_errors;
        r->last_cc = cc;
        off = payload_offset(p);
        if (p[1] & 0x40u) {
            uint64_t pts = read_ts(p + off + 9);
            rx_close_pes(r);
            r->declared = (long)(((unsigned)p[off + 4] << 8) | p[off + 5]);
            r->got = 0;
            if (r->pes_starts && pts <= r->last_pts) ++r->pts_back;
            r->last_pts = pts;
            if (r->pes_starts < 64u) r->first_pts[r->pes_starts] = pts;
            ++r->pes_starts;
        }
        r->got += (long)(188u - off);
    }
}

/* every queued packet goes out, the receiver sees it */
static void rx_drain(struct rx *r, struct dcc_tsf *t)
{
    while (dcc_tsf_queued(t)) { dcc_tsf_next_block(t, block); rx_block(r, block, t->cfg.block_packets, t->cfg.video_pid); }
}

int main(void)
{
    struct dcc_tsf_cfg cfg;
    struct drained d;
    size_t sizes[] = {1, 2, 5, 100, 166, 167, 168, 169, 170, 182, 183, 184, 185, 186, 350, 351, 352, 353, 354, 366, 367, 368, 369, 400, 1000, 5000, 20000};
    size_t k;
    uint64_t pts, first_pcr;
    unsigned i;

    puts("TS profile, factory-like (dcc_tsf)");
    dcc_tsf_default_cfg(&cfg);
    check(cfg.pmt_pid == 0x10 && cfg.pcr_pid == 0x1000 && cfg.video_pid == 0x11 && cfg.block_packets == 34 && cfg.block_ms == 13 &&
          cfg.lead_90k == 28800 && cfg.pes_dts == 1, "defaults: PMT 0x10, PCR 0x1000, video 0x11, 34 packets, 13 ms, lead 320 ms, PTS+DTS");
    check(dcc_tsf_check_cfg(&cfg) == 0, "defaults are usable");

    {   struct dcc_tsf_cfg bad;
        bad = cfg; bad.block_packets = 3; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: block of 3 packets");
        bad = cfg; bad.block_packets = 65; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: block of 65 packets");
        bad = cfg; bad.pcr_pid = bad.video_pid; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: PCR PID equals video PID");
        bad = cfg; bad.pcr_pid = 0; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: no PCR PID");
        bad = cfg; bad.video_pid = bad.pmt_pid; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: video PID equals PMT PID");
        bad = cfg; bad.pmt_pid = 0x1fff; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: PMT on the null PID");
        bad = cfg; bad.block_ms = 0; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: block interval 0");
        bad = cfg; bad.lead_90k = 450001; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: lead over 5 s");
        bad = cfg; bad.have_tables = 1; check(dcc_tsf_check_cfg(&bad) != 0, "invalid: taken-over tables without sync bytes");
        check(dcc_tsf_start(&tsf, &bad) != 0, "start refuses an invalid configuration");
        check(dcc_tsf_check_cfg(NULL) != 0, "invalid: no configuration");
    }

    /* an idle stream: PCR packet + nulls, the clock runs, PAT/PMT only in the first block */
    cfg.avc_profile = 66; cfg.avc_compat = 0xc0; cfg.avc_level = 31;
    check(dcc_tsf_start(&tsf, &cfg) == 0, "start");
    {
        uint64_t pcr0, pcr1;
        unsigned seen_psi = 0;
        dcc_tsf_next_block(&tsf, block);
        pcr0 = read_pcr(block);
        check(pid_of(block) == 0x1000 && pid_of(block + 188) == 0 && pid_of(block + 376) == 0x10, "first block: PCR packet, then PAT (PID 0), then PMT (PID 0x10)");
        for (i = 0; i < 34; ++i) if (pid_of(block + i * 188) == 0 || pid_of(block + i * 188) == 0x10) ++seen_psi;
        check(seen_psi == 2, "first block: exactly one PAT and one PMT");
        {   /* PAT: program 1 -> PMT PID; section CRC valid by construction, check the fields */
            const uint8_t *pat = block + 188;
            check(pat[3] == 0x10 && pat[4] == 0 && pat[5] == 0x00 && pat[6] == 0xb0 && pat[7] == 0x0d && pat[13] == 0x00 && pat[14] == 0x01 &&
                  ((pat[15] & 0x1f) << 8 | pat[16]) == 0x10, "PAT: pointer field 0, table 0, length 13, program 1 on PMT PID 0x10");
        }
        {   const uint8_t *pmt = block + 376;
            unsigned pcr_pid = (pmt[13] & 0x1f) << 8 | pmt[14], es_pid = (pmt[18] & 0x1f) << 8 | pmt[19];
            check(pmt[5] == 0x02 && pcr_pid == 0x1000 && pmt[17] == 0x1b && es_pid == 0x11, "PMT: table 2, PCR PID 0x1000, H.264 on PID 0x11");
            check(pmt[22] == 0x28 && pmt[23] == 4 && pmt[24] == 66 && pmt[25] == 0xc0 && pmt[26] == 31, "PMT: AVC video descriptor from the stream's own SPS values");
            check((((pmt[6] & 0x0f) << 8) | pmt[7]) == 24, "PMT: section length 24 with the descriptor");
        }
        check(pid_of(block + 3 * 188) == 0x1fff && pid_of(block + 33 * 188) == 0x1fff, "first block: padded with null packets");
        dcc_tsf_next_block(&tsf, block);
        pcr1 = read_pcr(block);
        check(pcr1 - pcr0 == 13u * 90u, "PCR advances by 13 ms (1170 ticks of 90 kHz = 351000 of 27 MHz) per block");
        {   unsigned n_psi = 0, n_pcr = 0, n_null = 0;
            for (i = 0; i < 34; ++i) { unsigned p = pid_of(block + i * 188); if (p == 0 || p == 0x10) ++n_psi; else if (p == 0x1000) ++n_pcr; else if (p == 0x1fff) ++n_null; }
            check(n_psi == 0 && n_pcr == 1 && n_null == 33, "second block: no PAT/PMT, one PCR packet, 33 null packets");
        }
        check(block[3] == 0x20 && block[4] == 183 && block[5] == 0x10, "PCR packet: adaptation field only, flag PCR");
        first_pcr = pcr1;
    }

    /* many access unit sizes around the packet boundary: reassembly byte for byte, counters, stuffing */
    for (k = 0; k < sizeof(sizes) / sizeof(sizes[0]); ++k) {
        char name[64];
        int key = (k & 1u) == 0;
        snprintf(name, sizeof(name), "size %u", (unsigned)sizes[k]);
        if (k == 0) dcc_tsf_start(&tsf, &cfg);
        dcc_tsf_next_block(&tsf, block);   /* PSI block */
        make_au(sizes[k], (unsigned)k + 1u);
        {   uint64_t before = dcc_tsf_clock90(&tsf);
            check(dcc_tsf_push_au(&tsf, au_bytes, sizes[k], key) == 0, name);
            d = drain(&tsf, 0x11);
            check(d.structure_ok && d.cc_ok && d.pcr_ok, "  structure, continuity counters and PCR steps");
            check_pes(au_bytes, sizes[k], 1, &pts, name);
            check(pts >= before + 28800u, "  PTS is at least clock + 320 ms");
            check(pts - before < 28800u + 90u * 13u * 40u, "  PTS is not later than lead + queue time");
        }
    }

    /* PTS runs ahead of the clock by the lead: measured at the packet that leaves first */
    dcc_tsf_start(&tsf, &cfg);
    dcc_tsf_next_block(&tsf, block);
    make_au(3000, 99);
    dcc_tsf_push_au(&tsf, au_bytes, 3000, 1);
    {   uint64_t clock = dcc_tsf_clock90(&tsf);
        dcc_tsf_next_block(&tsf, block);   /* carries the first packets */
        check(read_pcr(block) == clock, "the block that takes the first packet carries the clock value used for the PTS");
        {   int found = 0;
            for (i = 1; i < 34; ++i) if (pid_of(block + i * 188) == 0x11 && (block[i * 188 + 1] & 0x40)) {
                unsigned off = payload_offset(block + i * 188);
                found = read_ts(block + i * 188 + off + 9) == clock + 28800u;
            }
            check(found, "PTS = clock of the first block + 28800 ticks (320 ms)");
        }
    }

    /* access units that queue up: later PTS includes the time the queue takes, monotonic */
    dcc_tsf_start(&tsf, &cfg);
    dcc_tsf_next_block(&tsf, block);
    {   uint64_t p1 = 0, p2 = 0, p3 = 0;
        make_au(20000, 7); dcc_tsf_push_au(&tsf, au_bytes, 20000, 1);
        make_au(2000, 8);  dcc_tsf_push_au(&tsf, au_bytes, 2000, 0);
        make_au(2000, 9);  dcc_tsf_push_au(&tsf, au_bytes, 2000, 0);
        /* read the three PTS values from the queue before draining */
        {   uint32_t seen = 0;
            for (i = 0; i < dcc_tsf_queued(&tsf); ++i) {
                uint32_t at = (tsf.head + i) % DCC_TSF_QUEUE_PACKETS;
                const uint8_t *p = tsf.queue[at];
                if (p[1] & 0x40) { uint64_t v = read_ts(p + payload_offset(p) + 9); if (seen == 0) p1 = v; else if (seen == 1) p2 = v; else p3 = v; ++seen; }
            }
            check(seen == 3, "three PES in the queue");
        }
        check(p2 > p1 && p3 > p2, "PTS strictly increasing");
        check(p2 - p1 == 4u * 13u * 90u, "a late access unit gets a PTS that includes the queue time (109 packets ahead = 4 blocks of 13 ms)");
    }

    /* same clock value for several AUs queued in one block interval: strictly increasing by 1 */
    dcc_tsf_start(&tsf, &cfg);
    dcc_tsf_next_block(&tsf, block);
    {   uint64_t a = 0, b = 0;
        make_au(100, 1); dcc_tsf_push_au(&tsf, au_bytes, 100, 1);
        make_au(100, 2); dcc_tsf_push_au(&tsf, au_bytes, 100, 0);
        a = read_ts(tsf.queue[tsf.head] + payload_offset(tsf.queue[tsf.head]) + 9);
        b = read_ts(tsf.queue[(tsf.head + 1) % DCC_TSF_QUEUE_PACKETS] + payload_offset(tsf.queue[(tsf.head + 1) % DCC_TSF_QUEUE_PACKETS]) + 9);
        check(b > a, "two access units in one block interval: PTS still increases");
    }

    /* random access indicator */
    {   struct dcc_tsf_cfg c2 = cfg;
        c2.key_rai = 1;
        dcc_tsf_start(&tsf, &c2);
        dcc_tsf_next_block(&tsf, block);
        make_au(1000, 5); dcc_tsf_push_au(&tsf, au_bytes, 1000, 1);
        make_au(1000, 6); dcc_tsf_push_au(&tsf, au_bytes, 1000, 0);
        check((tsf.queue[tsf.head][3] & 0x30) == 0x30 && tsf.queue[tsf.head][4] >= 1 && (tsf.queue[tsf.head][5] & 0x40), "RAI on the first packet of a key frame");
        {   uint32_t second = 0;
            for (i = 1; i < dcc_tsf_queued(&tsf); ++i) if (tsf.queue[(tsf.head + i) % DCC_TSF_QUEUE_PACKETS][1] & 0x40) { second = i; break; }
            check(second && ((tsf.queue[(tsf.head + second) % DCC_TSF_QUEUE_PACKETS][5] & 0x40) == 0), "no RAI on a non-key frame");
        }
        d = drain(&tsf, 0x11);
        check(d.structure_ok && d.cc_ok, "with RAI: structure and counters still correct");
    }

    /* PTS only */
    {   struct dcc_tsf_cfg c2 = cfg;
        c2.pes_dts = 0;
        dcc_tsf_start(&tsf, &c2);
        dcc_tsf_next_block(&tsf, block);
        make_au(700, 11); dcc_tsf_push_au(&tsf, au_bytes, 700, 1);
        d = drain(&tsf, 0x11);
        check_pes(au_bytes, 700, 0, NULL, "PTS only");
        check(d.structure_ok && d.cc_ok, "PTS only: structure and counters");
    }

    /* a 70000 byte access unit: PES length 0 */
    dcc_tsf_start(&tsf, &cfg);
    dcc_tsf_next_block(&tsf, block);
    make_au(70000, 3);
    check(dcc_tsf_push_au(&tsf, au_bytes, 70000, 1) == 0, "70000 bytes queued");
    d = drain(&tsf, 0x11);
    check_pes(au_bytes, 70000, 1, NULL, "70000 bytes");
    check(d.structure_ok && d.cc_ok && d.pcr_ok, "70000 bytes: structure, counters, PCR");

    /* overflow: nothing queued, counted; flush empties */
    dcc_tsf_start(&tsf, &cfg);
    dcc_tsf_next_block(&tsf, block);
    make_au(250000, 4);
    check(dcc_tsf_push_au(&tsf, au_bytes, 250000, 1) == 0, "250000 bytes fit (1356 packets)");
    {   uint32_t queued = dcc_tsf_queued(&tsf);
        make_au(60000, 5);
        check(dcc_tsf_push_au(&tsf, au_bytes, 60000, 0) == -2, "a second access unit that does not fit is refused (-2)");
        check(dcc_tsf_queued(&tsf) == queued && tsf.stats.overflows == 1, "refusal queues nothing and is counted");
        dcc_tsf_flush(&tsf);
        check(dcc_tsf_queued(&tsf) == 0, "flush empties the queue");
        check(dcc_tsf_push_au(&tsf, au_bytes, 60000, 1) == 0, "after the flush the queue accepts again");
    }
    check(dcc_tsf_push_au(&tsf, NULL, 5, 1) == -1 && dcc_tsf_push_au(&tsf, au_bytes, 0, 1) == -1, "invalid arguments refused (-1)");

    /* the ring wraps: many rounds of push and drain keep structure and counters */
    dcc_tsf_start(&tsf, &cfg);
    dcc_tsf_next_block(&tsf, block);
    {   int ok = 1;
        unsigned round;
        for (round = 0; round < 400; ++round) {
            size_t n = 200u + (round * 997u) % 30000u;
            make_au(n, round);
            if (dcc_tsf_push_au(&tsf, au_bytes, n, (round % 10) == 0) != 0) { ok = 0; break; }
            d = drain(&tsf, 0x11);
            if (!(d.structure_ok && d.cc_ok && d.pcr_ok) || memcmp(reassembled + 19, au_bytes, n) != 0) { ok = 0; break; }
        }
        check(ok, "400 rounds through the ring (wrap-around): structure, counters, PCR, content");
        check(tsf.stats.blocks > 400 && tsf.stats.video_packets > 400, "statistics count blocks and packets");
    }

    /* tables taken over from the capture: byte for byte, continuity counters set here */
    {   struct dcc_tsf_cfg c2 = cfg;
        uint8_t pat[188], pmt[188];
        memset(pat, 0xff, 188); memset(pmt, 0xff, 188);
        pat[0] = 0x47; pat[1] = 0x40; pat[2] = 0x00; pat[3] = 0x1a; pat[4] = 0x00; pat[5] = 0x00;
        pmt[0] = 0x47; pmt[1] = 0x40; pmt[2] = 0x10; pmt[3] = 0x1b; pmt[4] = 0x00; pmt[5] = 0x02;
        memcpy(c2.pat, pat, 188); memcpy(c2.pmt, pmt, 188); c2.have_tables = 1;
        c2.psi_repeat = 3;
        check(dcc_tsf_check_cfg(&c2) == 0, "taken-over tables accepted");
        dcc_tsf_start(&tsf, &c2);
        dcc_tsf_next_block(&tsf, block);
        check(memcmp(block + 188 + 4, pat + 4, 184) == 0 && memcmp(block + 376 + 4, pmt + 4, 184) == 0 &&
              block[188 + 3] == 0x10 && block[376 + 3] == 0x10, "first block carries the taken-over packets, counters set to 0");
        dcc_tsf_next_block(&tsf, block); dcc_tsf_next_block(&tsf, block);
        dcc_tsf_next_block(&tsf, block);   /* block 4: after 3 blocks without tables the next one repeats them */
        check(pid_of(block + 188) == 0 && block[188 + 3] == 0x11 && block[376 + 3] == 0x11, "psi_repeat 3: tables again after 3 blocks, counters advanced to 1");
    }

    /* a different shape: the settings of the capture can replace the defaults */
    {   struct dcc_tsf_cfg c2 = cfg;
        c2.block_packets = 20; c2.block_ms = 25; c2.pmt_pid = 0x0100; c2.pcr_pid = 0x0101; c2.video_pid = 0x0102; c2.lead_90k = 18000;
        check(dcc_tsf_start(&tsf, &c2) == 0, "other shape: 20 packets, 25 ms, other PIDs");
        dcc_tsf_next_block(&tsf, block);
        make_au(4000, 21); dcc_tsf_push_au(&tsf, au_bytes, 4000, 1);
        d = drain(&tsf, 0x0102);
        check(d.structure_ok && d.cc_ok && d.pcr_ok, "other shape: structure, counters, PCR step of 25 ms");
        check_pes(au_bytes, 4000, 1, NULL, "other shape");
    }


    /* ---- beta.17: dropping what waits (queue full) without cutting the access unit that is in flight ---- */
    {   struct rx r;
        uint32_t dropped, queued;
        uint64_t pts_inflight, pts_dropped_first;
        dcc_tsf_start(&tsf, &cfg);
        dcc_tsf_next_block(&tsf, block);                                  /* PAT/PMT block */
        rx_init(&r);
        check(dcc_tsf_drop_waiting(&tsf) == 0 && dcc_tsf_drop_waiting(NULL) == 0, "drop_waiting on an empty queue (and on null): nothing dropped");
        make_au(5000, 31); dcc_tsf_push_au(&tsf, au_bytes, 5000, 1);       /* AU1: 28 packets */
        make_au(3000, 32); dcc_tsf_push_au(&tsf, au_bytes, 3000, 0);       /* AU2 */
        pts_inflight = tsf.last_pts;
        make_au(3000, 33); dcc_tsf_push_au(&tsf, au_bytes, 3000, 0);       /* AU3 */
        pts_dropped_first = tsf.last_pts;
        make_au(3000, 34); dcc_tsf_push_au(&tsf, au_bytes, 3000, 0);       /* AU4 */
        queued = dcc_tsf_queued(&tsf);
        dcc_tsf_next_block(&tsf, block); rx_block(&r, block, tsf.cfg.block_packets, 0x11);   /* AU1 and the first packets of AU2 left */
        check(r.pes_starts == 2u && tsf.sent_pts == pts_inflight, "AU1 left completely, AU2 is in flight (its time stamp is the one the receiver saw)");
        dropped = dcc_tsf_drop_waiting(&tsf);
        check(dropped > 0 && dcc_tsf_queued(&tsf) == queued - (tsf.cfg.block_packets - 1u) - dropped, "AU3 and AU4 are dropped, the rest of AU2 stays");
        check(tsf.last_pts == pts_inflight, "the time stamps go on from the access unit that is in flight");
        make_au(6000, 35); check(dcc_tsf_push_au(&tsf, au_bytes, 6000, 1) == 0, "a key frame is queued behind the rest of AU2");
        check(tsf.last_pts > pts_inflight && tsf.last_pts < pts_dropped_first + 90u * 20u * 13u, "its time stamp is later than AU2's and not pushed out by the dropped access units");
        rx_drain(&r, &tsf);
        check(r.pes_starts == 3u, "the receiver sees AU1, AU2 and the key frame (AU3 and AU4 never existed for it)");
        check(r.cc_errors == 0u, "continuity of the video PID: no gap over the drop");
        r.declared = -1;                                                  /* the last PES is closed by the end of the stream; the ones before were checked */
        check(r.pes_errors == 0u, "every PES packet the receiver saw is complete (AU2 was finished)");
        check(r.pts_back == 0u, "time stamps only go up");
    }
    {   struct rx r;
        uint32_t dropped;
        dcc_tsf_start(&tsf, &cfg);
        dcc_tsf_next_block(&tsf, block);
        rx_init(&r);
        make_au(5000, 41); dcc_tsf_push_au(&tsf, au_bytes, 5000, 1);
        make_au(3000, 42); dcc_tsf_push_au(&tsf, au_bytes, 3000, 0);
        make_au(3000, 43); dcc_tsf_push_au(&tsf, au_bytes, 3000, 0);
        dropped = dcc_tsf_drop_waiting(&tsf);                              /* nothing has left: the head packet starts an access unit, everything waits */
        check(dropped > 0 && dcc_tsf_queued(&tsf) == 0 && tsf.cc_video == 0u && tsf.last_pts == 0u, "nothing in flight: everything is dropped, the counter and the time stamp are back at the start");
        make_au(4000, 44); dcc_tsf_push_au(&tsf, au_bytes, 4000, 1);
        rx_drain(&r, &tsf);
        r.declared = -1;
        check(r.pes_starts == 1u && r.cc_errors == 0u && r.pes_errors == 0u, "the access unit after it starts the video PID cleanly");
    }
    {   struct rx r;                                                      /* the other way to empty the queue: flush cuts the access unit in flight, and says so */
        dcc_tsf_start(&tsf, &cfg);
        dcc_tsf_next_block(&tsf, block);
        rx_init(&r);
        make_au(5000, 51); dcc_tsf_push_au(&tsf, au_bytes, 5000, 1);
        make_au(9000, 52); dcc_tsf_push_au(&tsf, au_bytes, 9000, 0);
        make_au(9000, 53); dcc_tsf_push_au(&tsf, au_bytes, 9000, 0);
        dcc_tsf_next_block(&tsf, block); rx_block(&r, block, tsf.cfg.block_packets, 0x11);
        dcc_tsf_flush(&tsf);
        make_au(6000, 54); dcc_tsf_push_au(&tsf, au_bytes, 6000, 1);
        rx_drain(&r, &tsf);
        check(r.cc_errors == 0u, "flush: the continuity counters stay gapless (the packets that never left give theirs back)");
        check(r.pes_errors == 1u, "flush: exactly the access unit in flight ends short (that is why the gate drops with drop_waiting)");
        check(r.pts_back == 0u, "flush: time stamps still only go up");
    }
    {   /* a long random run of pushes, drains and drops: whatever the receiver is shown is a valid stream */
        struct rx r;
        unsigned x = 12345u, step, pushes = 0, drops = 0, refused = 0;
        dcc_tsf_start(&tsf, &cfg);
        dcc_tsf_next_block(&tsf, block);
        rx_init(&r);
        for (step = 0; step < 40000u; ++step) {
            unsigned action;
            x = x * 1664525u + 1013904223u;
            action = (x >> 16) % 100u;
            if (action < 45u) {                                           /* push an access unit of 50 bytes to 40 KB */
                size_t n = 50u + (size_t)((x >> 8) % 40000u);
                make_au(n, step);
                if (dcc_tsf_push_au(&tsf, au_bytes, n, (step % 25u) == 0) == -2) { ++refused; drops += dcc_tsf_drop_waiting(&tsf) ? 1u : 0u; }
                else ++pushes;
            } else if (action < 95u) {                                    /* one block leaves */
                dcc_tsf_next_block(&tsf, block);
                rx_block(&r, block, tsf.cfg.block_packets, 0x11);
            } else {                                                      /* a drop for no reason (a lost frame upstream) */
                drops += dcc_tsf_drop_waiting(&tsf) ? 1u : 0u;
            }
        }
        rx_drain(&r, &tsf);
        r.declared = -1;
        check(pushes > 1000u && drops > 100u && refused > 20u, "random run: many access units, many drops, some overflows");
        check(r.cc_errors == 0u, "random run: the continuity counters of the video PID never had a gap");
        check(r.pes_errors == 0u, "random run: every PES packet that reached the receiver was complete");
        check(r.pts_back == 0u, "random run: the time stamps only went up");
    }

    (void)first_pcr;
    if (failures) { printf("=== FAILED (%d)\n", failures); return 1; }
    puts("=== ALL OK");
    return 0;
}
