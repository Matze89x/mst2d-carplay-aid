#ifndef DCC_PHASE_H
#define DCC_PHASE_H

#include <stdint.h>

/* Counts the phone connections of one run of the radio. A connection counts when the phone picture comes back after it had been away for at
 * least DCC_PHASE_GAP_MS (unplug, wait, plug in again); short drop-outs inside one connection do not count. The number is used to start
 * every connection afresh (the phone may send another picture size) and it is written to the event log.
 * Up to beta.34 the number also chose the way of the picture (a test sequence for one run in the car: 1st factory encoder, 2nd the stream
 * carried as it is, from the 3rd the factory encoder again). That sequence is gone: every connection takes the factory encoder, unless the
 * menu switch "Picture directly" is on. Nothing changes any more when the phone is unplugged and plugged in again. */
#define DCC_PHASE_GAP_MS 5000u

enum dcc_phase_way { DCC_WAY_FACTORY = 0, DCC_WAY_CARRY = 1 };

struct dcc_phase {
    uint32_t connections;   /* counted connections so far */
    uint32_t last_video_ms; /* time of the last phone picture, 0 = none yet */
    int      seen;          /* a phone picture was seen at least once */
};

static inline enum dcc_phase_way dcc_phase_way_for(uint32_t connections)
{
    (void)connections;          /* no test sequence since the AID2 build: every connection takes the way through the factory encoder */
    return DCC_WAY_FACTORY;
}

/* Call for every phone picture (access unit) with a millisecond clock; returns the way to use for it. */
static inline enum dcc_phase_way dcc_phase_on_picture(struct dcc_phase *p, uint32_t now_ms)
{
    if (!p->seen || (uint32_t)(now_ms - p->last_video_ms) >= DCC_PHASE_GAP_MS) { ++p->connections; p->seen = 1; }
    p->last_video_ms = now_ms ? now_ms : 1u;
    return dcc_phase_way_for(p->connections);
}

#endif
