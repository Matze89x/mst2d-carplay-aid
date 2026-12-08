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
