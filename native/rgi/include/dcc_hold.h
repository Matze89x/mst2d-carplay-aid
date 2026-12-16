#ifndef DCC_HOLD_H
#define DCC_HOLD_H
#include "dcc_route.h"

/* WHEN the guidance of the phone may be shown, as pure functions of the messages and of a clock that the caller feeds in.
 *
 * Why: the phone sends a 0x5201 only about every 5 s while the car stands (9 s gaps were seen) and sends the maneuver (0x5202) once per
 * index. The first relay cleared the whole route after 5 s of silence and so lost the arrow for good. Now silence only HIDES the
 * guidance; the route and the maneuver cache stay until the phone says "no route" for a long time or a new session starts.
 *
 * The clock is a free-running 32-bit millisecond counter (it wraps after 49.7 days; only differences are used, so the wrap is harmless).
 * It must not run backwards: a step back counts as "no time passed" and the hold goes on from the new reading. Calls may be as far apart as 2^31 ms. Nothing here reads a clock,
 * allocates, or writes a file. */

/* All times in one place (milliseconds). "Within" is inclusive: an age of exactly the limit still counts as inside. */
#define DCC_HIDE_MS 45000u          /* no 0x5201 for longer: hide (route and cache stay)                                         */
#define DCC_END_HOLD_MS 3000u       /* state 0 (no route) is kept as it was for this long, then hidden                           */
#define DCC_END_FORGET_MS 30000u    /* state 0 for this long (or longer): route and cache are forgotten                          */
#define DCC_REROUTE_HOLD_MS 20000u  /* state 5 (rerouting) keeps showing for this long after the last state 1                    */
#define DCC_ARRIVE_SHOW_MS 5000u    /* state 2 (arrived) is shown for this long after it arrived                                 */
#define DCC_EMPTY_LIST_MS 3000u     /* an empty ManeuverCurrentList for this long (or longer): there is no current maneuver      */

/* what a call changed; the caller counts and acts on it */
#define DCC_HOLD_HIDDEN 1u       /* active went 1 -> 0 because the phone was silent                                   */
#define DCC_HOLD_ENDED 2u        /* active went 1 -> 0 because state 0 lasted longer than DCC_END_HOLD_MS             */
#define DCC_HOLD_FORGET 4u       /* forget the route and every cache NOW (state 0 lasted DCC_END_FORGET_MS)           */
#define DCC_HOLD_DROP_CURRENT 8u /* there is no current maneuver any more (current_index = -1)                        */
#define DCC_HOLD_CHANGED 16u     /* the verdict "active" changed (any reason): publish                                */

#define DCC_LIST_ABSENT 0   /* the 0x5201 has no ManeuverCurrentList */
#define DCC_LIST_FULL 1
#define DCC_LIST_EMPTY 2

typedef struct {
    int state;                  /* RouteGuidanceState of the last 0x5201 */
    int known;                  /* a state 1..6 came since the last forget */
    int active;                 /* the verdict */
    int zero_active;            /* the verdict at the moment state 0 began */
    int have_5201;
    int clock_started,empty,empty_dropped;
    uint32_t last;              /* clock of the last call */
    uint32_t age_5201,age_state1,age_zero,age_arrive,age_empty;   /* ms since; 0xFFFFFFFF = never / saturated */
} DccHold;

void dcc_hold_init(DccHold *hold);
/* A 0x5201 arrived at `now`. state = RouteGuidanceState after the message was applied, list = DCC_LIST_*. Returns DCC_HOLD_* bits. */
unsigned dcc_hold_message(DccHold *hold,uint32_t now,int state,int list);
/* Time passes (call every 100 ms or so). Returns DCC_HOLD_* bits. */
unsigned dcc_hold_tick(DccHold *hold,uint32_t now);
/* active = 1 exactly when: the route is known AND (state 1, OR state 5 and at most DCC_REROUTE_HOLD_MS since the last state 1, OR
 * state 2 and at most DCC_ARRIVE_SHOW_MS since it arrived, OR state 0 that began while active and at most DCC_END_HOLD_MS ago) AND
 * at most DCC_HIDE_MS since the last 0x5201. States 3, 4 and 6: 0. */
int dcc_hold_active(const DccHold *hold);

/* The pieces together: the route model, the verdict and the bookkeeping that needs both. */
typedef struct {
    DccRoute route;
    DccHold hold;
    unsigned zero_mark;   /* route.seq when state 0 began: what was cached before belongs to the old route if a new one starts */
    int zero_index;       /* current maneuver index when state 0 began */
    int awaiting;         /* the first state after state 0 is in; the first non-empty list decides "new route" */
} DccGuide;
typedef struct {
    DccResult result;     /* of dcc_route_apply_ex */
    unsigned ignored;     /* skipped fields */
    unsigned events;      /* DCC_HOLD_* bits and DCC_GUIDE_NEW_ROUTE */
    int has_state;        /* the message carried a state, it is in `state` */
    int state;
} DccGuideInfo;
#define DCC_GUIDE_NEW_ROUTE 32u  /* the maneuvers cached before state 0 were dropped: the index went back to 0 after a state-0 phase */

void dcc_guide_init(DccGuide *guide);
/* Apply one message (any RGI id) and update the verdict. route.active is kept equal to dcc_hold_active. On a refused message nothing changed. */
void dcc_guide_message(DccGuide *guide,uint32_t now,const DccMessage *message,uint16_t component,DccGuideInfo *info);
/* Time passes. Returns DCC_HOLD_* bits (FORGET already done to the route). */
unsigned dcc_guide_tick(DccGuide *guide,uint32_t now);

#endif
