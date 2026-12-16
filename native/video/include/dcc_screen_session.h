#ifndef DCC_SCREEN_SESSION_H
#define DCC_SCREEN_SESSION_H

#include "dcc_avc.h"
#include "dcc_screen.h"
#include "dcc_video_lifecycle.h"
#include "dcc_video_slot.h"

typedef int (*dcc_screen_decrypt_fn)(uint8_t *bytes, size_t length, void *opaque);

/* beta.25: an optional listener on what reaches the slot (the history of access units, dcc_video_gop.h): called right after a unit was published
 * (DCC_SCREEN_TAP_UNIT: au/length/pts90k/flags, slot_seq = the slot's sequence after the publish) and right after a stop marker was published
 * (DCC_SCREEN_TAP_STOP: stop, new configuration, decrypt error). It must not fail the stream: its result does not exist. */
#define DCC_SCREEN_TAP_UNIT 1
#define DCC_SCREEN_TAP_STOP 2
typedef void (*dcc_screen_tap_fn)(void *opaque, int event, const uint8_t *au, size_t length, uint64_t pts90k, uint32_t flags, uint32_t slot_seq);

struct dcc_screen_session {
    struct dcc_avc avc;
    struct dcc_video_lifecycle lifecycle;
    struct dcc_video_slot *slot;
    uint8_t *annexb;
    size_t annexb_capacity;
    dcc_screen_decrypt_fn decrypt;
    void *decrypt_opaque;
    dcc_screen_tap_fn tap;      /* optional, set by the owner after dcc_screen_session_init() */
    void *tap_opaque;
    uint64_t accepted_frames;
    uint32_t oversize_frames;   /* valid access units that did not fit the slot: dropped, the chain waits for the next key frame */
    uint32_t loss_events;       /* episodes in which a key frame became necessary on this side (oversize frame, changed configuration, delta frames that
                                 * arrive while the chain waits for a key frame after the stream had run): one per episode, not per frame */
    uint8_t was_active;         /* the stream has been up (a key frame was published) since the configuration of this session */
    uint8_t key_wanted;         /* an episode is open: a key frame was asked for through loss_events and none has been published since */
    uint32_t empty_configs;     /* VIDEO_CONFIG packets without a body: valid, the current configuration stays (iOS 26 sends them) */
    uint32_t same_configs;      /* VIDEO_CONFIG packets that repeated the current configuration: nothing restarts */
    uint32_t max_seen_frame;    /* largest access unit seen as Annex B, published or not (bytes) */
    uint32_t slices[5];         /* first slice type of every published frame: P, B, I, SP, SI */
    uint32_t slices_unknown;    /* published frames whose slice header could not be read */
    /* beta.25: the phone sends no new picture while the map does not change, only keepalive packets. The session counts them into the upper 16 bits of the slot's
     * flag word (dcc_video_slot.h): the sign of life that tells the HMI and the video part "the phone is still there, the picture simply stands". */
    uint32_t keepalive_count;   /* the counter as written last (0 = no keepalive yet, else 1..65535, then 1 again); starts from what the slot holds, so it runs on over a new session */
    uint32_t keepalive_seen;    /* keepalive packets of this session (KEEPALIVE and KEEPALIVE_BODY) */
    uint32_t keepalive_flag_writes;   /* of those, the ones whose counter reached the slot */
};

void dcc_screen_session_init(struct dcc_screen_session *session,
                             struct dcc_video_slot *slot,
                             uint8_t *annexb, size_t annexb_capacity,
                             dcc_screen_decrypt_fn decrypt,
                             void *decrypt_opaque,
                             uint32_t stale_after_ms);

/* body is mutable because VIDEO_FRAME is decrypted in place. Return values:
 * 1 = access unit published, 0 = valid control/config/drop, -1 = invalid. */
int dcc_screen_session_packet(struct dcc_screen_session *session,
                              const struct dcc_screen_header *header,
                              uint8_t *body, size_t body_size,
                              uint64_t now_ms, uint64_t pts90k);
int dcc_screen_session_poll(struct dcc_screen_session *session, uint64_t now_ms);
void dcc_screen_session_stop(struct dcc_screen_session *session);

#endif
