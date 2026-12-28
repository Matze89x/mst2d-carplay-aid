#ifndef DCC_FEED_H
#define DCC_FEED_H

#include <stdint.h>
#include "dcc_nv12.h"

/* Decisions for putting the phone picture into the factory encoder's input buffer. Everything here is plain arithmetic so it can be tested on a
 * computer; the radio side only supplies the numbers. The rule that matters for the picture: whenever anything is doubtful, the factory map stays. */
#define DCC_FEED_MAX_AGE_MS 3000u      /* a phone picture older than this is not shown (the map of the factory stands instead) */
#define DCC_FEED_WIDTH 800u            /* the window of the 12.3" cluster (AID 1); the start value until the encoder buffer has been seen */
#define DCC_FEED_HEIGHT 480u
#define DCC_FEED_MAX_WIDTH 1010u       /* the widest window of the two clusters */
#define DCC_FEED_MAX_PIC 576000u       /* bytes of the larger window picture without padding: 800 x 480 x 1.5 (1010 x 376 x 1.5 = 569640) */

/* Both clusters in one package (beta.36). The factory encoder of the radio is set up for the cluster the car is coded for, and the size of its input
 * buffer tells which one it is. Only the two sizes measured in cars are accepted; with any other size nothing is written and the factory map stays.
 *   kind 1: 12.3" cluster (AID 1)   576000 bytes = 800 x 480 x 1.5, rows of 800 bytes
 *   kind 2: 10.25" cluster (AID 2)  577536 bytes = 1024 x 376 x 1.5, rows of 1024 bytes, 1010 of them visible */
struct dcc_feed_window { uint32_t kind, width, height, stride; };

/* The window for a kind; anything but 2 gives the 12.3" window. */
static inline void dcc_feed_window_of(uint32_t kind, struct dcc_feed_window *w)
{
    if (kind == 2u) { w->kind = 2u; w->width = 1010u; w->height = 376u; w->stride = 1024u; }
    else { w->kind = 1u; w->width = 800u; w->height = 480u; w->stride = 800u; }
}

/* 1 = the buffer size is one of the two known ones and *w is filled; 0 = unknown size. */
static inline int dcc_feed_window(uint32_t bytes, struct dcc_feed_window *w)
{
    if (bytes == 576000u) { dcc_feed_window_of(1u, w); return 1; }
    if (bytes == 577536u) { dcc_feed_window_of(2u, w); return 1; }
    return 0;
}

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
    {
        struct dcc_feed_window w;
        *stride = dcc_feed_window(bytes, &w) ? w.stride : 0u;
    }
    return *stride ? DCC_FEED_PUT : DCC_FEED_PASS_GEOMETRY;
}

#endif
