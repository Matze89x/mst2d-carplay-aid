/* Regression test of the failure of the first vehicle test: with the old relay the arrow type and angle were lost after about 5 s without a 0x5201,
 * because the idle loop cleared the whole route (and the phone sends the maneuver only once per index). The SYNTHETIC replay of the shape of that
 * drive (fixture_beta19.h: same message kinds, states, fields and gaps, invented names and numbers) is fed through the stock log reader, the route
 * model and the verdict (dcc_hold.h) with a simulated clock that ticks every 100 ms like the relay. It must hold the arrow through every gap. */
#include "dcc_hold.h"
#include "dcc_log.h"
#include "fixture_beta19.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#x);exit(1);}}while(0)

typedef struct {
    DccGuide g;DccLogReader reader;
    uint32_t start,now;unsigned nr,hidden,ended,forgotten,new_route,ignored,applied,refused;
    int expect_active,learned;
} Run;

/* what is true after message nr has been applied */
static int active_after(unsigned nr){return nr>=7&&nr!=10;}   /* AID2 build: state 6 (nr 7, 20 to 25) is shown, the two zeros behind nr 7 are within the hold time */
static void check_maneuver(const Run *r){
    const DccRouteManeuver *m=dcc_route_current_maneuver(&r->g.route);
    if(!r->learned)return;
    CHECK(m&&m->type==B19_TYPE&&m->angle==B19_ANGLE&&m->step_m==B19_STEP&&m->junction==0&&m->left_hand==0);
    CHECK(!strcmp(m->street,B19_AFTER));
}
static void note(Run *r,unsigned events){
    if(events&DCC_HOLD_HIDDEN)r->hidden++;
    if(events&DCC_HOLD_ENDED)r->ended++;
    if(events&DCC_HOLD_FORGET)r->forgotten++;
    if(events&DCC_GUIDE_NEW_ROUTE)r->new_route++;
}
static void on_message(void *context,const DccMessage *m){
    Run *r=(Run *)context;DccGuideInfo info;
    if(m->id==0x5200)return;   /* our own request, printed by the driver too */
    dcc_guide_message(&r->g,r->now,m,0x10,&info);
    CHECK(info.result==DCC_OK);r->applied++;r->ignored+=info.ignored;note(r,info.events);
}
static void tick_to(Run *r,uint32_t t){   /* the relay's idle loop: every 100 ms, the verdict must not move without a reason */
    uint32_t at=r->now-r->start;
    while(at+100<=t){
        at+=100;r->now=r->start+at;note(r,dcc_guide_tick(&r->g,r->now));
        CHECK(r->g.route.active==r->expect_active);check_maneuver(r);
    }
    r->now=r->start+t;note(r,dcc_guide_tick(&r->g,r->now));
    CHECK(r->g.route.active==r->expect_active);check_maneuver(r);
}
static void feed(Run *r,const char *text,size_t length,size_t chunk){
    size_t at=0,messages;
    while(at<length){size_t n=length-at<chunk?length-at:chunk;CHECK(dcc_log_feed(&r->reader,text+at,n,on_message,r,&messages)==DCC_OK);at+=n;}
}
static const char decoy[]="    (n=  85)[FFFB] LocationInformation:\n        (n=  79)[    0] NMEASentence: SYNTHETIC\n)\nTID08 SEND(    37): PKT(n=22   HDR[FF 5A 00 16 40 73 6D 01 70] --?-- [msgid=5200] CTRL[40 40 00 0C 52 00 00 06 00 00 00 10] CKSUM[0C] )\n";
static void play(Run *r,uint32_t start,size_t chunk,char *snapshot,size_t cap){
    unsigned nr;char line[700];size_t used=0;
    memset(r,0,sizeof(*r));dcc_guide_init(&r->g);dcc_log_init(&r->reader);r->start=start;r->now=start;
    dcc_guide_tick(&r->g,start);
    for(nr=1;nr<=B19_MESSAGES;nr++){
        size_t length;const DccRouteManeuver *m;
        tick_to(r,b19_time[nr-1]);
        feed(r,decoy,sizeof(decoy)-1,chunk);
        length=b19_line(nr,line);feed(r,line,length,chunk);
        CHECK(r->applied==nr);
        r->expect_active=active_after(nr);
        CHECK(r->g.route.active==r->expect_active);
        if(nr==11){CHECK(r->g.route.remaining_s==-1&&r->g.route.eta_s==-1&&r->g.route.destination_m==B19_DEST);}   /* 0 seconds and an ETA of "now", the (older) route length is known but THIS message names none: not known, not a real 0 */
        if(nr==12){CHECK(r->g.route.remaining_s==B19_RTT&&r->g.route.destination_m==B19_DEST&&r->g.route.eta_s==(int64_t)B19_ETA_BASE+12+B19_RTT);}
        m=dcc_route_current_maneuver(&r->g.route);
        if(nr==13||nr==14)CHECK(!m);                     /* cached, but no list named it yet */
        if(nr==15)r->learned=1;
        check_maneuver(r);
        if(nr==25)CHECK(r->g.route.state==6&&r->g.route.active&&r->g.route.current_index==0);   /* the second maneuver is cached, the first still current */
        if(nr==26)CHECK(r->g.route.current_index==1&&r->g.route.active);
    }
    CHECK(r->hidden==0&&r->ended==0&&r->forgotten==0&&r->new_route==0&&r->ignored==0);   /* nothing was hidden, ended or forgotten on the way */
    CHECK(dcc_route_snapshot(&r->g.route,snapshot,cap,&used)==DCC_OK);snapshot[used]=0;
    used=0;
}
static void silence_after_the_end(Run *r){
    const DccRouteManeuver *m;uint8_t b[192];DccMessage msg;size_t n;DccGuideInfo info;uint32_t end=b19_time[B19_MESSAGES-1];
    tick_to(r,end+44000);CHECK(r->g.route.active&&r->hidden==0);
    tick_to(r,end+45000);CHECK(r->g.route.active&&r->hidden==0);            /* exactly the limit: still shown */
    r->expect_active=0;tick_to(r,end+45100);CHECK(!r->g.route.active&&r->hidden==1);
    tick_to(r,end+3600000);CHECK(!r->g.route.active&&r->hidden==1&&r->forgotten==0);   /* an hour of silence: hidden once, nothing forgotten */
    m=dcc_route_current_maneuver(&r->g.route);CHECK(m&&m->type==B19_TYPE);   /* silence never clears the cache */
    n=b19_frame(32,b);CHECK(dcc_decode(b,n,&msg)==DCC_OK);r->now=r->start+end+3600500;
    dcc_guide_message(&r->g,r->now,&msg,0x10,&info);CHECK(info.result==DCC_OK&&r->g.route.active);   /* the next 0x5201 shows it again, arrow intact */
    r->expect_active=1;r->learned=1;check_maneuver(r);
}
int main(void){
    static Run run;static char snapshots[6][1500];
    const uint32_t starts[2]={0,0xFFFFFFFFu-20000u};const size_t chunks[3]={2048,7,1};unsigned s,c,k=0;
    for(s=0;s<2;s++)for(c=0;c<3;c++){
        play(&run,starts[s],chunks[c],snapshots[k],sizeof(snapshots[k]));
        CHECK(strstr(snapshots[k],"active=1\nstate=1\ntype=1\nangle=-90\nlht=0\nroads=\ndist=840\nstep=840\nstreet=Teststra\xC3\x9F" "e\nafter=T-99\nrtt=1020\ndest=14000\n"));
        CHECK(strstr(snapshots[k],"\nmstate=1\njunction=0\nlanes=0\n"));
        CHECK(strstr(snapshots[k],"eta=1700001052\n"));
        if(k)CHECK(!strcmp(snapshots[k],snapshots[0]));   /* split of the stream and wrap of the clock change nothing */
        silence_after_the_end(&run);
        k++;
    }
    puts("PASS synthetic replay of the first vehicle drive: the arrow survives every gap, 9.2 s of silence included, and 45 s hide it only");
    puts("BETA19 REGRESSION TESTS PASSED");
    return 0;
}
