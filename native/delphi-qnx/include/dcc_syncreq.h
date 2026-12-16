#ifndef DCC_SYNCREQ_H
#define DCC_SYNCREQ_H

#include <stdint.h>

/* The sync request of the HMI (beta.25). The HMI part (KombiStreamRecovery) writes a small RAM file when the cluster picture has to be started afresh (after
 * the display-rate cycle of its recovery): "<n>\n", n = 1, 2, 3 ... written atomically (temporary file + rename). The video part in the NavigationServer looks at
 * the file every DCC_SYNC_POLL_MS while a picture runs (every DCC_SYNC_IDLE_MS otherwise) with the real, not the hooked, open/read/close and answers a request
 * by asking the phone side for a key frame (the same way as after a lost picture, but as a diagnostic reason of its own: DCC_VIDEO_NEED_SYNC), at most once
 * per DCC_SYNC_MIN_MS.
 *   - File format: up to DCC_SYNC_MAX_BYTES bytes are read, trailing blanks, tabs and line ends are cut off, what is left must be decimal digits; the value
 *     0 is not a request. A file that is missing or not a number is "bad" (counted, no request).
 *   - A request is: the first number that is read at all, and every later number that differs from the one before. (A rewrite with the same number is not seen:
 *     the HMI counts up from 1 for each of its runs, so the first request of a new run can repeat the old value; that is a limit of the file format.)
 *   - Requests that come faster than DCC_SYNC_MIN_MS are kept and answered when the time is up (at most one request is kept: they are the same thing).
 * This header is the pure part: parsing and the decisions with a clock that is given; nothing here reads a file. */

#define DCC_SYNC_FILE "/dev/shmem/mst2-eu-sync.req"
#define DCC_SYNC_POLL_MS 100u
#define DCC_SYNC_IDLE_MS 1000u
#define DCC_SYNC_MIN_MS 500u
#define DCC_SYNC_MAX_BYTES 31u

struct dcc_syncreq {
    uint32_t have;            /* a number was read at least once: value is valid */
    uint32_t value;           /* the last number read */
    uint32_t pending;         /* a request is waiting for its time */
    uint32_t last_poll, poll_valid;
    uint32_t last_act, act_valid;
    uint32_t seen;            /* requests noticed (first number, changes) */
    uint32_t acted;           /* requests answered (a key frame was asked for) */
    uint32_t bad;             /* reads that gave no number (missing file excluded: see missing) */
    uint32_t missing;         /* polls that found no file */
    uint32_t held;            /* requests that had to wait for the minimum distance */
};

static inline void dcc_syncreq_init(struct dcc_syncreq *s)
{
    uint32_t *w = (uint32_t *)s;
    unsigned i;
    if (!s) return;
    for (i = 0; i < sizeof(*s) / sizeof(uint32_t); ++i) w[i] = 0;
}

/* The number in n bytes of text (n above DCC_SYNC_MAX_BYTES is cut to it): 0 = no number (empty, a non-digit, or the number 0 itself). */
static inline uint32_t dcc_syncreq_parse(const char *text, unsigned n)
{
    uint32_t value = 0;
    unsigned i = 0;
    if (!text) return 0;
    if (n > DCC_SYNC_MAX_BYTES) n = DCC_SYNC_MAX_BYTES;
    while (n && (text[n - 1u] == ' ' || text[n - 1u] == '\t' || text[n - 1u] == '\r' || text[n - 1u] == '\n' || text[n - 1u] == 0 || text[n - 1u] == '\v' || text[n - 1u] == '\f')) --n;
    if (!n) return 0;
    for (; i < n; ++i) {
        if (text[i] < '0' || text[i] > '9') return 0;
        if (value > 429496729u) return 0xffffffffu;   /* more than 32 bits: still a number, and different from small ones */
        value = value * 10u + (uint32_t)(text[i] - '0');
    }
    return value;
}

/* Is it time to look at the file? (running = a phone picture is on its way). The first call is always due. */
static inline int dcc_syncreq_due(struct dcc_syncreq *s, uint32_t now, int running)
{
    uint32_t gap = running ? DCC_SYNC_POLL_MS : DCC_SYNC_IDLE_MS;
    if (!s) return 0;
    if (s->poll_valid && (uint32_t)(now - s->last_poll) < gap) return 0;
    s->poll_valid = 1;
    s->last_poll = now;
    return 1;
}

/* The result of one look: n < 0 = no such file, else the n bytes read. */
static inline void dcc_syncreq_note(struct dcc_syncreq *s, const char *text, int n)
{
    uint32_t v;
    if (!s) return;
    if (n < 0) { ++s->missing; return; }
    v = dcc_syncreq_parse(text, (unsigned)n);
    if (!v) { ++s->bad; return; }
    if (!s->have || v != s->value) { ++s->seen; s->pending = 1; }
    s->have = 1;
    s->value = v;
}

/* 1 = answer the pending request now (ask for a key frame); the caller then does it. Never more often than DCC_SYNC_MIN_MS. */
static inline int dcc_syncreq_act(struct dcc_syncreq *s, uint32_t now)
{
    if (!s || !s->pending) return 0;
    if (s->act_valid && (uint32_t)(now - s->last_act) < DCC_SYNC_MIN_MS) { ++s->held; return 0; }
    s->pending = 0;
    s->act_valid = 1;
    s->last_act = now;
    ++s->acted;
    return 1;
}

#endif
