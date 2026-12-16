#include "dcc_video_slot.h"
#include <stdio.h>
#include <string.h>

#define CHECK(cond, text) do { if (!(cond)) { fprintf(stderr, "FAILED: %s (line %d)\n", (text), __LINE__); return 1; } } while (0)

int main(void)
{
    static struct dcc_video_slot slot;
    static const uint8_t first[] = {0,0,0,1,0x65,1,2,3};
    static const uint8_t delta[] = {0,0,0,1,0x41,9,9};
    uint8_t output[32];
    uint32_t sequence = 0, flags = 0, seq_before;
    uint64_t pts = 0;
    size_t length = 0;
    dcc_video_slot_init(&slot);
    CHECK(slot.version == 2u && DCC_VIDEO_SLOT_VERSION == 2u, "the slot is version 2 (it carries the way back)");
    sequence = 0;
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == -1, "an empty slot with sequence 2 and length 0 and no stop flag is not a frame");
    if (dcc_video_slot_publish(&slot,first,sizeof(first),0x123456789ull,
                               DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR)) return 2;
    if (dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) != 1) return 3;
    if (length != sizeof(first) || memcmp(first,output,length) || pts != 0x123456789ull) return 4;
    if ((flags & (DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR)) !=
        (DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR)) return 5;
    if (dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) != 0) return 6;
    slot.sequence |= 1u;
    if (dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) != 0) return 7;
    slot.sequence &= ~1u;
    seq_before = slot.sequence;
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),1,DCC_VIDEO_FLAG_ACTIVE) == 0 && (slot.sequence & 1u) == 0u, "a publish ends with an even sequence");
    CHECK(slot.sequence - seq_before == 2u, "each publish adds exactly 2 to the sequence (the reader counts lost frames with it)");
    /* a writer that died in the middle of a publish left an odd sequence: the next publish goes on from the next even number and ends even */
    slot.sequence |= 1u;
    seq_before = slot.sequence;
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),1,DCC_VIDEO_FLAG_ACTIVE) == 0 && (slot.sequence & 1u) == 0u && slot.sequence - seq_before == 3u, "after an odd start the publish ends even (3 above)");

    /* lost frames are visible in the sequence: three publishes between two reads add 6 */
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 1, "the delta frame is read");
    seq_before = sequence;
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),2,DCC_VIDEO_FLAG_ACTIVE) == 0, "publish 1");
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),3,DCC_VIDEO_FLAG_ACTIVE) == 0, "publish 2");
    CHECK(dcc_video_slot_publish(&slot,first,sizeof(first),4,DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR) == 0, "publish 3");
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 1 && pts == 4u, "only the newest frame is read");
    CHECK(sequence - seq_before == 6u, "the reader sees a jump of 6: two frames were lost between the reads");

    /* a stop marker has length 0 and is a valid frame; length 0 with any other flags is not */
    CHECK(dcc_video_slot_publish(&slot,NULL,0,0,DCC_VIDEO_FLAG_STOP) == 0, "the stop marker can be published");
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 1 && length == 0 && flags == DCC_VIDEO_FLAG_STOP, "the stop marker is read");
    CHECK(dcc_video_slot_publish(&slot,NULL,0,0,DCC_VIDEO_FLAG_ACTIVE) == -1, "an empty frame that is not a stop marker is refused by the writer");
    CHECK(dcc_video_slot_publish(&slot,delta,DCC_VIDEO_SLOT_CAPACITY + 1u,0,DCC_VIDEO_FLAG_ACTIVE) == -1, "a frame that does not fit is refused by the writer");

    /* the reader's verdict "the slot is wrong" counts only while the sequence stands still */
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),5,DCC_VIDEO_FLAG_ACTIVE) == 0, "publish for the capacity case");
    {
        uint32_t last = sequence;
        CHECK(dcc_video_slot_read(&slot,&last,output,3u,&length,&pts,&flags) == -1, "a frame larger than the reader buffer, sequence standing still: -1");
        CHECK(last == sequence, "the failed read does not move the sequence the caller keeps");
    }
    slot.length = 0u; slot.flags = DCC_VIDEO_FLAG_ACTIVE;   /* length 0 without the stop flag while nothing moves */
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == -1, "length 0 without the stop flag, sequence standing still: -1");
    slot.length = (uint32_t)DCC_VIDEO_SLOT_CAPACITY + 5u;
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == -1, "a length above the capacity, sequence standing still: -1");
    slot.sequence += 1u;   /* the same garbage while a publish is running (odd sequence) is not a verdict */
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 0, "the same words while the sequence is odd: not a verdict, read again");
    slot.sequence -= 1u;
    slot.magic ^= 1u;
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == -1, "a wrong magic is wrong whatever the sequence does");
    slot.magic ^= 1u;
    slot.version = 1u;
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == -1, "an old slot version is refused (no mixing of beta.16 and beta.17 sides)");
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),6,DCC_VIDEO_FLAG_ACTIVE) == -1, "and the writer refuses it as well");
    slot.version = DCC_VIDEO_SLOT_VERSION;

    /* ---- beta.25: the upper 16 bits of the flag word are a keepalive counter (the sign of life of a picture that stands still) ---- */
    dcc_video_slot_init(&slot);
    CHECK(DCC_VIDEO_FLAG_MASK == 0xffffu && DCC_VIDEO_KEEPALIVE_SHIFT == 16u && DCC_VIDEO_KEEPALIVE_MAX == 0xffffu, "the flag word: frame flags below, counter above");
    CHECK(offsetof(struct dcc_video_slot, flags) == 12u, "the flag word sits at offset 12: an aligned 32-bit word of the slot header");
    CHECK(dcc_video_slot_keepalive(&slot) == 0u, "a fresh slot has no keepalive");
    CHECK(dcc_video_keepalive_next(0u) == 1u && dcc_video_keepalive_next(1u) == 2u && dcc_video_keepalive_next(65534u) == 65535u, "the counter counts up from 1 and is never 0 after the first packet");
    CHECK(dcc_video_keepalive_next(65535u) == 1u, "65535 is followed by 1, not by 0");
    CHECK(dcc_video_keepalive_next(0x10000u) == 1u && dcc_video_keepalive_next(0x1ffffu) == 1u && dcc_video_keepalive_next(0xffff0001u) == 2u, "bits above 16 are ignored");
    {   uint32_t c = 0u, k, zero = 0u;
        for (k = 0; k < 140000u; ++k) { c = dcc_video_keepalive_next(c); if (!c || c > 65535u) ++zero; }
        CHECK(zero == 0u && c == ((140000u - 1u) % 65535u) + 1u, "140000 keepalives: never 0, never above 65535, two wraps");
    }
    /* a frame, then keepalives: the lower half and everything else stays as the frame left it */
    CHECK(dcc_video_slot_publish(&slot,first,sizeof(first),77,DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR) == 0, "a frame before the keepalives");
    seq_before = slot.sequence;
    CHECK(dcc_video_slot_set_keepalive(&slot, 5u) == 0 && dcc_video_slot_keepalive(&slot) == 5u, "5 stored and read back");
    CHECK((slot.flags & DCC_VIDEO_FLAG_MASK) == (DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR) && (slot.flags >> 16) == 5u, "lower half unchanged, upper half 5");
    CHECK(slot.sequence == seq_before && slot.length == sizeof(first) && slot.pts90k_low == 77u && memcmp(slot.data, first, sizeof(first)) == 0, "sequence, length, pts and data are not touched by a keepalive store");
    CHECK(dcc_video_slot_set_keepalive(&slot, 0x12345u) == 0 && dcc_video_slot_keepalive(&slot) == 0x2345u && (slot.flags & DCC_VIDEO_FLAG_MASK) == (DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR), "the count is masked to 16 bits, the lower half stays");
    CHECK(dcc_video_slot_set_keepalive(&slot, 65535u) == 0 && dcc_video_slot_keepalive(&slot) == 65535u, "65535 fits");
    /* the reader: the counter is not in its flags, the frame is the same frame, the sequence says nothing new happened */
    sequence = 0;
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 1 && flags == (DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR) && pts == 77u && length == sizeof(first), "read: the flags come back without the counter bits");
    CHECK(dcc_video_slot_set_keepalive(&slot, 1u) == 0 && dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 0, "a keepalive is not a new frame: the reader has nothing new");
    /* a publish keeps what it is given: with the counter bits they are in the word, without them the counter is gone (the receiver always ORs its counter in) */
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),78,DCC_VIDEO_FLAG_ACTIVE | (9u << 16)) == 0 && dcc_video_slot_keepalive(&slot) == 9u, "a publish with counter bits stores them");
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 1 && flags == DCC_VIDEO_FLAG_ACTIVE && pts == 78u, "and the reader gets the frame flags only");
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),79,DCC_VIDEO_FLAG_ACTIVE) == 0 && dcc_video_slot_keepalive(&slot) == 0u, "a publish without counter bits clears them (the receiver passes its counter with every publish)");
    /* the stop marker with counter bits is a stop marker; an empty frame with counter bits is still not */
    CHECK(dcc_video_slot_publish(&slot,NULL,0,0,DCC_VIDEO_FLAG_STOP | (123u << 16)) == 0, "a stop marker with counter bits is accepted by the writer (mask 0xFFFF)");
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 1 && length == 0 && flags == DCC_VIDEO_FLAG_STOP && dcc_video_slot_keepalive(&slot) == 123u, "read back as a plain stop marker, the counter is available separately");
    CHECK(dcc_video_slot_publish(&slot,NULL,0,0,DCC_VIDEO_FLAG_ACTIVE | (123u << 16)) == -1, "an empty ACTIVE frame with counter bits is still refused");
    CHECK(dcc_video_slot_publish(&slot,NULL,0,0,(DCC_VIDEO_FLAG_STOP | DCC_VIDEO_FLAG_ACTIVE) | (1u << 16)) == -1, "a stop marker is exactly STOP in the lower half");
    CHECK(dcc_video_slot_publish(&slot,NULL,0,0,0u | (1u << 16)) == -1, "nothing in the lower half and no data: refused");
    /* the reader's check "length 0 and not a stop marker" looks at the masked flags too */
    CHECK(dcc_video_slot_publish(&slot,delta,sizeof(delta),80,DCC_VIDEO_FLAG_ACTIVE) == 0, "a frame");
    slot.length = 0u; slot.flags = DCC_VIDEO_FLAG_ACTIVE | (7u << 16);
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == -1, "length 0, ACTIVE with counter bits, sequence standing still: -1");
    slot.flags = DCC_VIDEO_FLAG_STOP | (7u << 16);
    slot.sequence += 2u;
    CHECK(dcc_video_slot_read(&slot,&sequence,output,sizeof(output),&length,&pts,&flags) == 1 && flags == DCC_VIDEO_FLAG_STOP, "length 0, STOP with counter bits: a valid stop marker");
    /* bad slots: no store, no value */
    CHECK(dcc_video_slot_set_keepalive(NULL, 3u) == -1 && dcc_video_slot_keepalive(NULL) == 0u, "no slot: -1 and 0");
    slot.magic ^= 1u;
    CHECK(dcc_video_slot_set_keepalive(&slot, 3u) == -1 && dcc_video_slot_keepalive(&slot) == 0u, "a wrong magic: no store, no value");
    slot.magic ^= 1u;
    slot.version = 1u;
    CHECK(dcc_video_slot_set_keepalive(&slot, 3u) == -1 && dcc_video_slot_keepalive(&slot) == 0u, "an old version: no store, no value");
    slot.version = DCC_VIDEO_SLOT_VERSION;

    /* the way back: need events count the requests, the reasons are a mask, and null is harmless */
    dcc_video_slot_init(&slot);
    CHECK(dcc_video_slot_need_events(&slot) == 0u && dcc_video_slot_need_reasons(&slot) == 0u, "no request in a fresh slot");
    dcc_video_slot_need(&slot, DCC_VIDEO_NEED_JUMP);
    CHECK(dcc_video_slot_need_events(&slot) == 1u && dcc_video_slot_need_reasons(&slot) == DCC_VIDEO_NEED_JUMP, "one request, reason jump");
    dcc_video_slot_need(&slot, DCC_VIDEO_NEED_NOKEY);
    dcc_video_slot_need(&slot, DCC_VIDEO_NEED_JUMP);
    CHECK(dcc_video_slot_need_events(&slot) == 3u && dcc_video_slot_need_reasons(&slot) == (DCC_VIDEO_NEED_JUMP|DCC_VIDEO_NEED_NOKEY), "three requests, reasons are collected as a mask");
    CHECK(dcc_video_slot_publish(&slot,first,sizeof(first),1,DCC_VIDEO_FLAG_ACTIVE|DCC_VIDEO_FLAG_IDR) == 0 && dcc_video_slot_need_events(&slot) == 3u, "publishing frames leaves the request words alone");
    dcc_video_slot_need(NULL, DCC_VIDEO_NEED_WAIT);
    CHECK(dcc_video_slot_need_events(NULL) == 0u && dcc_video_slot_need_reasons(NULL) == 0u, "null slots are harmless");
    CHECK((DCC_VIDEO_NEED_JUMP|DCC_VIDEO_NEED_OVERFLOW|DCC_VIDEO_NEED_WAIT|DCC_VIDEO_NEED_NOKEY) == 15u, "the four reasons are four separate bits");
    /* the request words sit behind the frame data and are inside the struct a mapping of sizeof() covers */
    CHECK(offsetof(struct dcc_video_slot, need_events) >= offsetof(struct dcc_video_slot, data) + DCC_VIDEO_SLOT_CAPACITY, "the request words do not overlap the frame data");
    CHECK(offsetof(struct dcc_video_slot, need_reasons) + sizeof(uint32_t) <= sizeof(struct dcc_video_slot), "and lie inside the struct");
    puts("video latest-frame slot checks passed");
    return 0;
}
