#include "dcc_video_gop.h"
#include "dcc_video_slot.h"
#include <string.h>

static void barrier(void) { __sync_synchronize(); }

/* the header words change only between an odd and an even value of seq */
static void begin_change(struct dcc_gop *g)
{
    g->seq = g->seq + 1u;
    barrier();
}

static void end_change(struct dcc_gop *g)
{
    barrier();
    g->seq = g->seq + 1u;
}

void dcc_gop_init(struct dcc_gop *g)
{
    if (!g) return;
    memset(g, 0, sizeof(*g));
    g->magic = DCC_GOP_MAGIC;
    g->version = DCC_GOP_VERSION;
    barrier();
}

void dcc_gop_reset(struct dcc_gop *g)
{
    if (!g || g->magic != DCC_GOP_MAGIC || g->version != DCC_GOP_VERSION) return;
    if (!g->count && !g->used && !g->state) return;   /* nothing to do: no change for the readers either */
    begin_change(g);
    g->generation = g->generation + 1u;
    barrier();
    g->count = 0;
    g->used = 0;
    g->state = 0;
    end_change(g);
}

int dcc_gop_append(struct dcc_gop *g, const uint8_t *au, size_t length, uint64_t pts90k, uint32_t flags, uint32_t slot_seq)
{
    uint32_t n;
    int key = (flags & DCC_VIDEO_FLAG_IDR) != 0;
    struct dcc_gop_entry *e;
    if (!g || !au || !length || length > DCC_VIDEO_SLOT_CAPACITY || (slot_seq & 1u)) return -1;
    if (g->magic != DCC_GOP_MAGIC || g->version != DCC_GOP_VERSION) return -1;
    if (key) {
        /* a key frame restarts the history: the generation moves first, then the data area is reused from its start */
        begin_change(g);
        g->generation = g->generation + 1u;
        barrier();
        g->count = 0;
        g->used = 0;
        g->state = 0;
        memcpy(g->data, au, length);
        e = &g->entries[0];
        e->offset = 0; e->length = (uint32_t)length; e->flags = flags; e->slot_seq = slot_seq;
        e->pts_low = (uint32_t)pts90k; e->pts_high = (uint32_t)(pts90k >> 32);
        barrier();
        g->used = (uint32_t)length;
        g->count = 1u;
        end_change(g);
        return 0;
    }
    n = g->count;
    if (!n) return (g->state & DCC_GOP_STATE_BROKEN) ? 1 : 2;   /* no key frame in front: nothing to keep */
    if (g->state & DCC_GOP_STATE_BROKEN) return 1;
    if (n >= DCC_GOP_MAX_ENTRIES || g->used + length > DCC_GOP_DATA_CAPACITY || (int32_t)(slot_seq - g->entries[n - 1u].slot_seq) != 2) {
        begin_change(g);                     /* the chain has a hole from here on: nothing is replayed until the next key frame */
        g->state |= DCC_GOP_STATE_BROKEN;
        end_change(g);
        return 1;
    }
    /* the data and the entry first, invisible to a reader (it only looks at entries below count), then the words that publish them */
    memcpy(g->data + g->used, au, length);
    e = &g->entries[n];
    e->offset = g->used; e->length = (uint32_t)length; e->flags = flags; e->slot_seq = slot_seq;
    e->pts_low = (uint32_t)pts90k; e->pts_high = (uint32_t)(pts90k >> 32);
    barrier();
    begin_change(g);
    g->used = g->used + (uint32_t)length;
    g->count = n + 1u;
    end_change(g);
    return 0;
}

int dcc_gop_snapshot(const struct dcc_gop *g, struct dcc_gop_view *v)
{
    uint32_t before, after, count;
    if (!g || !v) return -1;
    if (g->magic != DCC_GOP_MAGIC || g->version != DCC_GOP_VERSION) return -1;
    before = g->seq;
    if (before & 1u) return 0;
    barrier();
    v->generation = g->generation;
    count = g->count;
    if (count > DCC_GOP_MAX_ENTRIES) count = 0;
    v->count = count;
    v->used = g->used;
    v->state = g->state;
    if (count) memcpy(v->entries, g->entries, count * sizeof(struct dcc_gop_entry));
    barrier();
    after = g->seq;
    if (after != before) return 0;
    return 1;
}

int dcc_gop_copy(const struct dcc_gop *g, const struct dcc_gop_view *v, unsigned index, uint8_t *out, size_t capacity, size_t *length)
{
    const struct dcc_gop_entry *e;
    if (!g || !v || !out || !length || index >= v->count) return -1;
    e = &v->entries[index];
    if (e->length > capacity || e->length > DCC_VIDEO_SLOT_CAPACITY || e->offset > DCC_GOP_DATA_CAPACITY || e->length > DCC_GOP_DATA_CAPACITY - e->offset) return -1;
    barrier();
    if (g->generation != v->generation) return 0;
    memcpy(out, g->data + e->offset, e->length);
    barrier();
    if (g->generation != v->generation) return 0;     /* a restart began while the bytes were copied */
    *length = e->length;
    return 1;
}

/* the entries must be consecutive (+2 each), entry 0 a key frame, the history not broken */
static int usable(const struct dcc_gop_view *v)
{
    uint32_t i;
    if (!v || !v->count) return DCC_GOP_E_EMPTY;
    if (!(v->entries[0].flags & DCC_VIDEO_FLAG_IDR)) return DCC_GOP_E_EMPTY;
    if (v->state & DCC_GOP_STATE_BROKEN) return DCC_GOP_E_BROKEN;
    for (i = 1; i < v->count; ++i)
        if ((int32_t)(v->entries[i].slot_seq - v->entries[i - 1u].slot_seq) != 2) return DCC_GOP_E_SEQUENCE;
    return DCC_GOP_OK;
}

static uint64_t entry_pts(const struct dcc_gop_entry *e) { return ((uint64_t)e->pts_high << 32) | e->pts_low; }

/* totals of entries first .. last; DCC_GOP_E_BACKLOG when above the budget */
static int total(const struct dcc_gop_view *v, unsigned first, unsigned last, uint32_t max_packets, uint32_t max_bytes, struct dcc_gop_plan *p)
{
    unsigned i;
    uint64_t packets = 0, bytes = 0, a, b;
    for (i = first; i <= last; ++i) {
        packets += dcc_gop_packets(v->entries[i].length);
        bytes += v->entries[i].length;
        if (packets > max_packets || bytes > max_bytes) return DCC_GOP_E_BACKLOG;
    }
    a = entry_pts(&v->entries[first]);
    b = entry_pts(&v->entries[last]);
    p->first = first;
    p->count = last - first + 1u;
    p->packets = (uint32_t)packets;
    p->bytes = (uint32_t)bytes;
    p->span90k = b > a ? (b - a > 0xffffffffull ? 0xffffffffu : (uint32_t)(b - a)) : 0u;
    return DCC_GOP_OK;
}

int dcc_gop_plan_gap(const struct dcc_gop_view *v, uint32_t from_seq, uint32_t to_seq, uint32_t max_packets, uint32_t max_bytes, struct dcc_gop_plan *p)
{
    int why;
    unsigned first = 0, last;
    uint32_t e0, eN;
    if (!p) return DCC_GOP_E_EMPTY;
    memset(p, 0, sizeof(*p));
    why = usable(v);
    if (why) return why;
    if ((from_seq & 1u) || (to_seq & 1u) || (int32_t)(to_seq - from_seq) < 0) return DCC_GOP_E_SEQUENCE;
    e0 = v->entries[0].slot_seq;
    eN = v->entries[v->count - 1u].slot_seq;
    if ((int32_t)(eN - to_seq) < 0) return DCC_GOP_E_SEQUENCE;          /* the newest wanted unit is not in the history (yet) */
    if ((int32_t)(to_seq - e0) < 0) return DCC_GOP_E_SEQUENCE;          /* all of it lies before the history began: a newer key frame has replaced it */
    if ((int32_t)(from_seq - e0) >= 0) first = (unsigned)((uint32_t)(from_seq - e0) / 2u);   /* from_seq is in the history */
    else p->partial = 1u;                                               /* it began before the history: from the key frame on */
    last = (unsigned)((uint32_t)(to_seq - e0) / 2u);
    if (first >= v->count || last >= v->count || first > last) return DCC_GOP_E_SEQUENCE;
    {   uint32_t partial = p->partial;
        why = total(v, first, last, max_packets, max_bytes, p);
        p->partial = partial;
    }
    return why;
}

int dcc_gop_plan_rearm(const struct dcc_gop_view *v, uint32_t to_seq, uint32_t max_packets, uint32_t max_bytes, uint32_t max_span90k, struct dcc_gop_plan *p)
{
    int why;
    unsigned last;
    uint32_t e0;
    if (!p) return DCC_GOP_E_EMPTY;
    memset(p, 0, sizeof(*p));
    why = usable(v);
    if (why) return why;
    if (to_seq & 1u) return DCC_GOP_E_SEQUENCE;
    e0 = v->entries[0].slot_seq;
    if ((int32_t)(to_seq - e0) < 0) return DCC_GOP_E_SEQUENCE;           /* the key frame is newer than the unit before the current one */
    last = (unsigned)((uint32_t)(to_seq - e0) / 2u);
    if (last >= v->count) return DCC_GOP_E_SEQUENCE;
    why = total(v, 0, last, max_packets, max_bytes, p);
    if (why) return why;
    if (p->span90k > max_span90k) return DCC_GOP_E_BACKLOG;
    return DCC_GOP_OK;
}
