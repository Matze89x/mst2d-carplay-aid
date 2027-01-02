#ifndef DCC_ROUTE_H
#define DCC_ROUTE_H
#include "dcc_rgi.h"

#define DCC_ROUTE_TEXT 256u
#define DCC_ROUTE_SOURCE 32u
/* The largest arrival time (seconds since 1970) that is kept; the HMI reads the state file up to this value, a larger one is skipped as a field. */
#define DCC_ROUTE_ETA_MAX 99999999999ull
#define DCC_ROUTE_CACHE 16u
#define DCC_ROUTE_ROADS 16u
#define DCC_ROUTE_LANES 8u
#define DCC_ROUTE_ANGLES 16u

typedef struct {
    int valid,index,type,left_hand,step_m,angle,junction;
    unsigned road_count,seq;
    int roads[DCC_ROUTE_ROADS];
    char street[DCC_ROUTE_TEXT],description[DCC_ROUTE_TEXT];
} DccRouteManeuver;
typedef struct {
    int index,status,highlight;
    unsigned angle_count;
    int angles[DCC_ROUTE_ANGLES];
} DccRouteLane;
typedef struct {
    int valid,index;
    unsigned count,seq;
    DccRouteLane lanes[DCC_ROUTE_LANES];
} DccRouteLaneSet;
/* `active` is NOT set by dcc_route_apply: whether the guidance may be shown is decided over time (dcc_hold.h). `state` is the
 * RouteGuidanceState of the last 0x5201 (0 no route, 1 route set, 2 arrived, 3 loading, 4 locating, 5 rerouting, 6 proceed to route).
 * Unknown values are -1 (remaining_s, eta_s, maneuver_state, distance_m, destination_m). `seq` counts the cached 0x5202/0x5204 messages. */
typedef struct {
    int active,state,current_index,next_index,lane_index,show_lanes,maneuver_state;   /* next_index: the second entry of the maneuver list, -1 = none */
    int distance_m,destination_m;
    int64_t remaining_s,eta_s;
    char road[DCC_ROUTE_TEXT];
    unsigned maneuver_next,lane_next,seq;
    DccRouteManeuver maneuvers[DCC_ROUTE_CACHE];
    DccRouteLaneSet lane_sets[DCC_ROUTE_CACHE];
    /* 0.5.2.19: the app that sends the route data (0x5201 field 19, its name: letters, digits, space, dot, dash; anything else becomes '_', cut at 31
     * characters) and whether it says that it gives turn data (field 20: 0 / 1, -1 = not said). Only for the record of the HMI (debug file). */
    char source[DCC_ROUTE_SOURCE];
    int source_guides;
} DccRoute;

void dcc_route_init(DccRoute *route);
/* Applies one already-validated RGI message atomically. Messages explicitly
 * addressed only to another component are ignored with DCC_UNSUPPORTED.
 * A value outside of its range (maneuver type > 53, state > 6, lane status > 2, a distance above 2^31, ...) and a field id of no known
 * profile never reject the message: only that field is skipped. dcc_route_apply_ex adds the number of skipped fields to *ignored (if given,
 * and only when the message was accepted). Frame, width and text errors are refused by dcc_decode before. */
DccResult dcc_route_apply(DccRoute *route,const DccMessage *message,uint16_t component);
DccResult dcc_route_apply_ex(DccRoute *route,const DccMessage *message,uint16_t component,unsigned *ignored);
/* Forget every cached maneuver and lane set that was stored with seq <= mark (a new route replaced the old one). Nothing else changes. */
void dcc_route_drop_older(DccRoute *route,unsigned mark);
/* AID2 build: while the current entry is "start of the route" (type 11, Apple Maps and Google Maps stand on it until the car moves on the route), this is the entry behind it. */
const DccRouteManeuver *dcc_route_current_maneuver(const DccRoute *route);
const DccRouteLaneSet *dcc_route_current_lanes(const DccRoute *route);
/* Stable line protocol consumed by the optional HMI bundle (keys in this order):
 *   active=0|1 and state=0..6, then, only while active=1:
 *   type angle lht roads dist step street after rtt dest eta mstate junction [say] lanes lane0..lane7
 * say (AID2 build) = the instruction text of the phone, left out when there is none or when it is the same as after.
 * 0.5.2.19: at the very end, also while active=0 and only when the phone named them: app=NAME and apprg=0|1 (see DccRoute.source). A reader that does not
 * know these keys skips them.
 * Control characters in phone text are replaced with spaces. Output is unchanged on failure. */
DccResult dcc_route_snapshot(const DccRoute *route,char *output,size_t capacity,size_t *written);

#endif
