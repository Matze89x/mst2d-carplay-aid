#ifndef DCC_PHASE_H
#define DCC_PHASE_H

#include <stdint.h>

/* Test sequence for one run in the car: which way the phone picture takes to the cluster follows the number of phone connections.
 * A connection counts when the phone picture comes back after it had been away for at least DCC_PHASE_GAP_MS (unplug, wait, plug in again);
 * short drop-outs inside one connection do not count.
 *   1st connection: the factory encoder (the phone picture is put into the map encoder's input buffer)
 *   2nd connection: the earlier way (the phone stream is carried as it is)
 *   3rd connection and every later one: the factory encoder again */
#define DCC_PHASE_GAP_MS 5000u

enum dcc_phase_way { DCC_WAY_FACTORY = 0, DCC_WAY_CARRY = 1 };

struct dcc_phase {
    uint32_t connections;   /* counted connections so far */
    uint32_t last_video_ms; /* time of the last phone picture, 0 = none yet */
    int      seen;          /* a phone picture was seen at least once */
};

static inline enum dcc_phase_way dcc_phase_way_for(uint32_t connections)
{
    (void)connections;          /* AID2 build: no test sequence, every connection takes the way through the factory encoder */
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
