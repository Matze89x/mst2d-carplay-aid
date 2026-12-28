#ifndef DCC_FEED_H
#define DCC_FEED_H

#include <stdint.h>
#include "dcc_nv12.h"

/* Decisions for putting the phone picture into the factory encoder's input buffer. Everything here is plain arithmetic so it can be tested on a
 * computer; the radio side only supplies the numbers. The rule that matters for the picture: whenever anything is doubtful, the factory map stays. */
#define DCC_FEED_MAX_AGE_MS 3000u      /* a phone picture older than this is not shown (the map of the factory stands instead) */
#define DCC_FEED_WIDTH 800u            /* the factory map window the 12.3" cluster (AID 1) is coded for (576000 bytes = 800 x 480 x 1.5); the 10.25" cluster (AID 2) has 1010 x 376 in rows of 1024 */
#define DCC_FEED_HEIGHT 480u

enum dcc_feed_verdict { DCC_FEED_PASS_OFF = 0, DCC_FEED_PASS_NO_PICTURE, DCC_FEED_PASS_OLD, DCC_FEED_PASS_GEOMETRY, DCC_FEED_PUT };

/* The input buffer of the encoder holds `bytes` bytes as NV12 with a padded row length. Returns the row length or 0 when the size does not fit the
 * window (then nothing is written). */
static inline uint32_t dcc_feed_stride(uint32_t bytes, uint32_t rows)
{
    uint32_t stride;
    if (!rows || (rows & 1u)) return 0;
    if (bytes % (rows / 2u * 3u)) return 0;
    stride = bytes / (rows / 2u * 3u);
    return (stride >= DCC_FEED_WIDTH && stride <= 4096u && !(stride & 1u)) ? stride : 0;
}

static inline enum dcc_feed_verdict dcc_feed_decide(int on, int have_picture, uint32_t picture_ms, uint32_t now_ms, uint32_t bytes, uint32_t *stride)
{
    if (!on) return DCC_FEED_PASS_OFF;
    if (!have_picture) return DCC_FEED_PASS_NO_PICTURE;
    if ((uint32_t)(now_ms - picture_ms) > DCC_FEED_MAX_AGE_MS) return DCC_FEED_PASS_OLD;
    *stride = dcc_feed_stride(bytes, DCC_FEED_HEIGHT);
    return *stride ? DCC_FEED_PUT : DCC_FEED_PASS_GEOMETRY;
}

#endif
