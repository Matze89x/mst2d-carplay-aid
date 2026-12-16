/* The history of the access units (dcc_video_gop.h): writer, snapshot, the planners, the limits, restarts, and the tap of the screen session that feeds it. */
#include "dcc_video_gop.h"
#include "dcc_screen_session.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures, checks;
#define CHECK(cond, text) do { ++checks; if (!(cond)) { ++failures; printf("FAIL: %s\n", text); } } while (0)

static struct dcc_gop *g;
static struct dcc_gop_view *view;
static uint8_t au_buf[DCC_VIDEO_SLOT_CAPACITY];
static uint32_t seq;   /* the slot sequence of the last unit that was appended */

static size_t fill(uint8_t *b, size_t n, uint32_t tag)
{
    size_t i;
    for (i = 0; i < n; ++i) b[i] = (uint8_t)(tag * 31u + i);
    return n;
}
static int put(size_t n, int key, uint64_t pts)
{
    seq += 2u;
    fill(au_buf, n, seq);
    return dcc_gop_append(g, au_buf, n, pts, DCC_VIDEO_FLAG_ACTIVE | (key ? DCC_VIDEO_FLAG_IDR : 0u), seq);
}

static int xor_decrypt(uint8_t *bytes, size_t length, void *opaque)
{
    size_t i;
    (void)opaque;
    for (i = 0; i < length; ++i) bytes[i] ^= 0xa5u;
    return 0;
}
static void hist_tap(void *opaque, int event, const uint8_t *au, size_t length, uint64_t pts90k, uint32_t flags, uint32_t slot_seq)
{
    struct dcc_gop *hist = (struct dcc_gop *)opaque;
    if (event == DCC_SCREEN_TAP_STOP) dcc_gop_reset(hist);
    else if (event == DCC_SCREEN_TAP_UNIT) (void)dcc_gop_append(hist, au, length, pts90k, flags, slot_seq);
}
static int send_frame(struct dcc_screen_session *session, const uint8_t *plain, size_t size, uint64_t now, uint64_t pts)
{
    uint8_t enc[64];
    struct dcc_screen_header h;
    size_t i;
    memcpy(enc, plain, size);
    for (i = 0; i < size; ++i) enc[i] ^= 0xa5u;
    memset(&h, 0, sizeof(h));
    h.opcode = DCC_SCREEN_VIDEO_FRAME;
    h.body_size = (uint32_t)size;
    return dcc_screen_session_packet(session, &h, enc, size, now, pts);
}

int main(void)
{
    struct dcc_gop_plan p;
    unsigned i;
    uint8_t out[DCC_VIDEO_SLOT_CAPACITY];
    size_t len;
    uint32_t gen0;
    g = calloc(1, sizeof(*g));
    view = calloc(1, sizeof(*view));
    if (!g || !view) return 2;
    CHECK(sizeof(struct dcc_gop_entry) == 24u, "an entry is 24 bytes");
    CHECK(sizeof(struct dcc_gop) == 32u + 512u * 24u + 1024u * 1024u, "header 32 + 512 entries + 1 MiB of data");
    dcc_gop_init(g);
    CHECK(dcc_gop_snapshot(g, view) == 1 && view->count == 0, "an empty history snapshots as empty");
    CHECK(dcc_gop_plan_gap(view, 2, 4, 100, 100000, &p) == DCC_GOP_E_EMPTY && dcc_gop_plan_rearm(view, 2, 100, 100000, 90000, &p) == DCC_GOP_E_EMPTY, "nothing to plan on an empty history");

    /* a delta frame with no key frame in front is not kept */
    seq = 100;
    CHECK(put(1000, 0, 5000) == 2, "a delta frame with no key frame in front: not stored (2)");
    /* the chain: key frame, then deltas */
    seq = 200;
    CHECK(put(5000, 1, 9000) == 0, "the key frame is stored");
    gen0 = g->generation;
    for (i = 1; i <= 10; ++i) CHECK(put(1000u + i, 0, 9000u + i * 4500u) == 0, "a delta frame is stored");
    CHECK(dcc_gop_snapshot(g, view) == 1 && view->count == 11u && view->generation == gen0 && !view->state, "11 units in the history");
    CHECK(view->entries[0].slot_seq == 202u && view->entries[10].slot_seq == 222u && (view->entries[0].flags & DCC_VIDEO_FLAG_IDR), "entry 0 is the key frame, the sequence runs in steps of 2");
    CHECK(dcc_gop_copy(g, view, 3, out, sizeof(out), &len) == 1 && len == 1003u, "the data of an entry");
    {   uint8_t want[2000];
        fill(want, 1003, view->entries[3].slot_seq);
        CHECK(memcmp(out, want, 1003) == 0, "... is exactly what was published");
    }
    CHECK(dcc_gop_copy(g, view, 11, out, sizeof(out), &len) == -1 && dcc_gop_copy(g, view, 0, out, 100, &len) == -1, "a bad index or a buffer that is too small");

    /* the gap planner */
    CHECK(dcc_gop_plan_gap(view, 208, 208, 100, 100000, &p) == DCC_GOP_OK && p.first == 3u && p.count == 1u && p.packets == dcc_gop_packets(1003) && !p.partial, "one lost unit in the middle");
    CHECK(dcc_gop_plan_gap(view, 206, 212, 100, 100000, &p) == DCC_GOP_OK && p.first == 2u && p.count == 4u && p.span90k == 3u * 4500u, "four lost units, the span of their time stamps");
    CHECK(dcc_gop_plan_gap(view, 214, 224, 100, 100000, &p) == DCC_GOP_E_SEQUENCE, "the newest wanted unit is not in the history yet");
    CHECK(dcc_gop_plan_gap(view, 100, 150, 100, 100000, &p) == DCC_GOP_E_SEQUENCE, "all of it lies before the history began");
    CHECK(dcc_gop_plan_gap(view, 196, 204, 100, 100000, &p) == DCC_GOP_OK && p.first == 0u && p.count == 2u && p.partial == 1u, "a gap that begins before the key frame starts at the key frame");
    CHECK(dcc_gop_plan_gap(view, 207, 208, 100, 100000, &p) == DCC_GOP_E_SEQUENCE && dcc_gop_plan_gap(view, 210, 208, 100, 100000, &p) == DCC_GOP_E_SEQUENCE, "an odd or backwards range");
    CHECK(dcc_gop_plan_gap(view, 202, 222, 10, 100000, &p) == DCC_GOP_E_BACKLOG && dcc_gop_plan_gap(view, 202, 222, 1000, 5000, &p) == DCC_GOP_E_BACKLOG, "over the packet budget, over the byte budget");
    CHECK(dcc_gop_plan_gap(view, 202, 222, 1000, 100000, &p) == DCC_GOP_OK && p.count == 11u, "the whole history");

    /* the re-arm planner */
    CHECK(dcc_gop_plan_rearm(view, 206, 1000, 100000, 90000, &p) == DCC_GOP_OK && p.first == 0u && p.count == 3u && p.span90k == 2u * 4500u, "key frame + two deltas");
    CHECK(dcc_gop_plan_rearm(view, 222, 1000, 100000, 3u * 4500u, &p) == DCC_GOP_E_BACKLOG, "too old a key frame (the picture would run behind)");
    CHECK(dcc_gop_plan_rearm(view, 222, 1000, 100000, 10u * 4500u, &p) == DCC_GOP_OK && p.count == 11u, "exactly at the limit");
    CHECK(dcc_gop_plan_rearm(view, 200, 1000, 100000, 90000, &p) == DCC_GOP_E_SEQUENCE && dcc_gop_plan_rearm(view, 300, 1000, 100000, 90000, &p) == DCC_GOP_E_SEQUENCE, "the key frame is newer than the wanted end / the end is not there");
    CHECK(dcc_gop_plan_rearm(view, 204, 3, 100000, 90000, &p) == DCC_GOP_E_BACKLOG, "packet budget");

    /* the lag: the time stamps are squeezed up to the newest one the carrier has seen */
    dcc_gop_plan_rearm(view, 222, 1000, 100000, 0xffffffffu, &p);   /* 11 units, 4500 ticks apart, first at 9000, last at 54000 */
    CHECK(dcc_gop_plan_lag(view, &p, 0, 0) == 45000u, "a carrier that has taken nothing: the whole span");
    CHECK(dcc_gop_plan_lag(view, &p, 9000, 1) == 44999u && dcc_gop_plan_lag(view, &p, 30000, 1) == 23999u, "a newer last time stamp squeezes the first units up to it");
    CHECK(dcc_gop_plan_lag(view, &p, 54000, 1) == 0u && dcc_gop_plan_lag(view, &p, 900000, 1) == 0u, "the carrier is already beyond the last unit: no lag at all");
    CHECK(dcc_gop_plan_lag(view, &p, 100, 1) == 45000u - 0u && dcc_gop_plan_lag(NULL, &p, 0, 0) == 0xffffffffu, "an older last time stamp changes nothing; NULL is refused");

    /* a new key frame restarts the history; a view made before it is torn */
    CHECK(put(6000, 1, 99000) == 0, "a new key frame");
    CHECK(g->generation == gen0 + 1u && g->count == 1u && g->used == 6000u, "the history restarted: generation + 1, one unit");
    CHECK(dcc_gop_copy(g, view, 3, out, sizeof(out), &len) == 0, "a copy from the old view is refused as torn");
    CHECK(dcc_gop_snapshot(g, view) == 1 && view->count == 1u && view->entries[0].offset == 0u && view->entries[0].slot_seq == seq, "a new snapshot sees only the new chain");

    /* a hole in the sequence: the history is broken until the next key frame */
    seq += 2u;   /* a unit that was never appended */
    CHECK(put(1000, 0, 100000) == 1 && (g->state & DCC_GOP_STATE_BROKEN), "a delta with a missing predecessor: broken (1)");
    CHECK(put(1000, 0, 100001) == 1, "and nothing more is stored");
    dcc_gop_snapshot(g, view);
    CHECK(dcc_gop_plan_gap(view, seq, seq, 100, 100000, &p) == DCC_GOP_E_BROKEN && dcc_gop_plan_rearm(view, seq, 100, 100000, 90000, &p) == DCC_GOP_E_BROKEN, "a broken history is never replayed");
    CHECK(put(6000, 1, 120000) == 0 && !g->state, "the next key frame repairs it");

    /* too many units */
    for (i = 1; i < DCC_GOP_MAX_ENTRIES; ++i) if (put(10, 0, 130000u + i) != 0) break;
    CHECK(i == DCC_GOP_MAX_ENTRIES && g->count == DCC_GOP_MAX_ENTRIES, "512 units fit");
    CHECK(put(10, 0, 999999) == 1 && (g->state & DCC_GOP_STATE_BROKEN) && g->count == DCC_GOP_MAX_ENTRIES, "the 513th: broken, nothing overwritten");

    /* too many bytes */
    CHECK(put(100000, 1, 200000) == 0, "key frame");
    for (i = 0; i < 9; ++i) CHECK(put(100000, 0, 200001u + i) == 0, "100000 bytes stored");
    CHECK(g->used == 1000000u, "a million bytes");
    CHECK(put(100000, 0, 300000) == 1 && (g->state & DCC_GOP_STATE_BROKEN), "over 1 MiB: broken");

    /* reset (stop, new configuration) */
    CHECK(put(6000, 1, 400000) == 0, "key frame again");
    gen0 = g->generation;
    dcc_gop_reset(g);
    CHECK(g->count == 0 && g->used == 0 && g->generation == gen0 + 1u && !g->state, "reset: empty, generation + 1");
    dcc_gop_reset(g);
    CHECK(g->generation == gen0 + 1u, "reset of an empty history changes nothing (readers are not disturbed)");
    CHECK(put(1000, 0, 500000) == 2, "after a reset a delta frame is not stored");

    /* arguments, magic */
    CHECK(dcc_gop_append(NULL, au_buf, 10, 0, 0, 2) == -1 && dcc_gop_append(g, NULL, 10, 0, 0, 2) == -1 && dcc_gop_append(g, au_buf, 0, 0, 0, 2) == -1 && dcc_gop_append(g, au_buf, 10, 0, 0, 3) == -1, "bad arguments (an odd sequence too)");
    CHECK(dcc_gop_append(g, au_buf, DCC_VIDEO_SLOT_CAPACITY + 1u, 0, DCC_VIDEO_FLAG_IDR, 2) == -1, "bigger than a slot unit");
    g->magic = 0;
    CHECK(dcc_gop_snapshot(g, view) == -1 && dcc_gop_append(g, au_buf, 10, 0, DCC_VIDEO_FLAG_IDR, 2) == -1, "no magic: not a history");
    g->magic = DCC_GOP_MAGIC;
    g->seq |= 1u;
    CHECK(dcc_gop_snapshot(g, view) == 0, "the writer is busy: try again");
    g->seq += 1u;
    CHECK(dcc_gop_snapshot(NULL, view) == -1 && dcc_gop_snapshot(g, NULL) == -1, "NULL");

    /* the sequence wraps: the planners compare with signed differences */
    dcc_gop_init(g);
    seq = 0xfffffff8u;
    put(2000, 1, 1000); put(1000, 0, 2000); put(1000, 0, 3000); put(1000, 0, 4000); put(1000, 0, 5000);
    dcc_gop_snapshot(g, view);
    CHECK(view->count == 5u && view->entries[3].slot_seq == 0x00000000u && view->entries[4].slot_seq == 2u, "the slot sequence wraps inside the history");
    CHECK(dcc_gop_plan_gap(view, 0xfffffffeu, 2u, 100, 100000, &p) == DCC_GOP_OK && p.first == 2u && p.count == 3u, "a gap across the wrap");
    CHECK(dcc_gop_plan_rearm(view, 0u, 100, 100000, 90000, &p) == DCC_GOP_OK && p.count == 4u, "a re-arm across the wrap");

    /* ---- the tap of the screen session: what is published to the slot also reaches the history, with the slot's own sequence ---- */
    {   static const uint8_t config[] = { 1,0x42,0,0x1f,0xff,0xe1,0,4,0x67,0x42,0,0x1f, 1,0,4,0x68,0xce,6,0xe2 };
        static const uint8_t config_changed[] = { 1,0x42,0,0x1f,0xff,0xe1,0,4,0x67,0x42,0,0x20, 1,0,4,0x68,0xce,6,0xe2 };
        static const uint8_t idr_plain[] = { 0,0,0,3,0x65,0x88,0x84 };
        static const uint8_t p_plain[] = { 0,0,0,2,0x41,0x9a };
        struct dcc_screen_session ss;
        struct dcc_video_slot *slot = calloc(1, sizeof(*slot));
        struct dcc_gop *hist = calloc(1, sizeof(*hist));
        static uint8_t annexb[256];
        struct tapped { unsigned units, stops; } tap = { 0, 0 };
        uint8_t enc[64], back[256];
        struct dcc_screen_header h;
        uint32_t last = 0, flags = 0;
        uint64_t pts = 0;
        int r;
        unsigned k;
        if (!slot || !hist) return 2;
        dcc_video_slot_init(slot);
        dcc_gop_init(hist);
        dcc_screen_session_init(&ss, slot, annexb, sizeof(annexb), xor_decrypt, NULL, 2000);
        ss.tap = hist_tap;
        ss.tap_opaque = hist;
        (void)tap;
        memcpy(enc, config, sizeof(config));
        memset(&h, 0, sizeof(h)); h.opcode = DCC_SCREEN_VIDEO_CONFIG; h.body_size = sizeof(config);
        CHECK(dcc_screen_session_packet(&ss, &h, enc, sizeof(config), 10, 0) == 0, "configuration accepted");
        CHECK(hist->count == 0u, "a configuration with nothing before it: the history stays empty");
        CHECK(send_frame(&ss, idr_plain, sizeof(idr_plain), 20, 9000) == 1 && hist->count == 1u && hist->entries[0].slot_seq == slot->sequence && (hist->entries[0].flags & DCC_VIDEO_FLAG_IDR), "key frame: in the slot and in the history with the slot's sequence");
        for (k = 0; k < 5; ++k) CHECK(send_frame(&ss, p_plain, sizeof(p_plain), 60u + k * 40u, 13500u + k * 4500u) == 1, "delta frame published");
        CHECK(hist->count == 6u && hist->entries[5].slot_seq == slot->sequence && hist->entries[5].slot_seq - hist->entries[0].slot_seq == 10u, "six units, the sequence of the last one is the slot's");
        CHECK(hist->entries[5].length == hist->entries[1].length && memcmp(hist->data + hist->entries[5].offset, annexb, hist->entries[5].length) == 0, "the bytes in the history are the bytes of the slot");
        {   size_t rl = 0;
            r = dcc_video_slot_read(slot, &last, back, sizeof(back), &rl, &pts, &flags);
            CHECK(r == 1 && rl == hist->entries[5].length && pts == hist->entries[5].pts_low, "the newest unit of the slot is the newest of the history");
        }
        /* a new configuration while the stream runs: the stop marker goes out and the history is emptied */
        memcpy(enc, config_changed, sizeof(config_changed));
        h.body_size = sizeof(config_changed);
        CHECK(dcc_screen_session_packet(&ss, &h, enc, sizeof(config_changed), 400, 0) == 0, "a changed configuration");
        CHECK(hist->count == 0u && hist->used == 0u, "the stop marker emptied the history");
        CHECK(send_frame(&ss, p_plain, sizeof(p_plain), 440, 40000) == 0 && hist->count == 0u, "a delta frame behind the change is refused and not kept");
        CHECK(send_frame(&ss, idr_plain, sizeof(idr_plain), 480, 45000) == 1 && hist->count == 1u, "the next key frame starts a history again");
        /* a poll that ends a stale session publishes a stop as well */
        CHECK(dcc_screen_session_poll(&ss, 480 + 2001) == 1 && hist->count == 0u, "a stale session: stop marker, empty history");
        /* no tap: nothing breaks */
        ss.tap = NULL;
        CHECK(dcc_screen_session_packet(&ss, &h, enc, sizeof(config_changed), 3000, 0) == 0, "no tap set: the session works as before");
        free(slot); free(hist);
    }

    free(g); free(view);
    printf("gop: %d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
