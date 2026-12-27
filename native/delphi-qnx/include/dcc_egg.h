#ifndef DCC_EGG_H
#define DCC_EGG_H

#include <stddef.h>
#include <stdint.h>

/* AID2 build: the hidden page of the menu on the cluster. While the page is open the menu puts a short film into RAM (H.264 units, tools/make-egg.py) and then the empty mark
 * DCC_EGG_MARK; as long as the mark is there and the phone's map runs in the cluster, the video part shows the film again and again in place of the map (src/video_gate.c).
 * The file comes from another process, so nothing in it is believed: every length is checked against the size before a unit is used.
 * Format: "EGG1", number of units (2 bytes, low byte first), milliseconds per unit (2), per unit its length (4, bit 31 = key unit), then the units; the first one is a key unit. */

#define DCC_EGG_MARK "/dev/shmem/mst2-eu-egg"
#define DCC_EGG_FILE "/dev/shmem/mst2-eu-egg.h264"
#define DCC_EGG_MAX 131072u          /* the whole file */
#define DCC_EGG_UNITS 99u
#define DCC_EGG_LOOK_MS 250u
#define DCC_EGG_MOST_MS 70000u       /* a mark that nobody removes (the menu ended early) does not keep the map away for longer */

struct dcc_egg {
    uint8_t data[DCC_EGG_MAX];
    uint32_t begin[DCC_EGG_UNITS + 1u];
    uint8_t key[DCC_EGG_UNITS];
    unsigned count, ms;
};

static inline uint32_t dcc_egg_le(const uint8_t *p, unsigned bytes)
{
    uint32_t v = 0;
    while (bytes--) v = (v << 8) | p[bytes];
    return v;
}

/* data[] holds size bytes: 1 = a whole film, the table is filled; 0 = not one (count is 0 then) */
static inline int dcc_egg_open(struct dcc_egg *e, size_t size)
{
    uint32_t at;
    unsigned i, count, ms;
    e->count = 0;
    if (size < 8u || size > DCC_EGG_MAX || e->data[0] != 'E' || e->data[1] != 'G' || e->data[2] != 'G' || e->data[3] != '1') return 0;
    count = dcc_egg_le(e->data + 4, 2);
    ms = dcc_egg_le(e->data + 6, 2);
    if (count < 1u || count > DCC_EGG_UNITS || ms < 20u || ms > 1000u) return 0;
    at = 8u + 4u * count;
    if (at > size) return 0;
    for (i = 0; i < count; ++i) {
        uint32_t word = dcc_egg_le(e->data + 8u + 4u * i, 4), length = word & 0x7fffffffu;
        if (length < 5u || length > (uint32_t)size - at) return 0;
        if (e->data[at] || e->data[at + 1u] || e->data[at + 2u] || e->data[at + 3u] != 1u) return 0;      /* every unit begins with a start code */
        e->begin[i] = at;
        e->key[i] = (uint8_t)(word >> 31);
        at += length;
    }
    if (at != size || !e->key[0]) return 0;
    e->begin[count] = at;
    e->count = count;
    e->ms = ms;
    return 1;
}

#endif
