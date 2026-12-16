#include "dcc_video_slot.h"
#include <string.h>

static void barrier(void) { __sync_synchronize(); }

void dcc_video_slot_init(struct dcc_video_slot *slot)
{
    if (!slot) return;
    memset(slot, 0, sizeof(*slot));
    slot->magic = DCC_VIDEO_SLOT_MAGIC;
    slot->version = DCC_VIDEO_SLOT_VERSION;
    barrier();
    slot->sequence = 2u;
}

int dcc_video_slot_publish(struct dcc_video_slot *slot, const uint8_t *data,
                           size_t length, uint64_t pts90k, uint32_t flags)
{
    uint32_t sequence;
    /* beta.25: the upper 16 bits of the flags are the keepalive counter; only the frame flags (lower half) decide whether an empty frame is a stop marker */
    if (!slot || length > DCC_VIDEO_SLOT_CAPACITY ||
        (length && !data) || (!length && (flags & DCC_VIDEO_FLAG_MASK) != DCC_VIDEO_FLAG_STOP)) return -1;
    if (slot->magic != DCC_VIDEO_SLOT_MAGIC || slot->version != DCC_VIDEO_SLOT_VERSION)
        return -1;
    sequence = slot->sequence;
    if (sequence & 1u) ++sequence;
    slot->sequence = sequence + 1u;
    barrier();
    slot->flags = flags;
    slot->length = (uint32_t)length;
    slot->pts90k_low = (uint32_t)pts90k;
    slot->pts90k_high = (uint32_t)(pts90k >> 32);
    if (length) memcpy(slot->data, data, length);
    barrier();
    slot->sequence = sequence + 2u;
    return 0;
}

int dcc_video_slot_read(const struct dcc_video_slot *slot, uint32_t *last_sequence,
                        uint8_t *data, size_t capacity, size_t *length,
                        uint64_t *pts90k, uint32_t *flags)
{
    uint32_t before, after, n, low, high, frame_flags;
    int bad;
    if (!slot || !last_sequence || !data || !length || !pts90k || !flags) return -1;
    if (slot->magic != DCC_VIDEO_SLOT_MAGIC || slot->version != DCC_VIDEO_SLOT_VERSION)
        return -1;
    before = slot->sequence;
    if ((before & 1u) || before == *last_sequence) return 0;
    barrier();
    n = slot->length;
    frame_flags = slot->flags & DCC_VIDEO_FLAG_MASK;   /* beta.25: without the keepalive counter (it may change under a read without anything being wrong) */
    low = slot->pts90k_low;
    high = slot->pts90k_high;
    /* These checks look at words a publish may be rewriting right now (length of one frame, flags of the next): a verdict is only valid when the
     * sequence did not move. Before beta.17 a torn read ended the map stream here ("slot reset") although nothing was wrong. */
    bad = (!n && frame_flags != DCC_VIDEO_FLAG_STOP) || n > DCC_VIDEO_SLOT_CAPACITY || n > capacity;
    if (!bad && n) memcpy(data, slot->data, n);
    barrier();
    after = slot->sequence;
    if (before != after || (after & 1u)) return 0;
    if (bad) return -1;
    *last_sequence = after;
    *length = n;
    *pts90k = ((uint64_t)high << 32) | low;
    *flags = frame_flags;
    return 1;
}

int dcc_video_slot_set_keepalive(struct dcc_video_slot *slot, uint32_t count)
{
    volatile uint32_t *word;
    uint32_t next;
    if (!slot || slot->magic != DCC_VIDEO_SLOT_MAGIC || slot->version != DCC_VIDEO_SLOT_VERSION) return -1;
    word = (volatile uint32_t *)&slot->flags;
    next = (*word & DCC_VIDEO_FLAG_MASK) | ((count & DCC_VIDEO_KEEPALIVE_MAX) << DCC_VIDEO_KEEPALIVE_SHIFT);
    *word = next;   /* ONE 32-bit store, aligned (the field sits at offset 12 of the slot): the lower half is rewritten with the value that was just read */
    return 0;
}

uint32_t dcc_video_slot_keepalive(const struct dcc_video_slot *slot)
{
    if (!slot || slot->magic != DCC_VIDEO_SLOT_MAGIC || slot->version != DCC_VIDEO_SLOT_VERSION) return 0u;
    return (*(const volatile uint32_t *)&slot->flags) >> DCC_VIDEO_KEEPALIVE_SHIFT;
}

void dcc_video_slot_need(struct dcc_video_slot *slot, uint32_t reason)
{
    if (!slot) return;
    slot->need_reasons |= reason;
    barrier();
    slot->need_events = slot->need_events + 1u;
}

uint32_t dcc_video_slot_need_events(const struct dcc_video_slot *slot) { return slot ? slot->need_events : 0u; }
uint32_t dcc_video_slot_need_reasons(const struct dcc_video_slot *slot) { return slot ? slot->need_reasons : 0u; }
