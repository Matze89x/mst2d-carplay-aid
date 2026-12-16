#include "dcc_screen_session.h"
#include <string.h>

/* the counter bits that go into the upper half of every flag word this session publishes (a publish must not wipe the sign of life) */
static uint32_t counter_bits(const struct dcc_screen_session *session)
{
    return (session->keepalive_count & DCC_VIDEO_KEEPALIVE_MAX) << DCC_VIDEO_KEEPALIVE_SHIFT;
}

static void publish_stop(struct dcc_screen_session *session)
{
    if (session && session->slot) {
        (void)dcc_video_slot_publish(session->slot, NULL, 0, 0,
                                     DCC_VIDEO_FLAG_STOP | counter_bits(session));
        if (session->tap) session->tap(session->tap_opaque, DCC_SCREEN_TAP_STOP, NULL, 0, 0, DCC_VIDEO_FLAG_STOP, session->slot->sequence);
    }
}

void dcc_screen_session_init(struct dcc_screen_session *session,
                             struct dcc_video_slot *slot,
                             uint8_t *annexb, size_t annexb_capacity,
                             dcc_screen_decrypt_fn decrypt,
                             void *decrypt_opaque,
                             uint32_t stale_after_ms)
{
    if (!session) return;
    memset(session, 0, sizeof(*session));
    dcc_avc_init(&session->avc);
    dcc_video_lifecycle_init(&session->lifecycle, stale_after_ms);
    session->slot = slot;
    session->annexb = annexb;
    session->annexb_capacity = annexb_capacity;
    session->decrypt = decrypt;
    session->decrypt_opaque = decrypt_opaque;
    session->keepalive_count = dcc_video_slot_keepalive(slot);   /* the counter of an earlier session goes on (0 for a fresh slot or none) */
}

/* A key frame has become necessary (continuity is gone on this side). Counted once per episode; the episode ends with the next published key frame. */
static void want_key(struct dcc_screen_session *session)
{
    if (session->key_wanted) return;
    session->key_wanted = 1;
    ++session->loss_events;
}

int dcc_screen_session_packet(struct dcc_screen_session *session,
                              const struct dcc_screen_header *header,
                              uint8_t *body, size_t body_size,
                              uint64_t now_ms, uint64_t pts90k)
{
    size_t output_size;
    int is_idr = 0;
    uint32_t flags;
    if (!session || !header || body_size != header->body_size) return -1;
    switch (header->opcode) {
    case DCC_SCREEN_VIDEO_CONFIG:
        if (!body_size) {   /* valid: keep the configuration that is in force (seen live with iOS 26 at the start of the stream) */
            ++session->empty_configs;
            return 0;
        }
        {
            struct dcc_avc next;
            dcc_avc_init(&next);
            if (!body || dcc_avc_configure(&next, body, body_size)) {
                dcc_video_lifecycle_stop(&session->lifecycle);
                publish_stop(session);
                return -1;
            }
            /* the same configuration again (a phone may send it with every key frame): nothing changes, the chain stays up */
            if (session->lifecycle.state != DCC_VIDEO_INACTIVE && dcc_avc_same_config(&session->avc, &next)) {
                ++session->same_configs;
                return 0;
            }
            if (session->lifecycle.state == DCC_VIDEO_ACTIVE) want_key(session);   /* a changed stream in flight: ask for its key frame */
            session->avc = next;
        }
        dcc_video_lifecycle_config(&session->lifecycle);
        publish_stop(session);
        return 0;
    case DCC_SCREEN_VIDEO_FRAME:
        if (!body || !body_size || !session->decrypt ||
            session->decrypt(body, body_size, session->decrypt_opaque)) {
            dcc_video_lifecycle_stop(&session->lifecycle);
            publish_stop(session);
            return -1;
        }
        /* Decrypt before checking configuration: AES-CTR is continuous for the
         * connection and must advance even when an early AU is discarded. */
        if (session->lifecycle.state == DCC_VIDEO_INACTIVE) return 0;
        output_size = dcc_avc_annexb_size(&session->avc, body, body_size, &is_idr);
        if (!output_size) return -1;
        if (output_size > session->max_seen_frame) session->max_seen_frame = (uint32_t)output_size;
        if (output_size > session->annexb_capacity || output_size > DCC_VIDEO_SLOT_CAPACITY) {
            /* a valid access unit that does not fit: never clip it. The chain is cut here, the next key frame (asked for) restarts it. */
            ++session->oversize_frames;
            if (session->was_active) want_key(session);
            dcc_video_lifecycle_lost(&session->lifecycle);
            return 0;
        }
        if (!dcc_video_lifecycle_frame(&session->lifecycle, is_idr, now_ms)) {
            /* A delta frame while the chain waits for a key frame (after a pause with no frames, a stop, a dropped frame, a new configuration):
             * it is refused. If the stream had been running, a key frame is wanted now: the phone only sends one when it is asked. */
            if (session->was_active) want_key(session);
            return 0;
        }
        output_size = dcc_avc_to_annexb(&session->avc, body, body_size,
                                        session->annexb,
                                        session->annexb_capacity, &is_idr);
        if (!output_size) return -1;
        flags = DCC_VIDEO_FLAG_ACTIVE | (is_idr ? DCC_VIDEO_FLAG_IDR : 0u);
        if (!session->slot ||
            dcc_video_slot_publish(session->slot, session->annexb, output_size,
                                   pts90k, flags | counter_bits(session))) return -1;   /* the current sign of life stays in the flag word; the listener below sees the frame's flags only */
        if (session->tap) session->tap(session->tap_opaque, DCC_SCREEN_TAP_UNIT, session->annexb, output_size, pts90k, flags, session->slot->sequence);
        ++session->accepted_frames;
        if (is_idr) { session->was_active = 1; session->key_wanted = 0; }
        {
            int slice = dcc_avc_first_slice_type(&session->avc, body, body_size);
            if (slice >= 0 && slice < 5) ++session->slices[slice];
            else ++session->slices_unknown;
        }
        return 1;
    case DCC_SCREEN_KEEPALIVE:
    case DCC_SCREEN_KEEPALIVE_BODY:
        /* beta.25: a keepalive says "the phone is here, the picture has not changed". It never changes what is published: the counter goes into the upper half of
         * the flag word (one 32-bit store), and a picture that stands still is not "stale" (the lifecycle counts the packet as a sign of life). */
        ++session->keepalive_seen;
        session->keepalive_count = dcc_video_keepalive_next(session->keepalive_count);
        if (session->slot && dcc_video_slot_set_keepalive(session->slot, session->keepalive_count) == 0) ++session->keepalive_flag_writes;
        dcc_video_lifecycle_alive(&session->lifecycle, now_ms);
        return 0;
    case DCC_SCREEN_FORCE_KEYFRAME:
    case DCC_SCREEN_IGNORE:
        return 0;
    default:
        return -1;
    }
}

int dcc_screen_session_poll(struct dcc_screen_session *session, uint64_t now_ms)
{
    if (!session) return -1;
    if (!dcc_video_lifecycle_poll(&session->lifecycle, now_ms)) return 0;
    publish_stop(session);
    return 1;
}

void dcc_screen_session_stop(struct dcc_screen_session *session)
{
    if (!session) return;
    dcc_video_lifecycle_stop(&session->lifecycle);
    publish_stop(session);
}
