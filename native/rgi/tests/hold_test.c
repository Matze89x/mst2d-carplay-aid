/* Tests of the time logic (dcc_hold.h): every constant at both sides of its limit, the wrap of the 32-bit clock, a clock that steps back,
 * and the bookkeeping that joins the verdict to the route model (forget, new route). The clock is a number the test hands in. */
#include "dcc_hold.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#x);exit(1);}}while(0)

/* the clock of a test starts at `base`, so every scenario also runs across the wrap of 2^32 ms */
static const uint32_t bases[3]={0u,5000u,0xFFFFFFFFu-12345u};
static uint32_t base;
static uint32_t T(uint32_t ms){return base+ms;}

static void constants(void){
    CHECK(DCC_HIDE_MS==45000u&&DCC_END_HOLD_MS==3000u&&DCC_END_FORGET_MS==30000u&&DCC_REROUTE_HOLD_MS==20000u&&DCC_ARRIVE_SHOW_MS==5000u);
    CHECK(DCC_EMPTY_LIST_MS==3000u);
    puts("PASS the five times of the contract and the empty-list time are what they are");
}
/* 1 = shown, 0 = not, at `ms` after the message of the state under test */
static int shown_at(DccHold *h,uint32_t at){dcc_hold_tick(h,T(at));return dcc_hold_active(h);}

static void hide_by_silence(void){
    unsigned k;
    for(k=0;k<3;k++){
        DccHold h;unsigned ev;base=bases[k];dcc_hold_init(&h);
        CHECK(!dcc_hold_active(&h)&&dcc_hold_tick(&h,T(0))==0);
        ev=dcc_hold_message(&h,T(1000),1,DCC_LIST_FULL);CHECK(ev==DCC_HOLD_CHANGED&&dcc_hold_active(&h));
        CHECK(shown_at(&h,1000+5100)&&shown_at(&h,1000+9200)&&shown_at(&h,1000+44999)&&shown_at(&h,1000+45000));   /* the old 5.1 s limit is long gone */
        ev=dcc_hold_tick(&h,T(1000+45001));CHECK(ev==(DCC_HOLD_HIDDEN|DCC_HOLD_CHANGED)&&!dcc_hold_active(&h));
        CHECK(dcc_hold_tick(&h,T(1000+90000))==0&&dcc_hold_tick(&h,T(1000+4000000))==0&&!dcc_hold_active(&h));   /* told once, stays hidden */
        ev=dcc_hold_message(&h,T(1000+4001000),1,DCC_LIST_FULL);CHECK((ev&DCC_HOLD_CHANGED)&&dcc_hold_active(&h)&&!(ev&DCC_HOLD_FORGET));
        /* a message that arrives after the limit, before any tick saw it: the old verdict is brought up to date first */
        dcc_hold_init(&h);dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);
        ev=dcc_hold_message(&h,T(50000),1,DCC_LIST_FULL);CHECK((ev&DCC_HOLD_HIDDEN)&&dcc_hold_active(&h));
    }
    puts("PASS HIDE_MS: 45000 ms still shown, 45001 hidden (once), back with the next 0x5201; the old 5.1 s and the 9.2 s gap do not hide");
}
static void state_zero(void){
    unsigned k;
    for(k=0;k<3;k++){
        DccHold h;unsigned ev;base=bases[k];dcc_hold_init(&h);
        dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);CHECK(dcc_hold_active(&h));
        ev=dcc_hold_message(&h,T(10000),0,DCC_LIST_ABSENT);CHECK(!(ev&DCC_HOLD_CHANGED)&&dcc_hold_active(&h));   /* state 0: not dropped at once */
        CHECK(shown_at(&h,10000+2999)&&shown_at(&h,10000+3000));
        ev=dcc_hold_tick(&h,T(10000+3001));CHECK(ev==(DCC_HOLD_ENDED|DCC_HOLD_CHANGED)&&!dcc_hold_active(&h));
        CHECK(!shown_at(&h,10000+29999));
        ev=dcc_hold_tick(&h,T(10000+29999));CHECK(ev==0);
        ev=dcc_hold_tick(&h,T(10000+30000));CHECK(ev==DCC_HOLD_FORGET&&!dcc_hold_active(&h)&&!h.known);   /* END_FORGET_MS: now it forgets, once */
        CHECK(dcc_hold_tick(&h,T(10000+60000))==0);
        dcc_hold_message(&h,T(70000),0,DCC_LIST_ABSENT);CHECK(!dcc_hold_active(&h)&&!h.known);   /* more zeros do not make it known again */
        /* back within the hold: it never went away */
        dcc_hold_init(&h);dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);dcc_hold_message(&h,T(1000),0,DCC_LIST_ABSENT);
        ev=dcc_hold_message(&h,T(3000),1,DCC_LIST_FULL);CHECK(!(ev&(DCC_HOLD_ENDED|DCC_HOLD_HIDDEN|DCC_HOLD_FORGET))&&dcc_hold_active(&h));
        /* a state 0 that begins while hidden is not shown for 3 s either */
        dcc_hold_init(&h);dcc_hold_message(&h,T(0),4,DCC_LIST_ABSENT);dcc_hold_message(&h,T(100),0,DCC_LIST_ABSENT);CHECK(!dcc_hold_active(&h));
        /* the very first message of a session is a state 0: nothing to hold, nothing to forget */
        dcc_hold_init(&h);ev=dcc_hold_message(&h,T(0),0,DCC_LIST_ABSENT);CHECK(ev==0&&!dcc_hold_active(&h));CHECK(dcc_hold_tick(&h,T(40000))==0);
        /* state 0 after a flicker every 5 s (0 for 2 s, 1 for 3 s) never ends and never forgets */
        dcc_hold_init(&h);dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);
        {unsigned i;for(i=1;i<=40;i++){uint32_t at=i*5000u;dcc_hold_message(&h,T(at),0,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h));
            dcc_hold_message(&h,T(at+2000),1,DCC_LIST_FULL);CHECK(dcc_hold_active(&h));}}
    }
    puts("PASS END_HOLD_MS (3000 held, 3001 hidden) and END_FORGET_MS (29999 not, 30000 forgotten); flicker and the first state 0 harmless");
}
static void other_states(void){
    unsigned k;
    for(k=0;k<3;k++){
        DccHold h;unsigned ev;base=bases[k];dcc_hold_init(&h);
        /* 3, 4: never shown, nothing forgotten, no matter how long; 6 (on the way to the route): shown like 1 (AID2 build) */
        dcc_hold_message(&h,T(0),3,DCC_LIST_ABSENT);CHECK(!dcc_hold_active(&h)&&h.known);
        dcc_hold_message(&h,T(100),4,DCC_LIST_ABSENT);CHECK(!dcc_hold_active(&h));
        dcc_hold_message(&h,T(150),6,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h));
        dcc_hold_message(&h,T(200),4,DCC_LIST_ABSENT);CHECK(!dcc_hold_active(&h));
        CHECK(dcc_hold_tick(&h,T(40000))==0&&h.known);
        ev=dcc_hold_message(&h,T(41000),1,DCC_LIST_FULL);CHECK(ev==DCC_HOLD_CHANGED&&dcc_hold_active(&h));
        ev=dcc_hold_message(&h,T(41500),6,DCC_LIST_ABSENT);CHECK(ev==0&&dcc_hold_active(&h));
        ev=dcc_hold_message(&h,T(42000),4,DCC_LIST_ABSENT);CHECK(ev==DCC_HOLD_CHANGED&&!dcc_hold_active(&h)&&h.known);   /* leaving 1 for 4 is no "hidden", no "ended" */
        /* 5 (reroute): kept for REROUTE_HOLD_MS after the LAST state 1 */
        dcc_hold_init(&h);dcc_hold_message(&h,T(0),5,DCC_LIST_ABSENT);CHECK(!dcc_hold_active(&h));   /* never a state 1: nothing to hold */
        dcc_hold_message(&h,T(1000),1,DCC_LIST_FULL);dcc_hold_message(&h,T(2000),1,DCC_LIST_FULL);
        dcc_hold_message(&h,T(10000),5,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h));
        CHECK(shown_at(&h,2000+19999)&&shown_at(&h,2000+20000));
        ev=dcc_hold_tick(&h,T(2000+20001));CHECK(ev==DCC_HOLD_CHANGED&&!dcc_hold_active(&h));   /* no counter for it */
        dcc_hold_message(&h,T(23000),5,DCC_LIST_ABSENT);CHECK(!dcc_hold_active(&h));   /* still 5: stays off */
        dcc_hold_message(&h,T(24000),1,DCC_LIST_FULL);CHECK(dcc_hold_active(&h));
        dcc_hold_message(&h,T(26000),5,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h)&&shown_at(&h,24000+20000)&&!shown_at(&h,24000+20001));   /* measured from the new state 1 */
        /* 2 (arrived): ARRIVE_SHOW_MS from its arrival, repeated 2s do not extend it */
        dcc_hold_init(&h);dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);
        dcc_hold_message(&h,T(1000),2,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h));
        dcc_hold_message(&h,T(3000),2,DCC_LIST_ABSENT);dcc_hold_message(&h,T(5999),2,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h));
        dcc_hold_message(&h,T(6000),2,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h));   /* 1000 + 5000 */
        ev=dcc_hold_message(&h,T(6001),2,DCC_LIST_ABSENT);CHECK((ev&DCC_HOLD_CHANGED)&&!dcc_hold_active(&h));
        dcc_hold_message(&h,T(9000),1,DCC_LIST_FULL);dcc_hold_message(&h,T(10000),2,DCC_LIST_ABSENT);CHECK(dcc_hold_active(&h));   /* a new arrival */
    }
    puts("PASS states 3/4/6 hidden but kept, REROUTE_HOLD_MS (20000/20001 after the last state 1), ARRIVE_SHOW_MS (5000/5001)");
}
static void clock_behaviour(void){
    DccHold h;unsigned i;
    /* crossing the wrap in small steps */
    base=0xFFFFFFFFu-3000u;dcc_hold_init(&h);dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);
    for(i=100;i<=6000;i+=100){CHECK(shown_at(&h,i));}
    CHECK(h.age_5201==6000u);
    /* a clock that steps back is not time: the ages do not move, and nothing breaks when it comes forward again */
    dcc_hold_init(&h);base=1000;dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);dcc_hold_tick(&h,T(2000));CHECK(h.age_5201==2000u);
    dcc_hold_tick(&h,T(500));CHECK(h.age_5201==2000u&&dcc_hold_active(&h));   /* the clock goes on from the new reading */
    dcc_hold_tick(&h,T(2500));CHECK(h.age_5201==4000u);
    dcc_hold_tick(&h,T(2400));dcc_hold_tick(&h,T(2600));CHECK(h.age_5201==4200u);
    /* a step of more than 2^31 ms between two calls (more than 24 days) is read as a step back, not as a long silence */
    dcc_hold_init(&h);base=0;dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);dcc_hold_tick(&h,0x90000000u);CHECK(h.age_5201==0&&dcc_hold_active(&h));
    /* a long silence in big steps: the ages saturate and the hidden verdict stays (no revival after 2^32 ms) */
    dcc_hold_init(&h);base=0;dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);
    for(i=1;i<=12;i++)dcc_hold_tick(&h,(uint32_t)(i*0x40000000u));
    CHECK(!dcc_hold_active(&h)&&h.age_5201==0xFFFFFFFFu);
    /* the first call of a hold only starts its clock */
    dcc_hold_init(&h);CHECK(dcc_hold_tick(&h,0xFFFFFFF0u)==0&&dcc_hold_message(&h,0x10u,1,DCC_LIST_FULL)==DCC_HOLD_CHANGED&&h.age_5201==0);
    /* a bad state or no hold is not an event */
    CHECK(dcc_hold_message(&h,0x20u,7,DCC_LIST_FULL)==0&&dcc_hold_message(&h,0x20u,-1,DCC_LIST_FULL)==0&&dcc_hold_message(NULL,0,1,0)==0&&dcc_hold_tick(NULL,0)==0&&!dcc_hold_active(NULL));
    puts("PASS clock: wrap of 2^32, a step back, a step of more than 2^31, saturation and the first call");
}
static void empty_list(void){
    unsigned k;
    for(k=0;k<3;k++){
        DccHold h;unsigned ev;base=bases[k];dcc_hold_init(&h);
        dcc_hold_message(&h,T(0),1,DCC_LIST_FULL);
        ev=dcc_hold_message(&h,T(1000),1,DCC_LIST_EMPTY);CHECK(!(ev&DCC_HOLD_DROP_CURRENT));
        dcc_hold_message(&h,T(2000),1,DCC_LIST_EMPTY);   /* the countdown is not restarted by the next empty list */
        CHECK(dcc_hold_tick(&h,T(1000+2999))==0);
        ev=dcc_hold_tick(&h,T(1000+3000));CHECK(ev==DCC_HOLD_DROP_CURRENT);
        CHECK(dcc_hold_tick(&h,T(1000+9000))==0&&(dcc_hold_message(&h,T(1000+9100),1,DCC_LIST_EMPTY)&DCC_HOLD_DROP_CURRENT)==0);   /* once */
        ev=dcc_hold_message(&h,T(20000),1,DCC_LIST_FULL);CHECK(!(ev&DCC_HOLD_DROP_CURRENT));   /* a full list resets it */
        dcc_hold_message(&h,T(21000),1,DCC_LIST_EMPTY);dcc_hold_message(&h,T(22000),1,DCC_LIST_ABSENT);CHECK(dcc_hold_tick(&h,T(30000))==0);   /* a message without the list resets it as well */
        dcc_hold_message(&h,T(40000),0,DCC_LIST_EMPTY);CHECK(dcc_hold_tick(&h,T(44000))==(DCC_HOLD_ENDED|DCC_HOLD_CHANGED));   /* no countdown in state 0: the hold ends, nothing is dropped */
    }
    puts("PASS EMPTY_LIST_MS: 2999 ms nothing, 3000 ms the current maneuver is dropped once");
}
/* the route model and the verdict together */
static DccMessage msg;static uint8_t frame[512];
static void w16(uint8_t *p,unsigned v){p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;}
static size_t begin(unsigned id){frame[0]=frame[1]=0x40;w16(frame+4,id);return 6;}
static void add(size_t *n,unsigned id,const void *v,size_t len){w16(frame+*n,(unsigned)len+4);w16(frame+*n+2,id);if(len)memcpy(frame+*n+4,v,len);*n+=len+4;}
static void add8(size_t *n,unsigned id,unsigned v){uint8_t x=(uint8_t)v;add(n,id,&x,1);}
static void add16(size_t *n,unsigned id,unsigned v){uint8_t x[2];w16(x,v);add(n,id,x,2);}
static void send(DccGuide *g,uint32_t now,size_t n,DccGuideInfo *info){w16(frame+2,(unsigned)n);CHECK(dcc_decode(frame,n,&msg)==DCC_OK);dcc_guide_message(g,now,&msg,0x10,info);}
static void state_msg(DccGuide *g,uint32_t now,int state,int list,unsigned index,DccGuideInfo *info){
    size_t n=begin(0x5201);add8(&n,1,(unsigned)state);
    if(list==DCC_LIST_FULL)add16(&n,13,index);else if(list==DCC_LIST_EMPTY)add(&n,13,"",0);
    send(g,now,n,info);
}
static void maneuver_msg(DccGuide *g,uint32_t now,unsigned index,unsigned type,DccGuideInfo *info){size_t n=begin(0x5202);add16(&n,1,index);add8(&n,3,type);send(g,now,n,info);}
static void guide(void){
    unsigned k;
    for(k=0;k<3;k++){
        static DccGuide g;DccGuideInfo info;unsigned ev;base=bases[k];dcc_guide_init(&g);
        /* a route with the maneuvers 0..5, the car is at 3 */
        state_msg(&g,T(0),1,DCC_LIST_ABSENT,0,&info);CHECK(info.result==DCC_OK&&info.has_state&&info.state==1&&g.route.active);
        {unsigned i;for(i=0;i<6;i++){maneuver_msg(&g,T(100+i),i,i+1,&info);CHECK(info.result==DCC_OK&&info.events==0);}}
        state_msg(&g,T(200),1,DCC_LIST_FULL,3,&info);CHECK(dcc_route_current_maneuver(&g.route)->type==4);
        CHECK(g.route.active);
        /* a state 0 in the middle of the route, 12 s: it ends, the cache stays, and when state 1 returns with the same index nothing is lost */
        state_msg(&g,T(10000),0,DCC_LIST_ABSENT,0,&info);CHECK(info.result==DCC_OK&&g.route.state==0&&g.route.active&&g.zero_index==3);
        ev=dcc_guide_tick(&g,T(13001));CHECK((ev&DCC_HOLD_ENDED)&&!g.route.active);
        CHECK(dcc_route_current_maneuver(&g.route)->type==4);
        state_msg(&g,T(22000),1,DCC_LIST_FULL,3,&info);CHECK(info.events==DCC_HOLD_CHANGED&&g.route.active&&dcc_route_current_maneuver(&g.route)->type==4);
        /* a state 0 for 30 s: forgotten (the guide wipes the route itself), the state then 1 again shows an empty cache */
        state_msg(&g,T(30000),0,DCC_LIST_ABSENT,0,&info);
        ev=dcc_guide_tick(&g,T(59999));CHECK(!(ev&DCC_HOLD_FORGET)&&dcc_route_current_maneuver(&g.route));
        ev=dcc_guide_tick(&g,T(60000));CHECK((ev&DCC_HOLD_FORGET)&&!dcc_route_current_maneuver(&g.route)&&g.route.current_index==-1&&g.route.state==0&&!g.route.active);
        state_msg(&g,T(61000),1,DCC_LIST_FULL,0,&info);CHECK(g.route.active&&!dcc_route_current_maneuver(&g.route));
        /* a message that comes after the forget is due, before a tick: forget first, then apply; what it brings is kept */
        dcc_guide_init(&g);state_msg(&g,T(0),1,DCC_LIST_ABSENT,0,&info);maneuver_msg(&g,T(10),0,9,&info);state_msg(&g,T(100),0,DCC_LIST_ABSENT,0,&info);
        state_msg(&g,T(100+30000),0,DCC_LIST_ABSENT,0,&info);CHECK(info.events&DCC_HOLD_FORGET&&!g.hold.known&&!dcc_route_current_maneuver(&g.route));
        maneuver_msg(&g,T(100+30100),4,5,&info);state_msg(&g,T(100+30200),1,DCC_LIST_FULL,4,&info);CHECK(dcc_route_current_maneuver(&g.route)&&dcc_route_current_maneuver(&g.route)->type==5&&g.route.active);
        /* a new route: state 0 for 5 s while the car was at maneuver 3, then state 1 with index 0 */
        dcc_guide_init(&g);state_msg(&g,T(0),1,DCC_LIST_ABSENT,0,&info);
        {unsigned i;for(i=0;i<5;i++)maneuver_msg(&g,T(10+i),i,10+i,&info);}
        state_msg(&g,T(100),1,DCC_LIST_FULL,3,&info);
        state_msg(&g,T(1000),0,DCC_LIST_ABSENT,0,&info);
        maneuver_msg(&g,T(2000),0,20,&info);   /* the new route's first maneuver arrives during the pause */
        state_msg(&g,T(6000),3,DCC_LIST_ABSENT,0,&info);CHECK(g.awaiting);
        state_msg(&g,T(7000),1,DCC_LIST_FULL,0,&info);CHECK((info.events&DCC_GUIDE_NEW_ROUTE)&&g.route.active);
        {const DccRouteManeuver *m=dcc_route_current_maneuver(&g.route);unsigned i,valid=0;CHECK(m&&m->type==20);for(i=0;i<DCC_ROUTE_CACHE;i++)valid+=(unsigned)g.route.maneuvers[i].valid;CHECK(valid==1);}   /* only the new one is left */
        /* ... but the same pause and the same index (a flicker) drops nothing */
        dcc_guide_init(&g);state_msg(&g,T(0),1,DCC_LIST_ABSENT,0,&info);
        {unsigned i;for(i=0;i<5;i++)maneuver_msg(&g,T(10+i),i,10+i,&info);}
        state_msg(&g,T(100),1,DCC_LIST_FULL,3,&info);state_msg(&g,T(1000),0,DCC_LIST_ABSENT,0,&info);state_msg(&g,T(2000),1,DCC_LIST_FULL,3,&info);
        CHECK(!(info.events&DCC_GUIDE_NEW_ROUTE)&&dcc_route_current_maneuver(&g.route)->type==13);
        {unsigned i,valid=0;for(i=0;i<DCC_ROUTE_CACHE;i++)valid+=(unsigned)g.route.maneuvers[i].valid;CHECK(valid==5);}
        /* index 0 again, but the car was still at maneuver 0 before the pause (a route that just started): nothing to drop */
        dcc_guide_init(&g);state_msg(&g,T(0),1,DCC_LIST_FULL,0,&info);maneuver_msg(&g,T(10),0,7,&info);state_msg(&g,T(100),0,DCC_LIST_ABSENT,0,&info);state_msg(&g,T(2000),1,DCC_LIST_FULL,0,&info);
        CHECK(!(info.events&DCC_GUIDE_NEW_ROUTE)&&dcc_route_current_maneuver(&g.route)->type==7);
        /* other kinds of message: a 0x5202 is no sign of life and never moves the verdict */
        dcc_guide_init(&g);state_msg(&g,T(0),1,DCC_LIST_ABSENT,0,&info);maneuver_msg(&g,T(40000),0,1,&info);CHECK(g.route.active);
        ev=dcc_guide_tick(&g,T(45001));CHECK(ev&DCC_HOLD_HIDDEN);
        maneuver_msg(&g,T(46000),1,1,&info);CHECK(!g.route.active&&info.events==0);
        /* a refused message (other component) changes nothing, not even the verdict's clock */
        {size_t n=begin(0x5201);add16(&n,0,9);add8(&n,1,1);send(&g,T(47000),n,&info);CHECK(info.result==DCC_UNSUPPORTED&&!g.route.active);}
        /* a bad state value is skipped: the message is a sign of life with the old state */
        {size_t n=begin(0x5201);add8(&n,1,9);send(&g,T(48000),n,&info);CHECK(info.result==DCC_OK&&info.ignored==1&&g.route.state==1&&g.route.active);}
    }
    puts("PASS guide: flicker keeps the cache, 30 s of state 0 forgets, a new route (index back to 0) drops only the old maneuvers, refusals change nothing");
}
int main(void){constants();hide_by_silence();state_zero();other_states();clock_behaviour();empty_list();guide();puts("HOLD TESTS PASSED");return 0;}
