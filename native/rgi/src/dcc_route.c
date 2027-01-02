#include "dcc_route.h"
#include <limits.h>
#include <string.h>

static int16_t read_signed(const uint8_t *p){
    uint16_t v=(uint16_t)(((uint16_t)p[0]<<8)|p[1]);
    return (int16_t)(v<=32767?(int32_t)v:(int32_t)v-65536);
}
/* The HMI refuses a whole state file that has an angle outside -1000..1000 (1000 is the "unknown" mark), so such an angle is skipped here. */
static int angle_ok(int v){return v>=-1000&&v<=1000;}
static DccResult number(const DccMessage *m,uint16_t parent,uint16_t id,uint64_t *v,int *seen){
    const DccField *f=dcc_find(m,parent,id,0);DccResult r;
    *seen=f!=NULL;if(!f)return DCC_OK;r=dcc_unsigned(m,f,v);return r;
}
/* A text that does not fit (>= DCC_ROUTE_TEXT bytes) is skipped like any other out-of-range value: the old text stays, the message is kept. */
static DccResult text(const DccMessage *m,uint16_t id,char *out,unsigned *skipped){
    const DccField *f=dcc_find(m,DCC_ROOT,id,0);size_t used=0;DccResult r;
    if(!f)return DCC_OK;
    r=dcc_copy_text(m,f,out,DCC_ROUTE_TEXT,&used);
    if(r==DCC_LIMIT){++*skipped;return DCC_OK;}
    return r;
}
/* Every id-0 TLV is an array of 16-bit component ids and the phone may repeat the TLV. The message belongs to us when any of them is ours. */
static int addressed(const DccMessage *m,uint16_t component){
    size_t occurrence=0;int any=0;
    for(;;){const DccField *f=dcc_find(m,DCC_ROOT,0,occurrence++);size_t at;
        if(!f)break;
        for(at=0;at+2<=f->length;at+=2){
            any=1;
            if((uint16_t)(((uint16_t)m->bytes[f->offset+at]<<8)|m->bytes[f->offset+at+1])==component)return 1;
        }
    }
    return !any;
}
/* Root fields of no known profile (dcc_decode keeps them as views): counted as skipped, never an error. */
static unsigned unknown_ids(const DccMessage *m){
    unsigned i,n=0;
    for(i=0;i<m->count;i++)if(m->fields[i].parent==DCC_ROOT&&!dcc_field_known(m->id,m->fields[i].id))++n;
    return n;
}
void dcc_route_init(DccRoute *r){
    if(!r)return;
    memset(r,0,sizeof(*r));r->current_index=-1;r->next_index=-1;r->lane_index=-1;r->maneuver_state=-1;
    r->distance_m=-1;r->destination_m=-1;r->remaining_s=-1;r->eta_s=-1;r->source_guides=-1;
}
static int maneuver_at(const DccRoute *r,int index){
    unsigned i;
    for(i=0;i<DCC_ROUTE_CACHE;i++)if(r->maneuvers[i].valid&&r->maneuvers[i].index==index)return (int)i;
    return -1;
}
static void blank_maneuver(DccRouteManeuver *m,int index){
    memset(m,0,sizeof(*m));m->valid=1;m->index=index;m->type=-1;m->angle=1000;m->junction=-1;
}
/* The slot for a maneuver that is not cached yet: a free one first, then the ring order; the slot of the current maneuver is never taken. */
static DccRouteManeuver *new_maneuver_slot(DccRoute *r){
    unsigned i;
    for(i=0;i<DCC_ROUTE_CACHE;i++)if(!r->maneuvers[i].valid)return &r->maneuvers[i];
    for(i=0;i<DCC_ROUTE_CACHE;i++){
        DccRouteManeuver *s=&r->maneuvers[(r->maneuver_next+i)%DCC_ROUTE_CACHE];
        if(s->index!=r->current_index){r->maneuver_next=(r->maneuver_next+i+1)%DCC_ROUTE_CACHE;return s;}
    }
    return &r->maneuvers[r->maneuver_next++%DCC_ROUTE_CACHE];
}
static int lane_set_at(const DccRoute *r,int index){
    unsigned i;
    for(i=0;i<DCC_ROUTE_CACHE;i++)if(r->lane_sets[i].valid&&r->lane_sets[i].index==index)return (int)i;
    return -1;
}
static DccRouteLaneSet *new_lane_slot(DccRoute *r){
    unsigned i;
    for(i=0;i<DCC_ROUTE_CACHE;i++)if(!r->lane_sets[i].valid)return &r->lane_sets[i];
    for(i=0;i<DCC_ROUTE_CACHE;i++){
        DccRouteLaneSet *s=&r->lane_sets[(r->lane_next+i)%DCC_ROUTE_CACHE];
        if(s->index!=r->lane_index){r->lane_next=(r->lane_next+i+1)%DCC_ROUTE_CACHE;return s;}
    }
    return &r->lane_sets[r->lane_next++%DCC_ROUTE_CACHE];
}
/* Everything a 0x5201 can change. It is worked on as a copy (about 300 bytes instead of the whole route with both caches) and stored on success. */
typedef struct {
    int state,current_index,next_index,lane_index,show_lanes,maneuver_state,distance_m,destination_m;
    int64_t remaining_s,eta_s;
    char road[DCC_ROUTE_TEXT];
    char source[DCC_ROUTE_SOURCE];int source_guides;
} Head;
static void head_load(const DccRoute *r,Head *h){
    h->state=r->state;h->current_index=r->current_index;h->next_index=r->next_index;h->lane_index=r->lane_index;h->show_lanes=r->show_lanes;h->maneuver_state=r->maneuver_state;
    h->distance_m=r->distance_m;h->destination_m=r->destination_m;h->remaining_s=r->remaining_s;h->eta_s=r->eta_s;memcpy(h->road,r->road,sizeof(h->road));
    memcpy(h->source,r->source,sizeof(h->source));h->source_guides=r->source_guides;
}
static void head_store(DccRoute *r,const Head *h){
    r->state=h->state;r->current_index=h->current_index;r->next_index=h->next_index;r->lane_index=h->lane_index;r->show_lanes=h->show_lanes;r->maneuver_state=h->maneuver_state;
    r->distance_m=h->distance_m;r->destination_m=h->destination_m;r->remaining_s=h->remaining_s;r->eta_s=h->eta_s;memcpy(r->road,h->road,sizeof(r->road));
    memcpy(r->source,h->source,sizeof(r->source));r->source_guides=h->source_guides;
}
/* 0.5.2.19: the name of the app for the record: only letters, digits, space, dot and dash pass, so that nothing of it can break a line or a log. */
static void source_name(char *out,const char *in){
    size_t i=0;unsigned char c;
    while((c=(unsigned char)in[i])!=0&&i+1<DCC_ROUTE_SOURCE){out[i]=(char)((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c==' '||c=='.'||c=='-'?c:'_');++i;}
    out[i]=0;
}
static DccResult apply_route(DccRoute *r,const DccMessage *m,unsigned *skipped){
    Head h;const DccField *f;uint64_t n,time=0,eta=0;int seen,has_time=0,has_eta=0,length_in_message=0;DccResult result;char road[DCC_ROUTE_TEXT];
    head_load(r,&h);
    result=number(m,DCC_ROOT,1,&n,&seen);if(result)return result;
    if(seen){if(n>6)++*skipped;else h.state=(int)n;}
    result=number(m,DCC_ROOT,2,&n,&seen);if(result)return result;
    if(seen)h.maneuver_state=(int)n;
    result=number(m,DCC_ROOT,10,&n,&seen);if(result)return result;
    if(seen){if(n>INT_MAX)++*skipped;else h.distance_m=(int)n;}
    result=number(m,DCC_ROOT,7,&n,&seen);if(result)return result;
    if(seen){if(n>INT_MAX)++*skipped;else{h.destination_m=(int)n;length_in_message=n>0;}}
    result=number(m,DCC_ROOT,6,&n,&seen);if(result)return result;
    if(seen){if(n>2147483647u)++*skipped;else{has_time=1;time=n;}}
    result=number(m,DCC_ROOT,5,&n,&seen);if(result)return result;
    if(seen){if(n>DCC_ROUTE_ETA_MAX)++*skipped;else{has_eta=1;eta=n;}}
    /* The phone sends 0 seconds (and an ETA of "now") before it has a route length. That is "not known yet", not "arrived". It is judged by the SAME
     * message: a 0 that comes with a remaining distance above 0 is a real 0, a 0 without one is unknown, even when an earlier message of the route
     * had named a distance (the first drive's list shows exactly that: a 0, an ETA of "now" and no distance in between two messages that name both). */
    if(has_time)h.remaining_s=(time==0&&!length_in_message)?-1:(int64_t)time;
    /* The ETA is only meaningful together with a remaining time and distance; it is never kept without them. */
    if(has_eta)h.eta_s=eta?(int64_t)eta:-1;
    if(!(h.remaining_s>0&&h.destination_m>=0))h.eta_s=-1;
    memset(road,0,sizeof(road));result=text(m,3,road,skipped);if(result)return result;
    if(road[0])memcpy(h.road,road,sizeof(h.road));
    f=dcc_find(m,DCC_ROOT,13,0);
    if(f){if(f->length%2)return DCC_FIELD;if(f->length){
        h.current_index=((int)m->bytes[f->offset]<<8)|m->bytes[f->offset+1];
        h.next_index=f->length>=4?((int)m->bytes[f->offset+2]<<8)|m->bytes[f->offset+3]:-1;}}
    result=number(m,DCC_ROOT,16,&n,&seen);if(result)return result;
    if(seen)h.lane_index=(int)n;
    result=number(m,DCC_ROOT,18,&n,&seen);if(result)return result;
    if(seen){if(n>1)++*skipped;else h.show_lanes=(int)n;}
    memset(road,0,sizeof(road));result=text(m,19,road,skipped);if(result)return result;
    if(road[0])source_name(h.source,road);
    result=number(m,DCC_ROOT,20,&n,&seen);if(result)return result;
    if(seen){if(n>1)++*skipped;else h.source_guides=(int)n;}
    head_store(r,&h);
    return DCC_OK;
}
static DccResult apply_maneuver(DccRoute *r,const DccMessage *msg,unsigned *skipped){
    const DccField *f;DccRouteManeuver m,*slot;uint64_t n;int seen,index,at;size_t occurrence;DccResult result;
    f=dcc_find(msg,DCC_ROOT,1,0);if(!f)return DCC_FIELD;
    result=dcc_unsigned(msg,f,&n);if(result||n>INT_MAX)return result?result:DCC_LIMIT;index=(int)n;
    at=maneuver_at(r,index);
    if(at>=0)m=r->maneuvers[at];else blank_maneuver(&m,index);
    result=number(msg,DCC_ROOT,3,&n,&seen);if(result)return result;if(seen){if(n>53)++*skipped;else m.type=(int)n;}
    result=number(msg,DCC_ROOT,8,&n,&seen);if(result)return result;if(seen){if(n>1)++*skipped;else m.left_hand=(int)n;}
    result=number(msg,DCC_ROOT,9,&n,&seen);if(result)return result;if(seen){if(n>1)++*skipped;else m.junction=(int)n;}
    result=number(msg,DCC_ROOT,5,&n,&seen);if(result)return result;if(seen){if(n>INT_MAX)++*skipped;else m.step_m=(int)n;}
    f=dcc_find(msg,DCC_ROOT,11,0);if(f){int16_t angle;result=dcc_signed16(msg,f,&angle);if(result)return result;if(angle_ok(angle))m.angle=(int)angle;else ++*skipped;}
    result=text(msg,4,m.street,skipped);if(result)return result;result=text(msg,2,m.description,skipped);if(result)return result;
    if(dcc_find(msg,DCC_ROOT,10,0)){m.road_count=0;for(occurrence=0;;occurrence++){
        f=dcc_find(msg,DCC_ROOT,10,occurrence);if(!f)break;
        if(f->length%2)return DCC_FIELD;
        {size_t at;for(at=0;at<f->length;at+=2){int16_t value=read_signed(msg->bytes+f->offset+at);
            if(!angle_ok(value)){++*skipped;continue;}
            if(m.road_count==DCC_ROUTE_ROADS){++*skipped;break;}
            m.roads[m.road_count++]=value;}}
    }}
    slot=at>=0?&r->maneuvers[at]:new_maneuver_slot(r);
    m.seq=++r->seq;*slot=m;
    return DCC_OK;
}
static DccResult apply_lanes(DccRoute *r,const DccMessage *msg,unsigned *skipped){
    const DccField *f;DccRouteLaneSet set,*slot;uint64_t n;int index,at;size_t occurrence;DccResult result;
    f=dcc_find(msg,DCC_ROOT,1,0);if(!f)return DCC_FIELD;
    result=dcc_unsigned(msg,f,&n);if(result||n>INT_MAX)return result?result:DCC_LIMIT;index=(int)n;
    at=lane_set_at(r,index);
    memset(&set,0,sizeof(set));set.valid=1;set.index=index;   /* a new window replaces the whole set of its index */
    for(occurrence=0;;occurrence++){
        const DccField *container=dcc_find(msg,DCC_ROOT,2,occurrence),*nested;DccRouteLane *lane;uint16_t parent;size_t angle;
        if(!container)break;
        if(set.count==DCC_ROUTE_LANES){++*skipped;break;}
        parent=(uint16_t)(container-msg->fields);lane=&set.lanes[set.count];memset(lane,0,sizeof(*lane));lane->highlight=1000;
        nested=dcc_find(msg,parent,0,0);if(!nested)return DCC_FIELD;result=dcc_unsigned(msg,nested,&n);if(result||n>INT_MAX)return result?result:DCC_LIMIT;lane->index=(int)n;
        nested=dcc_find(msg,parent,1,0);if(!nested)return DCC_FIELD;result=dcc_unsigned(msg,nested,&n);if(result)return result;
        if(n>2)++*skipped;   /* unknown status: the lane is shown as "not recommended" */
        else lane->status=(int)n;
        nested=dcc_find(msg,parent,3,0);if(nested){int16_t value;result=dcc_signed16(msg,nested,&value);if(result)return result;if(angle_ok(value))lane->highlight=value;else ++*skipped;}
        for(angle=0;;angle++){nested=dcc_find(msg,parent,2,angle);if(!nested)break;if(nested->length%2)return DCC_FIELD;
            {size_t at;for(at=0;at<nested->length;at+=2){int16_t value=read_signed(msg->bytes+nested->offset+at);
                if(!angle_ok(value)){++*skipped;continue;}
                if(lane->angle_count==DCC_ROUTE_ANGLES){++*skipped;break;}
                lane->angles[lane->angle_count++]=value;}}}
        set.count++;
    }
    slot=at>=0?&r->lane_sets[at]:new_lane_slot(r);
    set.seq=++r->seq;*slot=set;
    return DCC_OK;
}
DccResult dcc_route_apply_ex(DccRoute *route,const DccMessage *message,uint16_t component,unsigned *ignored){
    DccResult result;unsigned skipped;
    if(!route||!message)return DCC_ARGUMENT;
    if(!addressed(message,component))return DCC_UNSUPPORTED;
    skipped=unknown_ids(message);
    if(message->id==0x5201)result=apply_route(route,message,&skipped);
    else if(message->id==0x5202)result=apply_maneuver(route,message,&skipped);
    else if(message->id==0x5204)result=apply_lanes(route,message,&skipped);
    else return DCC_UNSUPPORTED;
    if(!result&&ignored)*ignored+=skipped;
    return result;
}
DccResult dcc_route_apply(DccRoute *route,const DccMessage *message,uint16_t component){
    return dcc_route_apply_ex(route,message,component,NULL);
}
void dcc_route_drop_older(DccRoute *r,unsigned mark){
    unsigned i;if(!r)return;
    for(i=0;i<DCC_ROUTE_CACHE;i++){
        if(r->maneuvers[i].valid&&r->maneuvers[i].seq<=mark)r->maneuvers[i].valid=0;
        if(r->lane_sets[i].valid&&r->lane_sets[i].seq<=mark)r->lane_sets[i].valid=0;
    }
}
#define TYPE_START_ROUTE 11
#define STATE_TO_ROUTE 6
/* The entry behind the start entry; -1 = the current entry is no start entry, or nothing is known behind it. */
static int behind_start(const DccRoute *r){
    int at=maneuver_at(r,r->current_index);
    if(at<0||r->maneuvers[at].type!=TYPE_START_ROUTE)return -1;
    at=maneuver_at(r,r->next_index>=0?r->next_index:r->current_index+1);
    return at>=0&&r->maneuvers[at].type>=0?at:-1;
}
const DccRouteManeuver *dcc_route_current_maneuver(const DccRoute *r){
    int at;if(!r)return NULL;at=behind_start(r);if(at<0)at=maneuver_at(r,r->current_index);return at<0?NULL:&r->maneuvers[at];
}
const DccRouteLaneSet *dcc_route_current_lanes(const DccRoute *r){
    int at;if(!r||!r->show_lanes)return NULL;at=lane_set_at(r,r->lane_index);return at<0?NULL:&r->lane_sets[at];
}
typedef struct{char *p;size_t n,cap;int ok;} Writer;
static void putc_safe(Writer *w,char c){if(w->n<w->cap)w->p[w->n++]=c;else w->ok=0;}
static void literal(Writer *w,const char *s){while(*s)putc_safe(w,*s++);}
static uint64_t divide10(uint64_t value,unsigned *remainder){
    uint64_t quotient=0;unsigned rest=0;int bit;
    for(bit=63;bit>=0;bit--){rest=(rest<<1)|(unsigned)((value>>(unsigned)bit)&1u);if(rest>=10){rest-=10;quotient|=(uint64_t)1u<<(unsigned)bit;}}
    *remainder=rest;return quotient;
}
static void decimal(Writer *w,int64_t value){char digits[24];unsigned n=0;uint64_t magnitude;
    if(value<0){putc_safe(w,'-');magnitude=(uint64_t)(-(value+1))+1;}else magnitude=(uint64_t)value;
    do{unsigned remainder;magnitude=divide10(magnitude,&remainder);digits[n++]=(char)('0'+remainder);}while(magnitude&&n<sizeof(digits));while(n)putc_safe(w,digits[--n]);}
static int same_text(const char *a,const char *b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
static void safe_text(Writer *w,const char *s){unsigned char c;while((c=(unsigned char)*s++)!=0)putc_safe(w,(char)(c<32||c==127?' ':c));}
DccResult dcc_route_snapshot(const DccRoute *r,char *out,size_t cap,size_t *written){
    char temp[4096];Writer w={temp,0,sizeof(temp),1};const DccRouteManeuver *m;const DccRouteLaneSet *set;unsigned i,j;
    if(!r||!out||!written)return DCC_ARGUMENT;
    literal(&w,"active=");decimal(&w,r->active?1:0);literal(&w,"\nstate=");decimal(&w,r->active&&r->state==STATE_TO_ROUTE?1:r->state);   /* the HMI shows "on the way to the route" like a route that is set */
    putc_safe(&w,'\n');
    if(r->active){m=dcc_route_current_maneuver(r);literal(&w,"type=");decimal(&w,m?m->type:-1);literal(&w,"\nangle=");decimal(&w,m?m->angle:1000);literal(&w,"\nlht=");decimal(&w,m?m->left_hand:0);literal(&w,"\nroads=");
        if(m)for(i=0;i<m->road_count;i++){if(i)putc_safe(&w,',');decimal(&w,m->roads[i]);}
        literal(&w,"\ndist=");decimal(&w,behind_start(r)>=0&&r->distance_m<10?-1:r->distance_m);   /* Apple Maps: metres to the start point, not to the turn */
        literal(&w,"\nstep=");decimal(&w,m?m->step_m:0);literal(&w,"\nstreet=");safe_text(&w,r->road);
        literal(&w,"\nafter=");if(m)safe_text(&w,m->street);
        literal(&w,"\nrtt=");decimal(&w,r->remaining_s);literal(&w,"\ndest=");decimal(&w,r->destination_m);
        literal(&w,"\neta=");decimal(&w,r->eta_s);literal(&w,"\nmstate=");decimal(&w,r->maneuver_state);literal(&w,"\njunction=");decimal(&w,m?m->junction:-1);putc_safe(&w,'\n');
        if(m&&m->description[0]&&!same_text(m->description,m->street)){literal(&w,"say=");safe_text(&w,m->description);putc_safe(&w,'\n');}   /* AID2 build: the whole instruction, only when it says more than the street */
        set=dcc_route_current_lanes(r);literal(&w,"lanes=");decimal(&w,set?(int)set->count:0);putc_safe(&w,'\n');
        if(set)for(i=0;i<set->count;i++){literal(&w,"lane");decimal(&w,i);putc_safe(&w,'=');decimal(&w,set->lanes[i].index);putc_safe(&w,',');decimal(&w,set->lanes[i].status);putc_safe(&w,',');decimal(&w,set->lanes[i].highlight);for(j=0;j<set->lanes[i].angle_count;j++){putc_safe(&w,',');decimal(&w,set->lanes[i].angles[j]);}putc_safe(&w,'\n');}
    }
    if(r->source[0]){literal(&w,"app=");safe_text(&w,r->source);putc_safe(&w,'\n');}   /* 0.5.2.19: for the record of the HMI, also without a route */
    if(r->source_guides>=0){literal(&w,"apprg=");decimal(&w,r->source_guides);putc_safe(&w,'\n');}
    if(!w.ok||cap<w.n)return DCC_LIMIT;
    memcpy(out,temp,w.n);*written=w.n;return DCC_OK;
}
