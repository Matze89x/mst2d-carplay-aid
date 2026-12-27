#include "dcc_hold.h"
#include <string.h>

#define NEVER 0xFFFFFFFFu

static uint32_t saturate(uint32_t age,uint32_t dt){return age>NEVER-dt?NEVER:age+dt;}
void dcc_hold_init(DccHold *h){
    if(!h)return;
    memset(h,0,sizeof(*h));
    h->age_5201=h->age_state1=h->age_zero=h->age_arrive=h->age_empty=NEVER;
}
/* Ages are counted in elapsed milliseconds, not as stored time stamps: a 32-bit wrap of the clock never turns an old event into a young one,
 * and a very long silence stays "long" (the ages saturate). */
static void advance(DccHold *h,uint32_t now){
    uint32_t dt;
    if(!h->clock_started){h->clock_started=1;h->last=now;return;}
    dt=(uint32_t)(now-h->last);
    h->last=now;
    if(dt>0x7fffffffu)return;   /* the clock stepped back (or jumped by more than 2^31): no time passed, the clock goes on from here */
    h->age_5201=saturate(h->age_5201,dt);h->age_state1=saturate(h->age_state1,dt);h->age_zero=saturate(h->age_zero,dt);
    h->age_arrive=saturate(h->age_arrive,dt);h->age_empty=saturate(h->age_empty,dt);
}
static unsigned evaluate(DccHold *h){
    unsigned ev=0;int want=0;
    if(h->known&&h->age_5201<=DCC_HIDE_MS){
        switch(h->state){
        case 1:case 6:want=1;break;   /* AID2 build: 6 (on the way to the route) is all Apple Maps sends while the car stands */
        case 5:want=h->age_state1<=DCC_REROUTE_HOLD_MS;break;
        case 2:want=h->age_arrive<=DCC_ARRIVE_SHOW_MS;break;
        case 0:want=h->zero_active&&h->age_zero<=DCC_END_HOLD_MS;break;
        default:break;   /* 3 loading, 4 locating: not shown, but route and cache stay */
        }
    }
    if(h->active&&!want){
        if(h->known&&h->age_5201>DCC_HIDE_MS)ev|=DCC_HOLD_HIDDEN;
        else if(h->state==0)ev|=DCC_HOLD_ENDED;
    }
    h->active=want;
    if(h->known&&h->state==0&&h->age_zero>=DCC_END_FORGET_MS){
        h->known=0;h->active=0;h->empty=h->empty_dropped=0;ev|=DCC_HOLD_FORGET;
    }
    if(h->empty&&!h->empty_dropped&&h->age_empty>=DCC_EMPTY_LIST_MS){h->empty_dropped=1;ev|=DCC_HOLD_DROP_CURRENT;}
    return ev;
}
unsigned dcc_hold_tick(DccHold *h,uint32_t now){
    unsigned ev;int before;
    if(!h)return 0;
    advance(h,now);before=h->active;ev=evaluate(h);
    if(h->active!=before)ev|=DCC_HOLD_CHANGED;
    return ev;
}
unsigned dcc_hold_message(DccHold *h,uint32_t now,int state,int list){
    unsigned ev;int before;
    if(!h||state<0||state>6)return 0;
    advance(h,now);before=h->active;
    ev=evaluate(h);   /* time passed since the last call: bring the verdict up to date with the OLD state first */
    if(!h->have_5201||state!=h->state){
        if(state==0){h->zero_active=h->active;h->age_zero=0;}
        if(state==2)h->age_arrive=0;
        h->state=state;
    }
    if(state==1)h->age_state1=0;
    if(state)h->known=1;
    h->age_5201=0;h->have_5201=1;
    if(list==DCC_LIST_EMPTY&&state!=0){if(!h->empty){h->empty=1;h->empty_dropped=0;h->age_empty=0;}}
    else{h->empty=h->empty_dropped=0;}
    ev|=evaluate(h);
    if(h->active!=before)ev|=DCC_HOLD_CHANGED;
    return ev;
}
int dcc_hold_active(const DccHold *h){return h&&h->active;}

void dcc_guide_init(DccGuide *g){
    if(!g)return;
    dcc_route_init(&g->route);dcc_hold_init(&g->hold);
    g->zero_mark=0;g->zero_index=-1;g->awaiting=0;
}
unsigned dcc_guide_tick(DccGuide *g,uint32_t now){
    unsigned ev;
    if(!g)return 0;
    ev=dcc_hold_tick(&g->hold,now);
    if(ev&DCC_HOLD_FORGET){dcc_route_init(&g->route);g->zero_mark=0;g->zero_index=-1;g->awaiting=0;}
    if(ev&DCC_HOLD_DROP_CURRENT)g->route.current_index=-1;
    g->route.active=g->hold.active;
    return ev;
}
void dcc_guide_message(DccGuide *g,uint32_t now,const DccMessage *m,uint16_t component,DccGuideInfo *info){
    int prev_state,prev_index,list;unsigned ev,later;const DccField *f;
    if(!info)return;
    memset(info,0,sizeof(*info));
    if(!g||!m){info->result=DCC_ARGUMENT;return;}
    ev=dcc_guide_tick(g,now);   /* before the message is applied: a forget that is due must not wipe what this message brings */
    prev_state=g->route.state;prev_index=g->route.current_index;
    info->result=dcc_route_apply_ex(&g->route,m,component,&info->ignored);
    if(info->result!=DCC_OK){info->ignored=0;info->events=ev;return;}
    if(m->id==0x5201){   /* only a 0x5201 is a sign of life; a 0x5202 or 0x5204 does not move the verdict */
        f=dcc_find(m,DCC_ROOT,1,0);info->has_state=f!=NULL;info->state=g->route.state;
        f=dcc_find(m,DCC_ROOT,13,0);list=!f?DCC_LIST_ABSENT:(f->length?DCC_LIST_FULL:DCC_LIST_EMPTY);
        later=dcc_hold_message(&g->hold,now,g->route.state,list);
        if(g->route.state==0&&prev_state!=0){g->zero_mark=g->route.seq;g->zero_index=prev_index;g->awaiting=0;}
        else if(g->route.state!=0&&prev_state==0)g->awaiting=1;
        /* A new route is told by the index going back to 0 on the way out of a state-0 phase. What was cached before that phase is dropped;
         * what the phone sent during it stays. A state 0 in the middle of a route (the index is the same afterwards) drops nothing. */
        if(g->awaiting&&list==DCC_LIST_FULL){
            g->awaiting=0;
            if(g->zero_index>0&&g->route.current_index==0){dcc_route_drop_older(&g->route,g->zero_mark);later|=DCC_GUIDE_NEW_ROUTE;}
        }
        if(later&DCC_HOLD_FORGET){dcc_route_init(&g->route);g->zero_mark=0;g->zero_index=-1;g->awaiting=0;}
        if(later&DCC_HOLD_DROP_CURRENT)g->route.current_index=-1;
        ev|=later;
    }
    g->route.active=g->hold.active;
    info->events=ev;
}
