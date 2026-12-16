#ifndef DCC_VIDEO_GOP_H
#define DCC_VIDEO_GOP_H

#include <stddef.h>
#include <stdint.h>
#include "dcc_video_slot.h"

/* History of the access units since the last key frame (beta.25), in a RAM file of its own next to the single-frame slot (dcc_video_slot.h).
 *
 * Why: the slot holds only the NEWEST access unit. When the video part in the NavigationServer is not scheduled for one picture (measured in the
 * car: 103 times in 150 s, always exactly one publish lost) the slot sequence jumps, a delta frame behind a lost one cannot be used, the chain is cut
 * and the picture stands still until the phone has answered a forceKeyFrame with a new key frame (about one second each time; 44 % of all access units
 * waited for a key frame). With the history the part can fetch the lost units and carry on as if nothing had happened; after a cut chain it can start
 * again from the history instead of from the next key frame, as long as the key frame is young (see dcc_gop_plan_rearm).
 *
 * Layout (own, version 1): a header with a seqlock, DCC_GOP_MAX_ENTRIES entries (24 bytes each: where the unit lies in the data area, its length, its
 * flags, the slot sequence it was published with, its time stamp) and DCC_GOP_DATA_CAPACITY bytes of data. Entry 0 is always a key frame: every key
 * frame restarts the history (generation + 1, data from offset 0), so the history is the chain a decoder needs from the last key frame on.
 *   - Writer (the phone side, one thread, directly after each publish to the slot): dcc_gop_append(). Over DCC_GOP_MAX_ENTRIES units or
 *     DCC_GOP_DATA_CAPACITY bytes the history is marked BROKEN until the next key frame (nothing is overwritten: a reader never replays a chain
 *     that has a hole). A stop, a new configuration or a reset empties it (dcc_gop_reset).
 *   - Reader (the video part): dcc_gop_snapshot() copies header and entries under the seqlock (a copy of 12 KB), the pure planners below decide
 *     whether and what to replay on that copy, dcc_gop_copy() fetches the data of an entry and says torn when a restart happened meanwhile.
 *     Entries that are already in the history never change until the next restart, so appends do not disturb a reader that copies old entries.
 * Nothing here opens a file or reads a clock; the callers map the file. All numbers are 32-bit words. */

#define DCC_GOP_FILE "/dev/shmem/mst2_eu_alt111_gop"
#define DCC_GOP_OFF_FILE "/dev/shmem/mst2-eu-gop.off"    /* the file exists: no history is written and none is read (RAM only) */
#define DCC_GOP_MAGIC 0x31534948u                       /* "HIS1" */
#define DCC_GOP_VERSION 1u
#define DCC_GOP_MAX_ENTRIES 512u
#define DCC_GOP_DATA_CAPACITY (1024u * 1024u)
#define DCC_GOP_STATE_BROKEN 1u

/* how many transport packets an access unit of this length takes in the carrier (a 19-byte PES header in front, 184 payload bytes per packet) */
#define DCC_GOP_PES_HEADER 19u
#define DCC_GOP_PAYLOAD 184u
static inline uint32_t dcc_gop_packets(uint32_t length) { return (length + DCC_GOP_PES_HEADER + DCC_GOP_PAYLOAD - 1u) / DCC_GOP_PAYLOAD; }

struct dcc_gop_entry {
    uint32_t offset;     /* in data */
    uint32_t length;
    uint32_t flags;      /* DCC_VIDEO_FLAG_* of the access unit (IDR) */
    uint32_t slot_seq;   /* the sequence of the slot after this unit was published (always even; +2 per unit) */
    uint32_t pts_low, pts_high;
};

struct dcc_gop {
    volatile uint32_t seq;          /* seqlock of the header words: odd while the writer changes them */
    uint32_t magic, version;
    volatile uint32_t generation;   /* +1 at every restart (before the data area is touched) */
    volatile uint32_t count;        /* entries that are complete */
    volatile uint32_t used;         /* bytes of data in use */
    volatile uint32_t state;        /* DCC_GOP_STATE_BROKEN */
    uint32_t reserved;
    struct dcc_gop_entry entries[DCC_GOP_MAX_ENTRIES];
    uint8_t data[DCC_GOP_DATA_CAPACITY];
};

/* the reader's copy of header and entries */
struct dcc_gop_view {
    uint32_t generation, count, used, state;
    struct dcc_gop_entry entries[DCC_GOP_MAX_ENTRIES];
};

void dcc_gop_init(struct dcc_gop *g);
/* The access unit that was published to the slot with sequence slot_seq. A key frame (flags & DCC_VIDEO_FLAG_IDR) restarts the history.
 * 0 = stored; 1 = not stored and the history is BROKEN now (too many units or bytes, or the sequence is not the next one); 2 = not stored, there
 * is no key frame in front of it (nothing to keep); -1 = bad arguments or a length that cannot fit. */
int dcc_gop_append(struct dcc_gop *g, const uint8_t *au, size_t length, uint64_t pts90k, uint32_t flags, uint32_t slot_seq);
/* Empty (the stream stopped, a new configuration, a new connection). */
void dcc_gop_reset(struct dcc_gop *g);

/* 1 = copied, 0 = the writer was busy (try again), -1 = not a history of this version. */
int dcc_gop_snapshot(const struct dcc_gop *g, struct dcc_gop_view *v);
/* Copies the data of entry `index` of the view; 1 = ok, 0 = torn (a restart took place since the view was made; the view is useless), -1 = bad
 * arguments (index, capacity). *length is the length of the unit. */
int dcc_gop_copy(const struct dcc_gop *g, const struct dcc_gop_view *v, unsigned index, uint8_t *out, size_t capacity, size_t *length);

/* ---- the planners: pure decisions on a view ---- */
enum {
    DCC_GOP_OK = 0,
    DCC_GOP_E_EMPTY = 1,      /* no usable history (empty, or entry 0 is not a key frame) */
    DCC_GOP_E_BROKEN = 2,     /* the writer dropped something: the chain has a hole */
    DCC_GOP_E_SEQUENCE = 3,   /* the wanted range is not in the history, or the entries are not consecutive */
    DCC_GOP_E_BACKLOG = 4,    /* too much for the budget (packets, bytes, units, age) */
    DCC_GOP_E_KINDS = 5
};

struct dcc_gop_plan {
    unsigned first, count;    /* entries first .. first + count - 1 */
    uint32_t packets, bytes;
    uint32_t span90k;         /* time stamp distance from the first to the last entry of the plan */
    uint32_t partial;         /* the gap began before the history did (a key frame lies inside the range): the units before it are gone and not needed */
};

/* The slot sequence jumped from `from_seq - 2` to `to_seq + 2`: the units from_seq .. to_seq (even numbers, step 2) were never seen. Plans the
 * entries that fill the gap. A range that begins before entry 0 starts at entry 0 (a key frame restarts the chain; plan.partial = 1). At most
 * max_packets packets, max_bytes bytes, DCC_GOP_MAX_ENTRIES units. */
int dcc_gop_plan_gap(const struct dcc_gop_view *v, uint32_t from_seq, uint32_t to_seq, uint32_t max_packets, uint32_t max_bytes, struct dcc_gop_plan *p);
/* The chain is cut and a delta frame arrives: plans entry 0 (the key frame) .. the entry with sequence to_seq, if their time stamps span at most
 * max_span90k (the picture would run behind by that much for as long as this takeover lasts), the packets are at most max_packets and the bytes at
 * most max_bytes. */
int dcc_gop_plan_rearm(const struct dcc_gop_view *v, uint32_t to_seq, uint32_t max_packets, uint32_t max_bytes, uint32_t max_span90k, struct dcc_gop_plan *p);

/* How far behind real time the picture would run after the plan was pushed into the carrier, in ticks of 90 kHz. The carrier never lets the time stamps of
 * a session run backwards: a unit that is not newer than the last one it took gets last + 1. So the replay is squeezed up to the newest time stamp the carrier
 * has seen (last_pts, valid = 1), and only what lies beyond it keeps its distance: lag = max(0, pts of the plan's last unit - max(pts of its first unit,
 * last_pts)). With a carrier that has taken nothing (valid = 0) it is the whole span. */
static inline uint32_t dcc_gop_plan_lag(const struct dcc_gop_view *v, const struct dcc_gop_plan *p, uint64_t last_pts, int last_valid)
{
    uint64_t first, last, base;
    if (!v || !p || !p->count || p->first + p->count > v->count) return 0xffffffffu;
    first = ((uint64_t)v->entries[p->first].pts_high << 32) | v->entries[p->first].pts_low;
    last = ((uint64_t)v->entries[p->first + p->count - 1u].pts_high << 32) | v->entries[p->first + p->count - 1u].pts_low;
    base = (last_valid && last_pts + 1u > first) ? last_pts + 1u : first;
    if (last <= base) return 0u;
    return (last - base > 0xfffffffeull) ? 0xfffffffeu : (uint32_t)(last - base);
}

#endif
