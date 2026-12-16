#ifndef DCC_HEALTH_H
#define DCC_HEALTH_H

#include <stdint.h>

/* The output health file (beta.25): /dev/shmem/mst2-eu-output.health, written by the video part in the NavigationServer, read once a second by the HMI part
 * (ClusterGates): the first three bytes "sat" = the output is SATURATED, anything else (or no file) = it is not. The HMI hands the cluster back to the
 * factory content after the output has been saturated for about half a second and runs its display-rate cycle after two seconds, so this file must only say
 * "sat" for something real and for as long as it lasts: a phone picture is on its way (a carrier session with the carrier engaged, or a hard event within
 * the last DCC_HEALTH_EVENT_MS while it was), and
 *   - the backlog (the larger of the packets waiting for the device and the packets waiting in the ring) stayed above DCC_HEALTH_LINE_PK for
 *     DCC_HEALTH_HOLD_MS in a row (half of the queue limit, about 1.3 s of stream behind), or
 *   - a hard event happened: the output queue overflowed, a device write failed, the ring refused a picture, the carrier left because of the backlog.
 * Format: 16 bytes, written in place without truncating (no moment in which the file is empty): "sat <backlog>" or "ok", filled with blanks, ending in a
 * line end. "ok" is written when the part starts and whenever the verdict goes back; "sat" is written again every DCC_HEALTH_REFRESH_MS while it lasts (the
 * HMI does not look at the age of the file; the refresh keeps the time stamp honest for people who do). This header is the pure part: the verdict and the
 * text; nothing here reads a clock or a file. */

#define DCC_HEALTH_FILE "/dev/shmem/mst2-eu-output.health"
#define DCC_HEALTH_LINE_PK 768u          /* DCC_CAR_QUEUE_MAX / 2 */
#define DCC_HEALTH_HOLD_MS 250u
#define DCC_HEALTH_EVENT_MS 1500u
#define DCC_HEALTH_REFRESH_MS 1000u
#define DCC_HEALTH_BYTES 16u

struct dcc_health_in {
    uint32_t now;
    uint32_t session;      /* a phone picture is on its way (carrier session open) */
    uint32_t carrying;     /* ... and the carrier is engaged (it replaces packets of the factory stream) */
    uint32_t backlog;      /* packets: the larger of output queue and ring */
    uint32_t hard_total;   /* a counter that goes up with every hard event (sum of the carrier's counters) */
};

struct dcc_health {
    uint32_t sat;                  /* the verdict now */
    uint32_t over_valid, over_since;   /* the backlog is above the line since */
    uint32_t event_valid, event_until; /* a hard event keeps the verdict until */
    uint32_t seen_valid, seen_hard;    /* hard_total at the last look */
    uint32_t was_carrying;
    uint32_t written_valid, written_sat, last_write;
    uint32_t backlog;              /* the backlog of the last look */
    uint32_t sat_edges;            /* changes ok -> sat */
    uint32_t events;               /* hard events counted */
    uint32_t writes, write_errors;
};

static inline void dcc_health_init(struct dcc_health *h)
{
    uint32_t *w = (uint32_t *)h;
    unsigned i;
    if (!h) return;
    for (i = 0; i < sizeof(*h) / sizeof(uint32_t); ++i) w[i] = 0;
}

/* One look. Returns 1 when the file has to be written now (the first look, a change of the verdict, the refresh while saturated). */
static inline int dcc_health_step(struct dcc_health *h, const struct dcc_health_in *in)
{
    uint32_t sustained, event_active, hard = 0;
    if (!h || !in) return 0;
    if (h->seen_valid) hard = in->hard_total - h->seen_hard;
    h->seen_valid = 1;
    h->seen_hard = in->hard_total;
    if (hard && (in->carrying || h->was_carrying)) {     /* the event that made the carrier let go is still counted */
        h->event_valid = 1;
        h->event_until = in->now + DCC_HEALTH_EVENT_MS;
        ++h->events;
    }
    h->was_carrying = in->carrying;
    h->backlog = in->backlog;
    if (in->carrying && in->backlog > DCC_HEALTH_LINE_PK) {
        if (!h->over_valid) { h->over_valid = 1; h->over_since = in->now; }
    } else {
        h->over_valid = 0;
    }
    if (!in->session) h->event_valid = 0;               /* no phone picture: nothing to be saturated with */
    sustained = h->over_valid && (uint32_t)(in->now - h->over_since) >= DCC_HEALTH_HOLD_MS;
    event_active = h->event_valid && (int32_t)(in->now - h->event_until) < 0;
    if (!event_active) h->event_valid = 0;
    {   uint32_t sat = (in->session && (sustained || event_active)) ? 1u : 0u;
        if (sat && !h->sat) ++h->sat_edges;
        h->sat = sat;
    }
    if (!h->written_valid || h->sat != h->written_sat) return 1;
    if (h->sat && (uint32_t)(in->now - h->last_write) >= DCC_HEALTH_REFRESH_MS) return 1;
    return 0;
}

/* The caller wrote the text (ok = 1) or failed to. */
static inline void dcc_health_written(struct dcc_health *h, uint32_t now, int ok)
{
    if (!h) return;
    h->written_valid = 1;
    h->written_sat = h->sat;
    h->last_write = now;
    if (ok) ++h->writes; else ++h->write_errors;
}

/* The 16 bytes of the file for the verdict h->sat: "sat <backlog>" or "ok", blanks, '\n'. */
static inline void dcc_health_text(const struct dcc_health *h, char out[DCC_HEALTH_BYTES])
{
    unsigned n = 0, i;
    if (!h || !out) return;
    if (h->sat) {
        char digits[10];
        unsigned d = 0;
        uint32_t v = h->backlog > 99999999u ? 99999999u : h->backlog;
        out[n++] = 's'; out[n++] = 'a'; out[n++] = 't'; out[n++] = ' ';
        if (!v) digits[d++] = '0';
        while (v) { digits[d++] = (char)('0' + v % 10u); v /= 10u; }
        while (d) out[n++] = digits[--d];
    } else {
        out[n++] = 'o'; out[n++] = 'k';
    }
    for (i = n; i + 1u < DCC_HEALTH_BYTES; ++i) out[i] = ' ';
    out[DCC_HEALTH_BYTES - 1u] = '\n';
}

#endif
