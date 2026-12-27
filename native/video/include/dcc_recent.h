#ifndef DCC_RECENT_H
#define DCC_RECENT_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* The last few access units of the phone (AID2 build), next to the single latest-frame slot. The slot loses a unit whenever two arrive between two looks of
 * the video part (measured in the car: one loss every three seconds, each one costs a new key frame). The part fetches the missing units here instead.
 * One writer (the receiver thread of the phone side, right after the publish to the slot), any number of readers. A unit is valid while its seq word is the
 * wanted slot sequence both before and after the copy. Units that are too large are not kept. */
#define DCC_RECENT_FILE "/dev/shmem/mst2_eu_alt111_recent"
#define DCC_RECENT_MAGIC 0x31434552u
#define DCC_RECENT_VERSION 1u
#define DCC_RECENT_UNITS 8u
#define DCC_RECENT_CAPACITY (128u * 1024u)

struct dcc_recent_unit {
    volatile uint32_t seq;           /* the slot sequence of this unit; 0 = empty, 1 = being written */
    uint32_t length, flags, reserved;
    uint8_t data[DCC_RECENT_CAPACITY];
};
struct dcc_recent {
    volatile uint32_t magic;
    uint32_t version, reserved[2];
    struct dcc_recent_unit unit[DCC_RECENT_UNITS];
};

static inline void dcc_recent_init(struct dcc_recent *r)
{
    unsigned i;
    r->magic = 0;
    for (i = 0; i < DCC_RECENT_UNITS; ++i) r->unit[i].seq = 0;
    r->version = DCC_RECENT_VERSION;
    __sync_synchronize();
    r->magic = DCC_RECENT_MAGIC;
}

static inline void dcc_recent_put(struct dcc_recent *r, const uint8_t *au, size_t length, uint32_t flags, uint32_t seq)
{
    struct dcc_recent_unit *u = &r->unit[(seq / 2u) % DCC_RECENT_UNITS];
    u->seq = 1u;
    __sync_synchronize();
    if (!au || !length || length > DCC_RECENT_CAPACITY) return;
    u->length = (uint32_t)length;
    u->flags = flags;
    memcpy(u->data, au, length);
    __sync_synchronize();
    u->seq = seq;
}

/* 1 = copied, 0 = not (any more) there. */
static inline int dcc_recent_get(const struct dcc_recent *r, uint32_t seq, uint8_t *out, size_t capacity, size_t *length, uint32_t *flags)
{
    const struct dcc_recent_unit *u = &r->unit[(seq / 2u) % DCC_RECENT_UNITS];
    uint32_t n, f;
    if (r->magic != DCC_RECENT_MAGIC || r->version != DCC_RECENT_VERSION || seq < 2u || u->seq != seq) return 0;
    __sync_synchronize();
    n = u->length; f = u->flags;
    if (!n || n > DCC_RECENT_CAPACITY || n > capacity) return 0;
    memcpy(out, u->data, n);
    __sync_synchronize();
    if (u->seq != seq) return 0;
    *length = n; *flags = f;
    return 1;
}

#endif
