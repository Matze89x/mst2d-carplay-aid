#ifndef DCC_DIRECTFIT_H
#define DCC_DIRECTFIT_H

#include <stddef.h>
#include <stdint.h>
#include "dcc_feed.h"
#include "dcc_sps.h"

/* beta.38: the direct way hands the phone's stream to the cluster unchanged, so its picture has to have the size of the window of the cluster in this car.
 * (The decoder way fits every picture to the window.) A stream of the other size can come on the first connection after an installation, before the cluster
 * was recognised, or with an own display file.
 *
 * Two steps, because the two facts arrive at different times: the size stands in the key units only (the phone sends one at the start and then on request),
 * the cluster is known once the factory encoder has run. The video part keeps the size of the last key unit of the connection and asks with every unit. */
#define DCC_DIRECTFIT_SCAN 4608u

/* The picture size a key unit names. au = a unit with start codes; the SPS is looked for like the carrier does (in the first DCC_DIRECTFIT_SCAN bytes, up to
 * the next start code). 1 = *width and *height are written; 0 = no SPS in the unit or it cannot be read (nothing is written). */
static inline int dcc_directfit_size(const uint8_t *au, size_t n, uint32_t *width, uint32_t *height)
{
    struct dcc_sps_info sps;
    size_t i, scan = n < DCC_DIRECTFIT_SCAN ? n : DCC_DIRECTFIT_SCAN;
    if (!au) return 0;
    for (i = 0; i + 3u < scan; ++i)
        if (au[i] == 0 && au[i + 1u] == 0 && au[i + 2u] == 1 && (au[i + 3u] & 0x1fu) == 7u) {
            size_t start = i + 3u, end = start + 1u, limit = n < start + 1u + DCC_SPS_MAX_BYTES ? n : start + 1u + DCC_SPS_MAX_BYTES;
            while (end + 2u < limit && !(au[end] == 0 && au[end + 1u] == 0 && au[end + 2u] <= 1u)) ++end;   /* the SPS ends at the next start code */
            if (end + 2u >= limit) end = limit;
            if (dcc_sps_parse(au + start, end - start, &sps) != 0) return 0;
            *width = sps.width; *height = sps.height;
            return 1;
        }
    return 0;
}

/* kind = the cluster the encoder hook recognised (1 = 12.3", 2 = 10.25"); width, height = what dcc_directfit_size gave (0 = not known).
 * 1 = the picture is the window; 0 = it has another size (the decoder is the way for this connection); -1 = cannot tell yet (nothing is changed). */
static inline int dcc_directfit_match(uint32_t kind, uint32_t width, uint32_t height)
{
    struct dcc_feed_window w;
    if ((kind != 1u && kind != 2u) || !width || !height) return -1;
    dcc_feed_window_of(kind, &w);
    return width == w.width && height == w.height ? 1 : 0;
}

/* both steps for one key unit */
static inline int dcc_directfit(const uint8_t *au, size_t n, uint32_t kind)
{
    uint32_t width = 0, height = 0;
    if (!dcc_directfit_size(au, n, &width, &height)) return -1;
    return dcc_directfit_match(kind, width, height);
}

#endif
