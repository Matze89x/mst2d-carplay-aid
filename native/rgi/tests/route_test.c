#include "dcc_route.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#x);exit(1);}}while(0)
static void w16(uint8_t *p,unsigned value){p[0]=(uint8_t)(value>>8);p[1]=(uint8_t)value;}
static size_t begin(uint8_t *b,unsigned id){b[0]=b[1]=0x40;w16(b+4,id);return 6;}
static void add(uint8_t *b,size_t *n,unsigned id,const void *value,size_t bytes){w16(b+*n,(unsigned)bytes+4);w16(b+*n+2,id);if(bytes)memcpy(b+*n+4,value,bytes);*n+=bytes+4;}
static void done(uint8_t *b,size_t n){w16(b+2,(unsigned)n);}
static void add8(uint8_t *b,size_t *n,unsigned id,unsigned v){uint8_t x=(uint8_t)v;add(b,n,id,&x,1);}
static void add16(uint8_t *b,size_t *n,unsigned id,unsigned v){uint8_t x[2];w16(x,v);add(b,n,id,x,2);}
static void add32(uint8_t *b,size_t *n,unsigned id,uint32_t v){uint8_t x[4]={(uint8_t)(v>>24),(uint8_t)(v>>16),(uint8_t)(v>>8),(uint8_t)v};add(b,n,id,x,4);}
static void add64(uint8_t *b,size_t *n,unsigned id,uint64_t v){uint8_t x[8];int i;for(i=0;i<8;i++)x[i]=(uint8_t)(v>>(56-8*i));add(b,n,id,x,8);}
static DccResult decode_apply(DccRoute *r,uint8_t *b,size_t n,unsigned *ignored){DccMessage m;DccResult x=dcc_decode(b,n,&m);return x?x:dcc_route_apply_ex(r,&m,0x10,ignored);}
static DccResult apply(DccRoute *r,uint8_t *b,size_t n){return decode_apply(r,b,n,NULL);}
static char *snap(const DccRoute *r,char *text,size_t cap){size_t used=0;CHECK(dcc_route_snapshot(r,text,cap,&used)==DCC_OK);text[used]=0;return text;}

static void route_and_maneuver(void){
    uint8_t b[512],roads[4]={0xff,0xa6,0,0},indices[2]={0,7};
    DccRoute r,copy;const DccRouteManeuver *m;size_t n=begin(b,0x5202);unsigned ignored=0;char text[2048];dcc_route_init(&r);
    CHECK(r.state==0&&r.maneuver_state==-1&&r.eta_s==-1&&r.remaining_s==-1&&r.current_index==-1&&!r.active);
    add16(b,&n,1,7);add8(b,&n,3,2);add(b,&n,4,"Broadway",8);add32(b,&n,5,1000);add8(b,&n,8,0);add8(b,&n,9,1);add(b,&n,10,roads,4);add16(b,&n,11,90);done(b,n);
    CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==0);
    n=begin(b,0x5201);add8(b,&n,1,1);add8(b,&n,2,2);add(b,&n,3,"Main St",7);add64(b,&n,5,1700000900u);add64(b,&n,6,900);add32(b,&n,7,12000);add32(b,&n,10,500);add(b,&n,13,indices,2);done(b,n);
    CHECK(apply(&r,b,n)==DCC_OK);
    m=dcc_route_current_maneuver(&r);
    CHECK(r.state==1&&r.maneuver_state==2&&r.distance_m==500&&r.remaining_s==900&&r.destination_m==12000&&r.eta_s==1700000900);
    CHECK(!r.active);   /* applying a message never decides whether the guidance is shown */
    CHECK(!strcmp(r.road,"Main St")&&m&&m->index==7&&m->type==2&&!strcmp(m->street,"Broadway")&&m->step_m==1000&&m->angle==90&&m->junction==1);
    CHECK(m->road_count==2&&m->roads[0]==-90&&m->roads[1]==0);
    r.active=1;
    CHECK(!strcmp(snap(&r,text,sizeof(text)),"active=1\nstate=1\ntype=2\nangle=90\nlht=0\nroads=-90,0\ndist=500\nstep=1000\nstreet=Main St\nafter=Broadway\nrtt=900\ndest=12000\neta=1700000900\nmstate=2\njunction=1\nlanes=0\n"));
    /* AID2: the instruction text, left out when it is the street itself */
    n=begin(b,0x5202);add16(b,&n,1,7);add(b,&n,2,"Broadway",8);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&!strstr(snap(&r,text,sizeof(text)),"say="));
    n=begin(b,0x5202);add16(b,&n,1,7);add(b,&n,2,"Turn right\tonto Broadway",24);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&strstr(snap(&r,text,sizeof(text)),"\nafter=Broadway\n")&&strstr(text,"\njunction=1\nsay=Turn right onto Broadway\nlanes=0\n"));
    r.active=0;CHECK(!strcmp(snap(&r,text,sizeof(text)),"active=0\nstate=1\n"));
    n=begin(b,0x5201);add(b,&n,3,"",0);add(b,&n,13,"",0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&r.current_index==7&&!strcmp(r.road,"Main St"));
    /* a message without the maneuver index is a real error: refused, nothing changed */
    copy=r;n=begin(b,0x5202);add8(b,&n,3,1);done(b,n);CHECK(apply(&r,b,n)==DCC_FIELD&&!memcmp(&r,&copy,sizeof(r)));
    /* a second 0x5202 for a cached index adds to it: what it does not carry stays */
    n=begin(b,0x5202);add16(b,&n,1,7);add32(b,&n,5,700);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);m=dcc_route_current_maneuver(&r);CHECK(m->step_m==700&&m->type==2&&m->road_count==2);
    puts("PASS route model: fields, state kept, snapshot lines, atomic refusal");
}
/* AID2 build: values as the car log shows them for Apple Maps (state 6, start entry, 0..6 m) and Google Maps (start entry and first turn, 50 m to both) */
static void start_entry_is_skipped(void){
    uint8_t b[256],pair[4]={0,0,0,1},far[4]={0,0,0,3},one[2]={0,0},second[4]={0,1,0,2};DccRoute r;size_t n;char text[1024];
    dcc_route_init(&r);r.active=1;
    n=begin(b,0x5201);add8(b,&n,1,6);add32(b,&n,7,4205);add32(b,&n,10,0);add(b,&n,13,pair,4);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&r.current_index==0&&r.next_index==1);
    CHECK(!dcc_route_current_maneuver(&r));
    n=begin(b,0x5202);add16(b,&n,1,0);add8(b,&n,3,11);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    CHECK(dcc_route_current_maneuver(&r)->type==11&&strstr(snap(&r,text,sizeof(text)),"state=1\ntype=11\n")&&strstr(text,"\ndist=0\n"));   /* nothing known behind it yet */
    n=begin(b,0x5202);add16(b,&n,1,1);add8(b,&n,3,2);add(b,&n,4,"Broadway",8);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    CHECK(dcc_route_current_maneuver(&r)->type==2&&strstr(snap(&r,text,sizeof(text)),"state=1\ntype=2\n")&&strstr(text,"\ndist=-1\n")&&strstr(text,"\nafter=Broadway\n"));
    n=begin(b,0x5201);add8(b,&n,1,1);add32(b,&n,10,50);add(b,&n,13,one,2);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&r.next_index==-1);   /* only one entry in the list: the next index */
    CHECK(dcc_route_current_maneuver(&r)->type==2&&strstr(snap(&r,text,sizeof(text)),"\ndist=50\n"));
    n=begin(b,0x5202);add16(b,&n,1,3);add8(b,&n,3,1);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    n=begin(b,0x5201);add(b,&n,13,far,4);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&dcc_route_current_maneuver(&r)->type==1);   /* the list decides, not the number */
    n=begin(b,0x5201);add32(b,&n,10,5);add(b,&n,13,second,4);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&dcc_route_current_maneuver(&r)->type==2&&strstr(snap(&r,text,sizeof(text)),"\ndist=5\n"));   /* an ordinary entry is shown as it is */
    r.active=0;r.state=6;CHECK(!strcmp(snap(&r,text,sizeof(text)),"active=0\nstate=6\n"));
    puts("PASS start entry: the maneuver behind it is shown, metres to the start point are not");
}
static void state_zero_and_placeholders(void){
    uint8_t b[256];DccRoute r;size_t n;char text[1024];
    dcc_route_init(&r);
    n=begin(b,0x5201);add8(b,&n,1,1);add64(b,&n,5,1700000000u);add64(b,&n,6,0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    CHECK(r.remaining_s==-1&&r.eta_s==-1);   /* 0 s and an ETA of "now" before a distance is known: not known */
    n=begin(b,0x5201);add8(b,&n,1,1);add64(b,&n,5,1700000900u);add64(b,&n,6,900);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    CHECK(r.remaining_s==900&&r.eta_s==-1);   /* no distance yet: the ETA is not kept */
    n=begin(b,0x5201);add32(b,&n,7,12000);add64(b,&n,5,1700000905u);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);CHECK(r.eta_s==1700000905);
    /* 0 s is judged by the SAME message: the distance of the route is known from an EARLIER message here, but this one names none, so it is not known */
    n=begin(b,0x5201);add64(b,&n,6,0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);CHECK(r.remaining_s==-1&&r.eta_s==-1&&r.destination_m==12000);
    n=begin(b,0x5201);add64(b,&n,5,1700000910u);add64(b,&n,6,0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);CHECK(r.remaining_s==-1&&r.eta_s==-1);   /* with an ETA of "now": the same */
    n=begin(b,0x5201);add64(b,&n,6,0);add32(b,&n,7,0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);CHECK(r.remaining_s==-1&&r.destination_m==0);   /* a distance of 0 is no distance above 0 */
    n=begin(b,0x5201);add64(b,&n,6,0);add32(b,&n,7,12000);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);CHECK(r.remaining_s==0&&r.eta_s==-1&&r.destination_m==12000);   /* 0 s with a distance above 0 in the message: a real 0, and then there is no ETA to speak of */
    n=begin(b,0x5201);add64(b,&n,6,300);add64(b,&n,5,0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);CHECK(r.remaining_s==300&&r.eta_s==-1);   /* an ETA of 0 is no ETA */
    /* state 0 clears nothing: route, caches and values stay, only the state changes (the time logic decides what that means) */
    n=begin(b,0x5202);add16(b,&n,1,2);add8(b,&n,3,5);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    n=begin(b,0x5201);add8(b,&n,1,0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    CHECK(r.state==0&&r.remaining_s==300&&r.destination_m==12000&&r.maneuvers[0].valid);
    r.active=1;snap(&r,text,sizeof(text));CHECK(strstr(text,"state=0\n")&&strstr(text,"rtt=300\n")&&strstr(text,"dest=12000\n"));
    puts("PASS state 0 keeps everything; 0 s without a distance and an ETA without both are not known");
}
static void tolerance(void){
    uint8_t b[512],big[300],indices[2]={0,0};DccRoute r,copy;size_t n;unsigned ignored;DccMessage m;char text[1024];
    dcc_route_init(&r);memset(big,'x',sizeof(big));
    n=begin(b,0x5201);add8(b,&n,1,1);add16(b,&n,13,0);add32(b,&n,10,100);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    n=begin(b,0x5202);add16(b,&n,1,0);add8(b,&n,3,2);add32(b,&n,5,100);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    /* state above 6: the field is skipped, the rest of the message is used */
    ignored=0;n=begin(b,0x5201);add8(b,&n,1,9);add32(b,&n,10,250);done(b,n);CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==1&&r.state==1&&r.distance_m==250);
    /* a field id of no known profile, an id known but of no use here (4 destination name) */
    ignored=0;n=begin(b,0x5201);add(b,&n,0x7777,"\1\2",2);add(b,&n,4,"Somewhere",9);add32(b,&n,10,240);done(b,n);CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==1&&r.distance_m==240);
    /* numbers too big for the state file (and for the HMI): 0xFFFFFFFF distance, 2^40 seconds, a lane switch of 5 */
    ignored=0;n=begin(b,0x5201);add32(b,&n,10,0xFFFFFFFFu);add32(b,&n,7,0xFFFFFFFFu);add64(b,&n,6,(uint64_t)1<<40);add8(b,&n,18,5);done(b,n);
    CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==4&&r.distance_m==240&&r.destination_m==-1&&r.remaining_s==-1&&!r.show_lanes);
    ignored=0;n=begin(b,0x5201);add64(b,&n,5,(uint64_t)99999999999ull+1);done(b,n);CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==1&&r.eta_s==-1);
    ignored=0;n=begin(b,0x5201);add64(b,&n,5,99999999999ull);add64(b,&n,6,60);add32(b,&n,7,100);done(b,n);CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==0&&r.eta_s==99999999999LL);
    /* a street that does not fit keeps the old one */
    n=begin(b,0x5201);add(b,&n,3,"Short Rd",8);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    ignored=0;n=begin(b,0x5201);add(b,&n,3,big,sizeof(big));done(b,n);CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==1&&!strcmp(r.road,"Short Rd"));
    /* 0x5202: type 54, driving side 2, junction 2: three skipped fields, the valid ones (step, angle) used */
    ignored=0;n=begin(b,0x5202);add16(b,&n,1,0);add8(b,&n,3,54);add8(b,&n,8,2);add8(b,&n,9,2);add32(b,&n,5,333);add16(b,&n,11,(unsigned)(uint16_t)(int16_t)-45);done(b,n);
    CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==3&&r.maneuvers[0].type==2&&r.maneuvers[0].step_m==333&&r.maneuvers[0].angle==-45&&r.maneuvers[0].left_hand==0&&r.maneuvers[0].junction==-1);
    /* 20 side street angles and one the HMI would refuse (above +-1000): 16 are kept, the overflow counts once, the exit angle above 1000 is skipped */
    {uint8_t roads[42];unsigned i;for(i=0;i<21;i++)w16(roads+2*i,i<20?i*3u:0x7fffu);
     ignored=0;n=begin(b,0x5202);add16(b,&n,1,0);add(b,&n,10,roads,sizeof(roads));add16(b,&n,11,0x7fff);done(b,n);
     CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&r.maneuvers[0].road_count==16&&r.maneuvers[0].roads[15]==45&&ignored==2&&r.maneuvers[0].angle==-45);}
    /* lanes: status 7 is shown as "not recommended", an angle of 5000 is skipped, a highlight of 1000 (none) is kept */
    {uint8_t inner[64],lane[2]={0,1},position[2]={0,0},angles[4]={0,45,0x13,0x88},highlight[2]={3,0xe8};size_t p=0;
     add(inner,&p,0,position,2);add8(inner,&p,1,7);add(inner,&p,2,angles,4);add(inner,&p,3,highlight,2);
     ignored=0;n=begin(b,0x5204);add(b,&n,1,lane,2);add(b,&n,2,inner,p);done(b,n);CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==2);
     CHECK(r.lane_sets[0].valid&&r.lane_sets[0].count==1&&r.lane_sets[0].lanes[0].status==0&&r.lane_sets[0].lanes[0].angle_count==1&&r.lane_sets[0].lanes[0].angles[0]==45&&r.lane_sets[0].lanes[0].highlight==1000);}
    /* what stays an error: widths and frames are refused by the decoder before the model is touched */
    copy=r;n=begin(b,0x5201);add16(b,&n,1,1);done(b,n);CHECK(dcc_decode(b,n,&m)==DCC_FIELD);
    n=begin(b,0x5201);add8(b,&n,1,1);add8(b,&n,1,1);done(b,n);CHECK(dcc_decode(b,n,&m)==DCC_DUPLICATE);
    n=begin(b,0x5202);add8(b,&n,3,1);done(b,n);CHECK(apply(&r,b,n)==DCC_FIELD);   /* no maneuver index: nothing to attach it to */
    CHECK(!memcmp(&r,&copy,sizeof(r)));
    (void)indices;(void)text;
    puts("PASS out-of-range values and unknown ids skip the field only (counted), frame errors still refuse atomically");
}
static void lanes_and_addressing(void){
    uint8_t b[512],inner[128],lane_index[2]={0,3},show=1,angles[4]={0xff,0xa6,0,0},highlight[2]={0,0};
    DccRoute r,copy;const DccRouteLaneSet *set;size_t n,p=0;char text[1024];dcc_route_init(&r);
    /* three lanes (status 0, 1, 2), the window arrives BEFORE the 0x5201 that makes it current; nested angles, one with a highlight */
    n=begin(b,0x5204);add16(b,&n,1,3);
    p=0;add16(inner,&p,0,0);add8(inner,&p,1,0);add(b,&n,2,inner,p);
    p=0;add16(inner,&p,0,1);add8(inner,&p,1,1);add(inner,&p,2,angles,4);add(b,&n,2,inner,p);
    p=0;add16(inner,&p,0,2);add8(inner,&p,1,2);add(inner,&p,2,angles+2,2);add(inner,&p,3,highlight,2);add(b,&n,2,inner,p);done(b,n);
    CHECK(apply(&r,b,n)==DCC_OK);CHECK(!dcc_route_current_lanes(&r));
    n=begin(b,0x5201);add8(b,&n,1,1);add(b,&n,16,lane_index,2);add8(b,&n,18,show);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    set=dcc_route_current_lanes(&r);CHECK(set&&set->count==3&&set->lanes[0].status==0&&set->lanes[1].status==1&&set->lanes[2].status==2);
    CHECK(set->lanes[1].angle_count==2&&set->lanes[1].angles[0]==-90&&set->lanes[1].angles[1]==0&&set->lanes[2].angle_count==1&&set->lanes[2].highlight==0&&set->lanes[0].highlight==1000);
    r.active=1;snap(&r,text,sizeof(text));CHECK(strstr(text,"lanes=3\nlane0=0,0,1000\nlane1=1,1,1000,-90,0\nlane2=2,2,0,0\n"));
    /* the window is replaced as a whole by a new one of the same index */
    n=begin(b,0x5204);add16(b,&n,1,3);p=0;add16(inner,&p,0,0);add8(inner,&p,1,2);add(b,&n,2,inner,p);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);set=dcc_route_current_lanes(&r);CHECK(set&&set->count==1&&set->lanes[0].status==2);
    /* addressing: a repeated id 0, an array of several components, only foreign components */
    copy=r;n=begin(b,0x5201);add16(b,&n,0,9);add16(b,&n,0,0x10);add32(b,&n,10,77);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&r.distance_m==77);
    n=begin(b,0x5201);add(b,&n,0,"\0\7\0\x10",4);add32(b,&n,10,78);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&r.distance_m==78);
    n=begin(b,0x5201);add16(b,&n,0,9);add16(b,&n,0,8);add32(b,&n,10,5);done(b,n);CHECK(apply(&r,b,n)==DCC_UNSUPPORTED&&r.distance_m==78);
    n=begin(b,0x5201);add(b,&n,0,"\0\7\0\x08",4);add32(b,&n,10,5);done(b,n);CHECK(apply(&r,b,n)==DCC_UNSUPPORTED&&r.distance_m==78);
    n=begin(b,0x5201);add32(b,&n,10,79);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&r.distance_m==79);   /* no id 0 at all: for everybody */
    (void)copy;
    puts("PASS lanes (window before 0x5201, nested angles, status 0..2, replacement) and component addressing incl. repeated ids");
}
static int valid_slots(const DccRoute *r,int maneuvers){
    unsigned i;int n=0;
    for(i=0;i<DCC_ROUTE_CACHE;i++)n+=maneuvers?r->maneuvers[i].valid:r->lane_sets[i].valid;
    return n;
}
static void caches(void){
    uint8_t b[256],inner[16];DccRoute r;size_t n,p;int i;
    CHECK(DCC_ROUTE_CACHE>=16);
    dcc_route_init(&r);
    for(i=0;i<16;i++){n=begin(b,0x5202);add16(b,&n,1,(unsigned)i);add8(b,&n,3,(unsigned)(i%50));done(b,n);CHECK(apply(&r,b,n)==DCC_OK);}
    CHECK(valid_slots(&r,1)==16);for(i=0;i<16;i++){int found=0;unsigned k;for(k=0;k<16;k++)if(r.maneuvers[k].valid&&r.maneuvers[k].index==i&&r.maneuvers[k].type==i%50)found=1;CHECK(found);}   /* a long route: 16 maneuvers, all kept */
    /* the current one (index 3) is never pushed out, however many come after it */
    n=begin(b,0x5201);add8(b,&n,1,1);add16(b,&n,13,3);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    for(i=16;i<80;i++){n=begin(b,0x5202);add16(b,&n,1,(unsigned)i);add8(b,&n,3,2);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);}
    CHECK(valid_slots(&r,1)==16&&dcc_route_current_maneuver(&r)&&dcc_route_current_maneuver(&r)->index==3&&dcc_route_current_maneuver(&r)->type==3);
    {int newest=0;unsigned k;for(k=0;k<16;k++)if(r.maneuvers[k].index==79)newest=1;CHECK(newest);}
    /* the same for the lane windows */
    for(i=0;i<40;i++){n=begin(b,0x5204);add16(b,&n,1,(unsigned)i);p=0;add16(inner,&p,0,0);add8(inner,&p,1,1);add(b,&n,2,inner,p);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);if(i==4){n=begin(b,0x5201);add16(b,&n,16,4);add8(b,&n,18,1);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);}}
    CHECK(valid_slots(&r,0)==16&&dcc_route_current_lanes(&r)&&dcc_route_current_lanes(&r)->index==4);
    /* seq and dcc_route_drop_older: only what was stored before the mark goes */
    {unsigned mark;dcc_route_init(&r);
     for(i=0;i<4;i++){n=begin(b,0x5202);add16(b,&n,1,(unsigned)i);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);}
     n=begin(b,0x5204);add16(b,&n,1,0);p=0;add16(inner,&p,0,0);add8(inner,&p,1,1);add(b,&n,2,inner,p);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
     mark=r.seq;CHECK(mark==5);
     for(i=10;i<12;i++){n=begin(b,0x5202);add16(b,&n,1,(unsigned)i);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);}
     n=begin(b,0x5202);add16(b,&n,1,2);add8(b,&n,3,4);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);   /* an update of an old index counts as new */
     dcc_route_drop_older(&r,mark);CHECK(valid_slots(&r,1)==3&&valid_slots(&r,0)==0);
     for(i=0;i<16;i++)if(r.maneuvers[i].valid)CHECK(r.maneuvers[i].index==10||r.maneuvers[i].index==11||r.maneuvers[i].index==2);}
    puts("PASS caches of 16: long route kept, current maneuver and lane window protected, drop_older by sequence");
}
static int in_range(const char *line,const char *key,long low,long high){
    size_t k=strlen(key);long v;char *end;
    if(strncmp(line,key,k)||line[k]!='=')return -1;
    v=strtol(line+k+1,&end,10);
    if(end==line+k+1||*end!='\n')return 0;
    return v>=low&&v<=high;
}
/* what the HMI reader accepts in a snapshot (ranges of Snapshot.parse plus the contract of the state file) */
static void check_domain(const char *text){
    const char *p=text;int lanes=-1;
    while(*p){
        const char *e=strchr(p,'\n');char line[600];size_t l;
        CHECK(e);l=(size_t)(e-p);CHECK(l<sizeof(line));memcpy(line,p,l);line[l]='\n';line[l+1]=0;
        if(!strncmp(line,"active=",7))CHECK(in_range(line,"active",0,1)==1);
        else if(!strncmp(line,"state=",6))CHECK(in_range(line,"state",0,6)==1);
        else if(!strncmp(line,"type=",5))CHECK(in_range(line,"type",-1,53)==1);
        else if(!strncmp(line,"angle=",6))CHECK(in_range(line,"angle",-1000,1000)==1);
        else if(!strncmp(line,"lht=",4))CHECK(in_range(line,"lht",0,1)==1);
        else if(!strncmp(line,"dist=",5))CHECK(in_range(line,"dist",-1,2147483647L)==1);
        else if(!strncmp(line,"step=",5))CHECK(in_range(line,"step",0,2147483647L)==1);
        else if(!strncmp(line,"rtt=",4))CHECK(in_range(line,"rtt",-1,2147483647L)==1);
        else if(!strncmp(line,"dest=",5))CHECK(in_range(line,"dest",-1,2147483647L)==1);
        else if(!strncmp(line,"eta=",4))CHECK(in_range(line,"eta",-1,99999999999L)==1);
        else if(!strncmp(line,"mstate=",7))CHECK(in_range(line,"mstate",-1,255)==1);
        else if(!strncmp(line,"junction=",9))CHECK(in_range(line,"junction",-1,1)==1);
        else if(!strncmp(line,"lanes=",6)){CHECK(in_range(line,"lanes",0,8)==1);lanes=atoi(line+6);}
        else if(!strncmp(line,"roads=",6)){const char *c=line+6;int count=0;while(*c!='\n'){char *end;long v=strtol(c,&end,10);CHECK(end!=c&&v>=-1000&&v<=1000);count++;c=end;if(*c==',')c++;}CHECK(count<=16);}
        else if(!strncmp(line,"lane",4)){CHECK(line[4]>='0'&&line[4]<='7'&&line[5]=='=');}
        else if(!strncmp(line,"apprg=",6))CHECK(in_range(line,"apprg",0,1)==1);   /* 0.5.2.19 */
        else if(!strncmp(line,"app=",4)){const char *c=line+4;size_t len=0;for(;*c!='\n';c++,len++)CHECK((*c>='A'&&*c<='Z')||(*c>='a'&&*c<='z')||(*c>='0'&&*c<='9')||*c==' '||*c=='.'||*c=='-'||*c=='_');CHECK(len>=1&&len<=31);}
        else CHECK(!strncmp(line,"street=",7)||!strncmp(line,"after=",6)||!strncmp(line,"say=",4));
        p=e+1;
    }
    (void)lanes;
}
/* random damage to valid frames: whatever happens, the route stays whole, a refusal changes nothing, and the snapshot stays inside what the HMI reads */
static void fuzz(void){
    static uint8_t seedset[6][256];static size_t seedlen[6];
    static DccRoute r,before;uint8_t b[256];uint8_t inner[32];size_t n,p,k,i,j;uint32_t seed=0x2468ace1u;unsigned ok=0,refused=0;char text[4096];size_t used;DccMessage m;
    n=begin(seedset[0],0x5201);add16(seedset[0],&n,0,0x10);add8(seedset[0],&n,1,1);add8(seedset[0],&n,2,1);add(seedset[0],&n,3,"Test Rd",7);add64(seedset[0],&n,5,1700000900u);add64(seedset[0],&n,6,900);add32(seedset[0],&n,7,12000);add32(seedset[0],&n,10,500);add16(seedset[0],&n,13,1);add16(seedset[0],&n,16,2);add8(seedset[0],&n,18,1);done(seedset[0],n);seedlen[0]=n;
    n=begin(seedset[1],0x5202);add16(seedset[1],&n,0,0x10);add16(seedset[1],&n,1,1);add8(seedset[1],&n,3,2);add(seedset[1],&n,4,"After",5);add32(seedset[1],&n,5,800);add8(seedset[1],&n,8,0);add8(seedset[1],&n,9,1);add(seedset[1],&n,10,"\xff\xa6\0\x5a",4);add16(seedset[1],&n,11,45);done(seedset[1],n);seedlen[1]=n;
    n=begin(seedset[2],0x5204);add16(seedset[2],&n,1,2);p=0;add16(inner,&p,0,0);add8(inner,&p,1,2);add(inner,&p,2,"\0\x2d\xff\xd3",4);add16(inner,&p,3,45);add(seedset[2],&n,2,inner,p);done(seedset[2],n);seedlen[2]=n;
    n=begin(seedset[3],0x5201);add8(seedset[3],&n,1,5);add32(seedset[3],&n,10,5);done(seedset[3],n);seedlen[3]=n;
    n=begin(seedset[4],0x5201);add8(seedset[4],&n,1,0);done(seedset[4],n);seedlen[4]=n;
    n=begin(seedset[5],0x5202);add16(seedset[5],&n,1,1);add8(seedset[5],&n,3,53);add32(seedset[5],&n,5,0x7fffffffu);done(seedset[5],n);seedlen[5]=n;
    dcc_route_init(&r);
    for(i=0;i<40000;i++){
        seed=seed*1664525u+1013904223u;k=(seed>>16)%6;memcpy(b,seedset[k],seedlen[k]);n=seedlen[k];
        seed=seed*1664525u+1013904223u;for(j=0;j<1+(seed>>29);j++){seed=seed*1664525u+1013904223u;b[(seed>>8)%n]^=(uint8_t)(1u<<((seed>>4)&7));}
        seed=seed*1664525u+1013904223u;if(!(seed&7)&&n>8){n-=(seed>>12)%4;b[2]=(uint8_t)(n>>8);b[3]=(uint8_t)n;}
        before=r;
        if(dcc_decode(b,n,&m)!=DCC_OK)continue;
        if(dcc_route_apply_ex(&r,&m,0x10,NULL)!=DCC_OK){refused++;CHECK(!memcmp(&r,&before,sizeof(r)));continue;}
        ok++;r.active=(int)(i&1);
        CHECK(dcc_route_snapshot(&r,text,sizeof(text),&used)==DCC_OK&&used<2500);text[used]=0;check_domain(text);
        CHECK(r.state>=0&&r.state<=6&&r.road[DCC_ROUTE_TEXT-1]==0&&r.source[DCC_ROUTE_SOURCE-1]==0&&r.source_guides>=-1&&r.source_guides<=1);
    }
    CHECK(ok>4000&&refused>200);
    printf("PASS 40000 damaged frames: %u applied (snapshot always inside the HMI ranges), %u refused without a change\n",ok,refused);
}
static void snapshot_size(void){
    DccRoute r;static char text[8192];size_t used=0,i,j;uint8_t b[600];size_t n;
    dcc_route_init(&r);
    n=begin(b,0x5201);{uint8_t road[255];memset(road,'s',sizeof(road));add8(b,&n,1,1);add(b,&n,3,road,sizeof(road));add16(b,&n,13,0);add16(b,&n,16,0);add8(b,&n,18,1);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);}
    n=begin(b,0x5202);{uint8_t road[255],angles[32];memset(road,'a',sizeof(road));for(i=0;i<16;i++)w16(angles+2*i,0xfc18u);   /* -1000: the widest number */
        add16(b,&n,1,0);add8(b,&n,3,53);add(b,&n,4,road,sizeof(road));add32(b,&n,5,0x7fffffffu);add(b,&n,10,angles,32);add16(b,&n,11,(unsigned)(uint16_t)(int16_t)-1000);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);}
    n=begin(b,0x5204);add16(b,&n,1,0);
    for(i=0;i<8;i++){uint8_t inner[64],angles[32];size_t p=0;for(j=0;j<16;j++)w16(angles+2*j,0xfc18u);add16(inner,&p,0,(unsigned)i);add8(inner,&p,1,2);add(inner,&p,2,angles,32);add16(inner,&p,3,0xfc18u);add(b,&n,2,inner,p);}
    done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    r.active=1;r.remaining_s=2147483647;r.destination_m=2147483647;r.distance_m=2147483647;r.eta_s=99999999999LL;
    CHECK(dcc_route_snapshot(&r,text,sizeof(text),&used)==DCC_OK);CHECK(used<3072);   /* far below what the HMI reads (8192 bytes) and what the buffer holds (4096) */
    check_domain(text);
    puts("PASS the longest possible snapshot fits with room to spare and stays inside the HMI ranges");
}
/* 0.5.2.19: the app that sends the route data and its word on turn data, for the record of the HMI */
static void source_app(void){
    DccRoute r;uint8_t b[512];size_t n;char text[4096];unsigned ignored=0;char longname[300];
    dcc_route_init(&r);CHECK(r.source[0]==0&&r.source_guides==-1);
    CHECK(!strstr(snap(&r,text,sizeof(text)),"app")&&!strcmp(text,"active=0\nstate=0\n"));   /* nothing named: the line is as before */
    n=begin(b,0x5201);add8(b,&n,1,1);add(b,&n,19,"Google Maps",11);add8(b,&n,20,1);done(b,n);
    CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==0&&!strcmp(r.source,"Google Maps")&&r.source_guides==1);
    CHECK(!strcmp(snap(&r,text,sizeof(text)),"active=0\nstate=1\napp=Google Maps\napprg=1\n"));   /* also without a shown route, at the very end */
    n=begin(b,0x5201);add32(b,&n,10,50);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&!strcmp(r.source,"Google Maps")&&r.source_guides==1);   /* a message without them keeps them */
    n=begin(b,0x5201);add(b,&n,19,"",0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK&&!strcmp(r.source,"Google Maps"));   /* an empty name keeps the old one */
    n=begin(b,0x5201);add(b,&n,19,"Wa\nze=1;\xc3\xa4",10);add8(b,&n,20,0);done(b,n);
    CHECK(apply(&r,b,n)==DCC_OK&&!strcmp(r.source,"Wa_ze_1___")&&r.source_guides==0);   /* nothing that could break a line */
    r.active=1;CHECK(strstr(snap(&r,text,sizeof(text)),"\napp=Wa_ze_1___\napprg=0\n")&&text[strlen(text)-1]=='\n'&&strstr(text,"\nlanes=0\napp="));r.active=0;
    memset(longname,'K',sizeof(longname));n=begin(b,0x5201);add(b,&n,19,longname,40);done(b,n);
    CHECK(apply(&r,b,n)==DCC_OK&&strlen(r.source)==31);   /* cut at 31 characters */
    ignored=0;n=begin(b,0x5201);add8(b,&n,20,7);done(b,n);CHECK(decode_apply(&r,b,n,&ignored)==DCC_OK&&ignored==1&&r.source_guides==0);   /* a value out of range is skipped */
    dcc_route_init(&r);CHECK(r.source[0]==0&&r.source_guides==-1);
}
int main(void){source_app();route_and_maneuver();start_entry_is_skipped();state_zero_and_placeholders();tolerance();lanes_and_addressing();caches();fuzz();snapshot_size();puts("ROUTE MODEL TESTS PASSED");return 0;}
