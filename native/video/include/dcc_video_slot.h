#ifndef DCC_VIDEO_SLOT_H
#define DCC_VIDEO_SLOT_H

#include <stddef.h>
#include <stdint.h>

#define DCC_VIDEO_SLOT_MAGIC 0x31434344u
#define DCC_VIDEO_SLOT_VERSION 2u
#define DCC_VIDEO_SLOT_CAPACITY 250000u

#define DCC_VIDEO_FLAG_ACTIVE 0x00000001u
#define DCC_VIDEO_FLAG_CONFIG 0x00000002u
#define DCC_VIDEO_FLAG_IDR 0x00000004u
#define DCC_VIDEO_FLAG_STOP 0x00000008u

/* Why the reader (the video part in the NavigationServer) wants a new key frame (version 2). A bit mask; only the diagnosis reads it. */
#define DCC_VIDEO_NEED_JUMP 1u       /* access units were lost between the phone side and the reader (the sequence skipped) */
#define DCC_VIDEO_NEED_OVERFLOW 2u   /* the pacing queue of the reader was full */
#define DCC_VIDEO_NEED_WAIT 4u       /* delta frames arrive and no key frame is in front of them (after a stop, a flush, a lost frame) */
#define DCC_VIDEO_NEED_NOKEY 8u      /* a key frame was asked for and did not come in time */

/* A seqlock-protected latest-frame slot. Dropping old phone frames is
 * intentional: the cluster should receive the newest complete access unit.
 * Dropping must never go unnoticed, though: every publish adds 2 to the sequence, so a reader that sees the sequence jump by more than 2 knows it
 * lost access units, and a delta frame behind a lost one is not passed on (a decoder that misses a reference shows smeared pictures until the
 * next key frame). The way back (version 2): the reader may ask for a key frame by raising need_events; only the reader writes these two words,
 * only the phone side reads them (its controller then sends forceKeyFrame). */
struct dcc_video_slot {
    volatile uint32_t sequence;
    uint32_t magic;
    uint32_t version;
    uint32_t flags;
    uint32_t length;
    uint32_t pts90k_low;
    uint32_t pts90k_high;
    uint8_t data[DCC_VIDEO_SLOT_CAPACITY];
    volatile uint32_t need_events;    /* counts the requests of the reader (one per episode, not per frame) */
    volatile uint32_t need_reasons;   /* DCC_VIDEO_NEED_* of all requests so far */
};

void dcc_video_slot_init(struct dcc_video_slot *slot);
int dcc_video_slot_publish(struct dcc_video_slot *slot, const uint8_t *data,
                           size_t length, uint64_t pts90k, uint32_t flags);
/* 1 = a complete frame was copied, 0 = nothing new or a publish overlapped the read (the frame is read again, newer), -1 = the slot itself is
 * wrong (magic/version, or a length that does not fit while the sequence stood still). *last_sequence is the sequence of the last frame read: the
 * caller compares it with the new one to see lost frames (2 per publish). */
int dcc_video_slot_read(const struct dcc_video_slot *slot, uint32_t *last_sequence,
                        uint8_t *data, size_t capacity, size_t *length,
                        uint64_t *pts90k, uint32_t *flags);

/* Reader side: asks the phone side for a key frame. */
void dcc_video_slot_need(struct dcc_video_slot *slot, uint32_t reason);
/* Phone side: how many times the reader asked, and why. */
uint32_t dcc_video_slot_need_events(const struct dcc_video_slot *slot);
uint32_t dcc_video_slot_need_reasons(const struct dcc_video_slot *slot);

#endif
