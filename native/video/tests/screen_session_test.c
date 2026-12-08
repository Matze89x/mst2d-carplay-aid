#include "dcc_screen_session.h"
#include <stdio.h>
#include <string.h>

struct decrypt_state { unsigned calls; };
static int decrypt(uint8_t *bytes, size_t length, void *opaque)
{
    struct decrypt_state *state = (struct decrypt_state *)opaque;
    size_t i;
    ++state->calls;
    for (i = 0; i < length; ++i) bytes[i] ^= 0xa5u;
    return 0;
}

static void header(struct dcc_screen_header *h, uint8_t opcode, size_t size)
{
    memset(h, 0, sizeof(*h));
    h->opcode = opcode;
    h->body_size = (uint32_t)size;
}

/* one encrypted VIDEO_FRAME / one VIDEO_CONFIG through the session (the fake cipher is an xor with 0xa5) */
static int frame_packet(struct dcc_screen_session *session, const uint8_t *plain, size_t size, uint64_t now, uint64_t pts)
{
    uint8_t enc[512];
    struct dcc_screen_header h;
    size_t i;
    memcpy(enc, plain, size);
    for (i = 0; i < size; ++i) enc[i] ^= 0xa5u;
    header(&h, DCC_SCREEN_VIDEO_FRAME, size);
    return dcc_screen_session_packet(session, &h, enc, size, now, pts);
}

static int config_packet(struct dcc_screen_session *session, const uint8_t *plain, size_t size, uint64_t now)
{
    uint8_t body[128];
    struct dcc_screen_header h;
    if (size) memcpy(body, plain, size);
    header(&h, DCC_SCREEN_VIDEO_CONFIG, size);
    return dcc_screen_session_packet(session, &h, size ? body : NULL, size, now, 0);
}

int main(void)
{
    static const uint8_t config[] = {
        1,0x42,0,0x1f,0xff,0xe1,0,4,0x67,0x42,0,0x1f,
        1,0,4,0x68,0xce,6,0xe2
    };
    static const uint8_t idr_plain[] = {0,0,0,3,0x65,0x88,0x84};
    static const uint8_t p_plain[] = {0,0,0,2,0x41,0x9a};
    struct dcc_video_slot slot;
    struct dcc_screen_session session;
    struct dcc_screen_header h;
    struct decrypt_state crypto;
    uint8_t annexb[256], body[64], readback[256];
    uint32_t sequence = 0, flags = 0;
    uint64_t pts = 0;
    size_t length = 0, i;
    memset(&crypto, 0, sizeof(crypto));
    dcc_video_slot_init(&slot);
    dcc_screen_session_init(&session, &slot, annexb, sizeof(annexb),
                            decrypt, &crypto, 2000);
    memcpy(body, p_plain, sizeof(p_plain));
    for (i = 0; i < sizeof(p_plain); ++i) body[i] ^= 0xa5u;
    header(&h, DCC_SCREEN_VIDEO_FRAME, sizeof(p_plain));
    if (dcc_screen_session_packet(&session, &h, body, sizeof(p_plain), 10, 900) != 0) return 1;
    if (crypto.calls != 1) return 2;
    memcpy(body, config, sizeof(config));
    header(&h, DCC_SCREEN_VIDEO_CONFIG, sizeof(config));
    if (dcc_screen_session_packet(&session, &h, body, sizeof(config), 20, 1800)) return 3;
    memcpy(body, p_plain, sizeof(p_plain));
    for (i = 0; i < sizeof(p_plain); ++i) body[i] ^= 0xa5u;
    header(&h, DCC_SCREEN_VIDEO_FRAME, sizeof(p_plain));
    if (dcc_screen_session_packet(&session, &h, body, sizeof(p_plain), 30, 2700) != 0) return 4;
    memcpy(body, idr_plain, sizeof(idr_plain));
    for (i = 0; i < sizeof(idr_plain); ++i) body[i] ^= 0xa5u;
    header(&h, DCC_SCREEN_VIDEO_FRAME, sizeof(idr_plain));
    if (dcc_screen_session_packet(&session, &h, body, sizeof(idr_plain), 40, 3600) != 1) return 5;
    if (dcc_video_slot_read(&slot, &sequence, readback, sizeof(readback),
                            &length, &pts, &flags) != 1) return 6;
    if (!(flags & DCC_VIDEO_FLAG_ACTIVE) || !(flags & DCC_VIDEO_FLAG_IDR) || pts != 3600) return 7;
    if (length < sizeof(idr_plain) || memcmp(readback + length - 7, "\0\0\0\1\x65\x88\x84", 7)) return 8;
    if (dcc_screen_session_poll(&session, 2040)) return 9;
    if (dcc_screen_session_poll(&session, 2041) != 1) return 10;
    if (dcc_video_slot_read(&slot, &sequence, readback, sizeof(readback),
                            &length, &pts, &flags) != 1 ||
        flags != DCC_VIDEO_FLAG_STOP || length != 0) return 11;
    if (crypto.calls != 3) return 12;
    /* ---- beta.17: continuity on this side ---- */
    {
        static const uint8_t config_changed[] = {1,0x42,0,0x1f,0xff,0xe1,0,4,0x67,0x42,0,0x20, 1,0,4,0x68,0xce,6,0xe2};
        static const uint8_t p_unreadable[] = {0,0,0,2,0x41,0x00};          /* a delta frame whose slice header cannot be read */
        static const uint8_t p_second[] = {0,0,0,2,0x41,0xe0};              /* slice_type 0 (P), first_mb 0 */
        uint8_t big[400];
        struct dcc_video_slot slot2;
        struct dcc_screen_session s2;
        uint8_t small_annexb[128];
        uint32_t seq_before, last2 = 0, flags2 = 0;
        uint64_t pts2 = 0;
        size_t len2 = 0;
        uint8_t back[128];
        struct decrypt_state crypto2;
        memset(&crypto2, 0, sizeof(crypto2));
        dcc_video_slot_init(&slot2);
        dcc_screen_session_init(&s2, &slot2, small_annexb, sizeof(small_annexb), decrypt, &crypto2, 2000);

        /* a stream: configuration, key frame, delta frames */
        if (config_packet(&s2, config, sizeof(config), 10) != 0 || s2.lifecycle.state != DCC_VIDEO_WAIT_IDR) return 20;
        if (frame_packet(&s2, idr_plain, sizeof(idr_plain), 20, 100) != 1 || s2.lifecycle.state != DCC_VIDEO_ACTIVE) return 21;
        if (frame_packet(&s2, p_plain, sizeof(p_plain), 60, 200) != 1) return 22;
        if (frame_packet(&s2, p_unreadable, sizeof(p_unreadable), 100, 300) != 1) return 23;
        if (frame_packet(&s2, p_second, sizeof(p_second), 140, 400) != 1) return 24;
        if (s2.slices[2] != 1u || s2.slices[0] != 2u || s2.slices[1] != 0u || s2.slices_unknown != 1u) return 25;   /* I, P, P and one unreadable header */
        if (s2.max_seen_frame != 6u + 0u && s2.max_seen_frame < 6u) return 26;
        if (s2.loss_events || s2.oversize_frames || s2.empty_configs || s2.same_configs) return 27;

        /* an empty VIDEO_CONFIG is valid and changes nothing (iOS 26 sends one at the start): no stop reaches the slot */
        seq_before = slot2.sequence;
        if (config_packet(&s2, NULL, 0, 150) != 0 || s2.empty_configs != 1u) return 28;
        if (slot2.sequence != seq_before || s2.lifecycle.state != DCC_VIDEO_ACTIVE) return 29;
        if (frame_packet(&s2, p_plain, sizeof(p_plain), 180, 500) != 1) return 30;      /* the stream goes on */

        /* the same configuration again (it comes with every key frame from some phones): the chain stays up, nothing is published */
        seq_before = slot2.sequence;
        if (config_packet(&s2, config, sizeof(config), 190) != 0 || s2.same_configs != 1u) return 31;
        if (slot2.sequence != seq_before || s2.lifecycle.state != DCC_VIDEO_ACTIVE || s2.loss_events) return 32;
        if (frame_packet(&s2, p_plain, sizeof(p_plain), 220, 600) != 1) return 33;

        /* a different configuration while the stream runs: the old chain is gone, a stop is published, a key frame is wanted */
        if (config_packet(&s2, config_changed, sizeof(config_changed), 230) != 0) return 34;
        if (s2.loss_events != 1u || s2.lifecycle.state != DCC_VIDEO_WAIT_IDR || s2.same_configs != 1u || !s2.key_wanted) return 35;
        {
            int r;
            while ((r = dcc_video_slot_read(&slot2, &last2, back, sizeof(back), &len2, &pts2, &flags2)) == 0) { if (last2 >= slot2.sequence) break; }
            if (r != 1 || flags2 != DCC_VIDEO_FLAG_STOP || len2 != 0) return 36;
        }
        if (frame_packet(&s2, p_plain, sizeof(p_plain), 240, 700) != 0) return 37;       /* a delta frame is refused behind the change */
        if (s2.loss_events != 1u) return 38;                                             /* still the same episode: not counted again */
        if (frame_packet(&s2, idr_plain, sizeof(idr_plain), 250, 800) != 1 || s2.lifecycle.state != DCC_VIDEO_ACTIVE || s2.key_wanted) return 49;   /* the key frame ends it */

        /* a valid access unit that does not fit the buffer is never clipped: it is dropped, counted, and the chain waits for a key frame */
        memset(big, 0x55, sizeof(big));
        big[0] = 0; big[1] = 0; big[2] = 0x01; big[3] = 0x2c;                              /* one NAL of 300 bytes */
        big[4] = 0x41; big[5] = 0x9a;
        seq_before = slot2.sequence;
        if (frame_packet(&s2, big, 304, 260, 900) != 0) return 39;
        if (s2.oversize_frames != 1u || s2.loss_events != 2u || s2.lifecycle.state != DCC_VIDEO_WAIT_IDR || !s2.key_wanted) return 40;
        if (s2.max_seen_frame < 304u) return 41;                                           /* 4 + 300 as Annex B */
        if (slot2.sequence != seq_before) return 42;                                       /* nothing of it reached the slot */
        if (frame_packet(&s2, p_plain, sizeof(p_plain), 270, 1000) != 0 || s2.loss_events != 2u) return 43;   /* delta frames behind it are refused, same episode */
        if (frame_packet(&s2, idr_plain, sizeof(idr_plain), 280, 1100) != 1 || s2.lifecycle.state != DCC_VIDEO_ACTIVE) return 44;
        if (s2.oversize_frames != 1u) return 45;
        /* a malformed access unit is something else: -1, and it is not counted as an oversize frame */
        {
            static const uint8_t broken[] = {0,0,0,9,0x41,0x9a};
            if (frame_packet(&s2, broken, sizeof(broken), 290, 1200) != -1 || s2.oversize_frames != 1u) return 46;
        }
        /* the decrypt keeps running through all of it (AES-CTR must advance for every access unit, also for dropped ones) */
        if (crypto2.calls < 10u) return 47;
        /* a pause with no frames (2 s): the stop marker goes out, the loss counter does not move on its own ... */
        if (dcc_screen_session_poll(&s2, 300 + 2001) != 1 || s2.loss_events != 2u) return 48;
        /* ... but when the phone goes on with delta frames, a key frame is wanted: once, however many delta frames come */
        if (frame_packet(&s2, p_plain, sizeof(p_plain), 2400, 1300) != 0 || s2.loss_events != 3u || !s2.key_wanted) return 50;
        if (frame_packet(&s2, p_plain, sizeof(p_plain), 2440, 1400) != 0 || frame_packet(&s2, p_second, sizeof(p_second), 2480, 1500) != 0 || s2.loss_events != 3u) return 51;
        if (frame_packet(&s2, idr_plain, sizeof(idr_plain), 2500, 1600) != 1 || s2.key_wanted || s2.loss_events != 3u) return 52;
    }
    {   /* a stream that never ran has no loss: delta frames before the first key frame are the business of the start logic of the controller */
        struct dcc_video_slot slot3;
        struct dcc_screen_session s3;
        uint8_t annexb3[256];
        struct decrypt_state crypto3;
        memset(&crypto3, 0, sizeof(crypto3));
        dcc_video_slot_init(&slot3);
        dcc_screen_session_init(&s3, &slot3, annexb3, sizeof(annexb3), decrypt, &crypto3, 2000);
        if (config_packet(&s3, config, sizeof(config), 10) != 0) return 53;
        if (frame_packet(&s3, p_plain, sizeof(p_plain), 20, 100) != 0 || frame_packet(&s3, p_plain, sizeof(p_plain), 60, 200) != 0) return 54;
        if (s3.loss_events != 0u || s3.key_wanted || s3.was_active) return 55;
        if (frame_packet(&s3, idr_plain, sizeof(idr_plain), 80, 300) != 1 || !s3.was_active || s3.loss_events != 0u) return 56;
    }
    puts("Screen protocol to Annex-B shared-slot pipeline checks passed");
    return 0;
}
