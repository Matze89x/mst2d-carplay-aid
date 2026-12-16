#ifndef DCC_TRACE_H
#define DCC_TRACE_H
#include "dcc_route.h"

/* Number-only trace of the relay (/dev/shmem/mst2-eu-rgi.trace). This header is only the FORMAT, as pure functions: it fills a line from the
 * route model and writes it into a buffer. It opens no file and uses no libc.
 *
 * A line is `key=value` words in a fixed order and holds NUMBERS ONLY: never a text of the phone (street, destination, ...), never a position.
 * Of a text only its LENGTH is written (`tl=<street>,<after>`). There is no way to put a byte of a text into a line: the only values that go in
 * are integers taken from the model, and the keys are the fixed words below.
 *
 *   t=<ms since the start of the relay> m=<5201|5202|5204|E> s=<state> i=<current index> ty=<type> an=<angle> d=<dist> st=<step> r=<rtt>
 *   D=<dest> ln=<lanes> tl=<street length>,<after length> a=<1 when the arrow is shown, else 0> [e=<event code> v=<number of the event>]
 *
 * m=E marks a line of an event (e=, v= are only on those lines). Unknown values are -1 (an=1000, st=0 when there is no maneuver). The
 * fields a= and e=/v= come after the fields of the contract, so a reader that picks the words by key is not disturbed by them.
 * A reset line starts with the letter R: `R t=<ms> k=<0 relay start|1 file cleared> n=<clears so far> c=<radio clock, ms (0 none)>`. */
#define DCC_TRACE_LIMIT 16384u        /* bytes per file; when a line does not fit, the file is cleared and continues with an R line */
#define DCC_TRACE_LINE_MAX 256u       /* the buffer of the caller: a real line has about 80..150 bytes, even every number at its extreme (11 characters) stays below 230 */

/* event codes (e=) */
#define DCC_TRACE_EV_HIDE 1u          /* the phone was silent for DCC_HIDE_MS: hidden (route and cache stay) */
#define DCC_TRACE_EV_END 2u           /* state 0 lasted DCC_END_HOLD_MS: hidden */
#define DCC_TRACE_EV_FORGET 3u        /* state 0 lasted DCC_END_FORGET_MS: route and cache forgotten */
#define DCC_TRACE_EV_NEW_ROUTE 4u     /* the maneuvers cached before a state-0 phase were dropped */
#define DCC_TRACE_EV_SESSION 5u       /* a new iAP2 session began, v= its number */
#define DCC_TRACE_EV_LOC 6u           /* the first LocationInformation of the session was seen */
#define DCC_TRACE_EV_SWITCH_OFF 7u    /* the arrow switch went OFF */
#define DCC_TRACE_EV_SWITCH_ON 8u     /* the arrow switch went ON */

typedef struct {
    uint32_t t_ms;
    unsigned message;                 /* 0x5201, 0x5202, 0x5204; 0 for an event line */
    unsigned event;                   /* DCC_TRACE_EV_*; 0 for a message line */
    uint32_t value;                   /* v= of an event */
    int state,index,type,angle,dist,step,rtt,dest,lanes,active;
    unsigned street_len,after_len;
} DccTrace;

static inline unsigned dcc_trace_text_length(const char *text){unsigned n=0;while(n<DCC_ROUTE_TEXT&&text[n])n++;return n;}

/* Takes the numbers of a line from the route model. `shown` is the verdict that is published (the arrow switch counts in). */
static inline void dcc_trace_snapshot(DccTrace *t,const DccRoute *r,uint32_t t_ms,unsigned message,unsigned event,uint32_t value,int shown){
    const DccRouteManeuver *m=dcc_route_current_maneuver(r);
    const DccRouteLaneSet *set=dcc_route_current_lanes(r);
    t->t_ms=t_ms;t->message=message;t->event=event;t->value=value;
    t->state=r->state;t->index=r->current_index;t->type=m?m->type:-1;t->angle=m?m->angle:1000;
    t->dist=r->distance_m;t->step=m?m->step_m:0;
    t->rtt=r->remaining_s<0?-1:(r->remaining_s>2147483647?2147483647:(int)r->remaining_s);
    t->dest=r->destination_m;t->lanes=set?(int)set->count:0;t->active=shown?1:0;
    t->street_len=dcc_trace_text_length(r->road);t->after_len=m?dcc_trace_text_length(m->street):0;
}

typedef struct{char *p;size_t n,cap;} DccTraceOut;
static inline void dcc_trace_c(DccTraceOut *w,char c){if(w->n<w->cap)w->p[w->n]=c;w->n++;}
static inline void dcc_trace_s(DccTraceOut *w,const char *s){while(*s)dcc_trace_c(w,*s++);}
static inline void dcc_trace_u(DccTraceOut *w,uint32_t v){
    char digits[10];unsigned n=0;
    do{digits[n++]=(char)('0'+v%10u);v/=10u;}while(v);
    while(n)dcc_trace_c(w,digits[--n]);
}
static inline void dcc_trace_i(DccTraceOut *w,int v){
    if(v<0){dcc_trace_c(w,'-');dcc_trace_u(w,(uint32_t)0-(uint32_t)v);}
    else dcc_trace_u(w,(uint32_t)v);
}
static inline void dcc_trace_hex4(DccTraceOut *w,unsigned v){
    static const char digit[]="0123456789ABCDEF";
    dcc_trace_c(w,digit[(v>>12)&15u]);dcc_trace_c(w,digit[(v>>8)&15u]);dcc_trace_c(w,digit[(v>>4)&15u]);dcc_trace_c(w,digit[v&15u]);
}

/* Writes the line (with its newline) into out. Returns its length, or 0 when it does not fit in cap bytes (nothing usable is left in out then). */
static inline size_t dcc_trace_format(char *out,size_t cap,const DccTrace *t){
    DccTraceOut w;w.p=out;w.n=0;w.cap=cap;
    dcc_trace_s(&w,"t=");dcc_trace_u(&w,t->t_ms);
    dcc_trace_s(&w," m=");if(t->event||!t->message)dcc_trace_c(&w,'E');else dcc_trace_hex4(&w,t->message);
    dcc_trace_s(&w," s=");dcc_trace_i(&w,t->state);
    dcc_trace_s(&w," i=");dcc_trace_i(&w,t->index);
    dcc_trace_s(&w," ty=");dcc_trace_i(&w,t->type);
    dcc_trace_s(&w," an=");dcc_trace_i(&w,t->angle);
    dcc_trace_s(&w," d=");dcc_trace_i(&w,t->dist);
    dcc_trace_s(&w," st=");dcc_trace_i(&w,t->step);
    dcc_trace_s(&w," r=");dcc_trace_i(&w,t->rtt);
    dcc_trace_s(&w," D=");dcc_trace_i(&w,t->dest);
    dcc_trace_s(&w," ln=");dcc_trace_i(&w,t->lanes);
    dcc_trace_s(&w," tl=");dcc_trace_u(&w,t->street_len);dcc_trace_c(&w,',');dcc_trace_u(&w,t->after_len);
    dcc_trace_s(&w," a=");dcc_trace_c(&w,t->active?'1':'0');
    if(t->event){dcc_trace_s(&w," e=");dcc_trace_u(&w,t->event);dcc_trace_s(&w," v=");dcc_trace_u(&w,t->value);}
    dcc_trace_c(&w,'\n');
    return w.n<=cap?w.n:0;
}
/* The line that starts a file: kind 0 = the relay started, 1 = the file was cleared because it was full. */
static inline size_t dcc_trace_format_reset(char *out,size_t cap,uint32_t t_ms,unsigned kind,uint32_t clears,uint32_t clock_ms){
    DccTraceOut w;w.p=out;w.n=0;w.cap=cap;
    dcc_trace_s(&w,"R t=");dcc_trace_u(&w,t_ms);
    dcc_trace_s(&w," k=");dcc_trace_u(&w,kind);
    dcc_trace_s(&w," n=");dcc_trace_u(&w,clears);
    dcc_trace_s(&w," c=");dcc_trace_u(&w,clock_ms);
    dcc_trace_c(&w,'\n');
    return w.n<=cap?w.n:0;
}
#endif
