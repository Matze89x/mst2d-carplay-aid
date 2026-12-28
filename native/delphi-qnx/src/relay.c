#include "dcc_qnx.h"
#include "dcc_log.h"
#include "dcc_hold.h"
#include "dcc_switch.h"
#include "dcc_trace.h"
#include "dcc_stage.h"

#define INPUT "/dev/shmem/iap2.log"
#define OUTPUT "/dev/shmem/mst2-eu-rgi.state"
#define COMPONENT 0x0010u
#define SEEN "/dev/shmem/mst2-eu-rgi-seen"
#define LOC "/dev/shmem/mst2-eu-rgi-loc"
#define SESSION "/dev/shmem/mst2-eu-rgi-session"
#define ARROWS "/dev/shmem/mst2-eu-feat-arrows"   /* first character '0': the arrow chain is OFF (dcc_switch.h); no file or anything else: ON */
#define TRACE "/dev/shmem/mst2-eu-rgi.trace"      /* numbers only, at most DCC_TRACE_LIMIT bytes (dcc_trace.h) */
#define IDLE_MS 100u
#ifndef IAP2_LOG_MOST
#define IAP2_LOG_MOST 4194304l                    /* the driver log is emptied beyond this (log_trim()) */
#endif
#define IAP2_LOG_QUIET 3u                         /* passes without a new byte before that; beyond twice the size it does not wait for them */
#define IAP2_LOG_FDS 128                          /* the file numbers that are looked through for the one of the writer */
#define SESSION_LAST 999999999u                   /* the sender reads at most nine digits */
#define SWITCH_EVENTS 6u                          /* lines of the shared event log that switching may use in one run of the relay */

/* Counters of the diagnosis (/dev/shmem/mst2-eu-stage-rgi.txt, dcc_stage.h). Everything the relay owns lives in one struct so a test can start it over. */
typedef struct {
    uint32_t open_fail,opened,bytes,applied,rejected,last_id,resets;
    uint32_t rx_5201,rx_5202,rx_5203,rx_5204,rx_other,own_5200;
    uint32_t last_state,loc_seen,session,hidden,ended,forgotten,new_route,max_gap_ms,ignored,first_rx_after_loc,state_seq;
    uint32_t switch_changes,marker_failed,trace_clears;
    uint32_t trims,trim_failed;               /* the driver log was emptied; it could not be */
} Stats;
typedef struct {
    DccGuide guide;
    DccLogReader reader;
    Stats st;
    DccSwitch sw;                             /* the arrow switch: sw.off = 1 while the chain is OFF */
    int fd;off_t position;
    unsigned idle_ticks,session;
    int fresh,seen,loc,dirty,have_clock;
    uint32_t soft_ms,flushed_bytes;           /* own tick counter when the radio has no clock; log bytes at the last flush */
    uint32_t t0;                              /* the clock at the start of the relay: t= of the trace counts from here */
    uint32_t t_loc,t_5201;int have_loc,have_5201;
    int seq_last;unsigned seq_n;uint8_t seq_digits[8];
    unsigned marker_bad;                      /* MARK_* bits of the markers whose last write failed: written again in the idle pass */
    int trace_state,trace_index,trace_type,trace_force;   /* what the last trace line said: a line is written when one of them changes */
    unsigned switch_events_left;
    unsigned quiet;off_t trim_at;             /* passes without a new byte; the size at which the log is emptied next */
} Relay;
static Relay relay;   /* one relay thread; static: the log reader alone is 64 KB, too much for a thread stack */

static int shown(const Relay *rl){return !rl->sw.off&&rl->guide.route.active;}

static void stage_flush(Relay *rl){
    struct dcc_stage_item items[36];unsigned n=0;const Stats *s=&rl->st;
#define ITEM(label,val) do{items[n].name=(label);items[n].value=(uint32_t)(val);++n;}while(0)
    ITEM("iap2_log_opened",s->opened);ITEM("iap2_log_open_failed",s->open_fail);ITEM("iap2_log_bytes_read",s->bytes);
    ITEM("route_messages_applied",s->applied);ITEM("route_messages_not_applied",s->rejected);ITEM("last_message_id",s->last_id);
    ITEM("route_active",shown(rl)?1u:0u);ITEM("iap2_log_restarts",s->resets);
    ITEM("rx_5201",s->rx_5201);ITEM("rx_5202",s->rx_5202);ITEM("rx_5203",s->rx_5203);ITEM("rx_5204",s->rx_5204);ITEM("rx_52_other",s->rx_other);
    ITEM("own_5200_seen",s->own_5200);ITEM("last_state",s->last_state);ITEM("loc_seen",s->loc_seen);ITEM("session_no",s->session);
    ITEM("hidden_by_silence",s->hidden);ITEM("ended_by_state0",s->ended);ITEM("forgotten_cache",s->forgotten);ITEM("new_route_detected",s->new_route);
    ITEM("max_gap_5201_ms",s->max_gap_ms);ITEM("fields_ignored",s->ignored);ITEM("first_rx_after_loc_ms",s->first_rx_after_loc);ITEM("state_seq",s->state_seq);
    ITEM("switch_off_active",rl->sw.off?1u:0u);ITEM("switch_changes",s->switch_changes);ITEM("marker_write_failed",s->marker_failed);ITEM("trace_clears",s->trace_clears);
    ITEM("iap2_log_trims",s->trims);ITEM("iap2_log_trim_failed",s->trim_failed);
#undef ITEM
    dcc_stage_write("rgi",dcc_stage_ms(),items,n);rl->dirty=0;rl->flushed_bytes=s->bytes;
}

/* The clock of the verdicts: the radio's monotonic milliseconds (wrap-safe, see dcc_hold.h). Without one the relay counts its own 100 ms passes. */
static uint32_t relay_now(const Relay *rl){
    uint32_t c;
    if(!rl->have_clock)return rl->soft_ms;
    c=dcc_stage_ms();return c?c:1u;
}

/* ---- the trace (numbers only, see dcc_trace.h) ---- */
/* Appends one line. A file that would pass DCC_TRACE_LIMIT is emptied (no rename: it did not work in the radio) and starts again with an R line. */
static void trace_put(Relay *rl,const char *line,size_t length){
    int fd;off_t end;
    if(!dcc_debug_on())return;
    fd=open(TRACE,O_WRONLY|O_CREAT,0666);
    if(fd<0)return;
    end=lseek(fd,0,SEEK_END);
    if(end<0){close(fd);return;}
    if((size_t)end+length>DCC_TRACE_LIMIT){
        char head[DCC_TRACE_LINE_MAX];size_t h;
        close(fd);
        fd=open(TRACE,O_WRONLY|O_CREAT|O_TRUNC,0666);
        if(fd<0)return;
        ++rl->st.trace_clears;rl->dirty=1;
        h=dcc_trace_format_reset(head,sizeof(head),relay_now(rl)-rl->t0,1u,rl->st.trace_clears,dcc_stage_ms());
        if(h)(void)write(fd,head,h);
    }
    (void)write(fd,line,length);
    close(fd);
}
static void trace_start(Relay *rl){
    char head[DCC_TRACE_LINE_MAX];size_t h=dcc_trace_format_reset(head,sizeof(head),0u,0u,0u,dcc_stage_ms());
    if(h)trace_put(rl,head,h);
}
/* One line: a message (0x5201, 0x5202, 0x5204) or an event (message 0, event DCC_TRACE_EV_*), with the numbers of the model as they are now. */
static void trace_line(Relay *rl,unsigned message,unsigned event,uint32_t value){
    DccTrace t;char line[DCC_TRACE_LINE_MAX];size_t n;
    dcc_trace_snapshot(&t,&rl->guide.route,relay_now(rl)-rl->t0,message,event,value,shown(rl));
    rl->trace_state=t.state;rl->trace_index=t.index;rl->trace_type=t.type;
    n=dcc_trace_format(line,sizeof(line),&t);
    if(n)trace_put(rl,line,n);
}
/* A 0x5201 is written when the state, the current index or the type of the current maneuver changed since the last line, as the first one of a
 * session, and as a sign of life every 10th (counted by rx_5201). */
static void trace_5201(Relay *rl){
    const DccRouteManeuver *m=dcc_route_current_maneuver(&rl->guide.route);
    int type=m?m->type:-1;
    if(rl->trace_force||rl->guide.route.state!=rl->trace_state||rl->guide.route.current_index!=rl->trace_index||type!=rl->trace_type||(rl->st.rx_5201%10u)==0){
        rl->trace_force=0;trace_line(rl,0x5201u,0,0);
    }
}

/* ---- the markers ---- */
#define MARK_SEEN 1u
#define MARK_LOC 2u
#define MARK_SESSION 4u
/* Written IN PLACE, no truncation first: the two-byte markers keep their size, so a reader never sees an empty file in between. Only a text that is
 * shorter than the file (never the case for a counting session number, unless it wraps) is written again after a truncation. Returns 1 when written. */
static int put_marker(const char *path,const char *text,unsigned length){
    int fd,ok;off_t old;
    fd=open(path,O_WRONLY|O_CREAT,0666);
    if(fd<0)return 0;
    old=lseek(fd,0,SEEK_END);
    if(lseek(fd,0,SEEK_SET)<0){close(fd);return 0;}
    ok=write(fd,text,length)==(ssize_t)length;
    close(fd);
    if(ok&&old>(off_t)length){
        fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0666);
        ok=fd>=0&&write(fd,text,length)==(ssize_t)length;
        if(fd>=0)close(fd);
    }
    return ok;
}
/* One marker: a failed write is counted and remembered (marker_bad), the idle pass tries it again; the reader would otherwise keep an old value. */
static void marker_try(Relay *rl,unsigned flag,const char *path,const char *text,unsigned length){
    if(put_marker(path,text,length)){rl->marker_bad&=~flag;return;}
    ++rl->st.marker_failed;
    if(!(rl->marker_bad&flag))rl->dirty=1;
    rl->marker_bad|=flag;
}
/* The markers in the order loc, session, seen: a reader that takes them in the order seen, loc, session sees a new session either completely
 * or by its changed number (see rgi_start.c). */
static void markers_write(Relay *rl,unsigned which){
    char number[12];unsigned n;
    if(which&MARK_LOC)marker_try(rl,MARK_LOC,LOC,rl->loc?"1\n":"0\n",2);
    if(which&MARK_SESSION){n=dcc_stage_u32(number,rl->session);number[n++]='\n';marker_try(rl,MARK_SESSION,SESSION,number,n);}
    if(which&MARK_SEEN)marker_try(rl,MARK_SEEN,SEEN,rl->seen?"1\n":"0\n",2);
}
/* The number after the one of an earlier run of the relay in this boot (mm-ipod restarted: RAM is still there), else 1: a session number never repeats,
 * so the sender notices a new run by the number alone. */
static unsigned session_first(void){
    char text[16];int fd=open(SESSION,O_RDONLY);ssize_t n,i;unsigned value=0,digits=0;
    if(fd<0)return 1u;
    n=read(fd,text,sizeof(text));close(fd);
    if(n<=0)return 1u;
    for(i=0;i<n&&text[i]>='0'&&text[i]<='9';++i){if(++digits>9u)return 1u;value=value*10u+(unsigned)(text[i]-'0');}
    return value==0||value>=SESSION_LAST?1u:value+1u;
}

static void publish(Relay *rl){
    char snapshot[4096];size_t bytes=0;int fd,keep=rl->guide.route.active;DccResult result;
    if(rl->sw.off)rl->guide.route.active=0;   /* the arrow switch is OFF: the state file says that nothing is active, route and cache stay as they are */
    result=dcc_route_snapshot(&rl->guide.route,snapshot,sizeof(snapshot),&bytes);
    rl->guide.route.active=keep;
    if(result!=DCC_OK)return;
    /* beta.21: written in place, no rename. In the radio (beta.19) rename(TEMP,OUTPUT) never produced the state file (only the .tmp file stayed behind), so the HMI
     * never saw a route. The reader accepts only a complete snapshot (Snapshot.parse refuses a missing or out-of-range field), so a read in the middle of a write is refused, not used. */
    fd=open(OUTPUT,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd<0)return;
    if(write(fd,snapshot,bytes)!=(ssize_t)bytes){close(fd);return;}
    close(fd);
}

/* ---- the arrow switch ---- */
/* The first byte of a small file: 0..255, DCC_SWITCH_MISSING (no file, or empty), DCC_SWITCH_ERROR (a read failed). */
static int first_byte(const char *path){
    char c;int fd=open(path,O_RDONLY);ssize_t n;
    if(fd<0)return DCC_SWITCH_MISSING;
    n=read(fd,&c,1);close(fd);
    if(n<0)return DCC_SWITCH_ERROR;
    return n==0?DCC_SWITCH_MISSING:(unsigned char)c;
}
/* At most once per DCC_SWITCH_PERIOD_MS of the relay's clock. A change is published at once; OFF changes nothing in the route or the cache. */
static void switch_poll(Relay *rl){
    uint32_t now=relay_now(rl);
    if(!dcc_switch_due(&rl->sw,now))return;
    if(!dcc_switch_note(&rl->sw,now,first_byte(ARROWS)))return;
    ++rl->st.switch_changes;rl->dirty=1;
    if(rl->switch_events_left){--rl->switch_events_left;dcc_stage_event("rgi",dcc_stage_ms(),rl->sw.off?"arrow switch OFF (file mst2-eu-feat-arrows starts with 0), nothing is shown":"arrow switch ON (file gone or not 0)",0,0);}
    trace_line(rl,0,rl->sw.off?DCC_TRACE_EV_SWITCH_OFF:DCC_TRACE_EV_SWITCH_ON,0);
    publish(rl);
}

/* A new session starts: nothing of the old one is kept. The files are written before the first message of the new session is read. */
static void session_start(Relay *rl){
    dcc_guide_init(&rl->guide);
    rl->seen=0;rl->loc=0;rl->have_loc=0;rl->have_5201=0;rl->seq_last=-1;rl->seq_n=0;
    rl->st.loc_seen=0;rl->st.session=rl->session;rl->st.first_rx_after_loc=0;rl->dirty=1;
    markers_write(rl,MARK_LOC|MARK_SESSION|MARK_SEEN);
    publish(rl);
    rl->trace_force=1;trace_line(rl,0,DCC_TRACE_EV_SESSION,rl->session);
}
static void session_next(Relay *rl){
    rl->session=rl->session>=SESSION_LAST?1u:rl->session+1u;session_start(rl);
    dcc_stage_event("rgi",dcc_stage_ms(),"new iAP2 session, number",1,rl->session);
}
static void relay_start(Relay *rl){
    unsigned first=session_first();
    memset(rl,0,sizeof(*rl));
    rl->fd=-1;rl->session=first;rl->fresh=1;rl->have_clock=dcc_stage_ms()!=0;
    rl->t0=relay_now(rl);rl->switch_events_left=SWITCH_EVENTS;
    dcc_switch_init(&rl->sw);dcc_log_init(&rl->reader);
    trace_start(rl);session_start(rl);
}
/* The last up to 8 RouteGuidanceStates (every change, newest last) as ONE number: a 1 and then one digit per state, so that a leading 0 stays. */
static void note_state(Relay *rl,int state){
    unsigned i;uint32_t number=1;
    if(state==rl->seq_last)return;
    rl->seq_last=state;
    if(rl->seq_n==8){for(i=1;i<8;i++)rl->seq_digits[i-1]=rl->seq_digits[i];rl->seq_n=7;}
    rl->seq_digits[rl->seq_n++]=(uint8_t)state;
    for(i=0;i<rl->seq_n;i++)number=number*10u+rl->seq_digits[i];
    rl->st.state_seq=number;
}
static void count_events(Relay *rl,unsigned events){
    if(events&DCC_HOLD_HIDDEN){++rl->st.hidden;trace_line(rl,0,DCC_TRACE_EV_HIDE,0);}
    if(events&DCC_HOLD_ENDED){++rl->st.ended;trace_line(rl,0,DCC_TRACE_EV_END,0);}
    if(events&DCC_HOLD_FORGET){++rl->st.forgotten;trace_line(rl,0,DCC_TRACE_EV_FORGET,0);}
    if(events&DCC_GUIDE_NEW_ROUTE){++rl->st.new_route;trace_line(rl,0,DCC_TRACE_EV_NEW_ROUTE,0);}
    if(events)rl->dirty=1;
}
static void marked(void *opaque,DccLogMark mark){
    Relay *rl=(Relay *)opaque;
    if(mark==DCC_LOG_MARK_LOCATION){
        if(rl->loc)return;
        rl->loc=1;rl->have_loc=1;rl->t_loc=relay_now(rl);rl->st.loc_seen=1;rl->dirty=1;markers_write(rl,MARK_LOC);
        dcc_stage_event("rgi",dcc_stage_ms(),"radio location information seen in the iAP2 log, session",1,rl->session);
        trace_line(rl,0,DCC_TRACE_EV_LOC,0);
    }else if(mark==DCC_LOG_MARK_LINK_START){
        /* The first link start after a start of the log belongs to the session that the start of the log began. Any later one is a new link. */
        if(rl->fresh)rl->fresh=0;else session_next(rl);
    }
}
/* The marker "a route guidance message of the phone has been applied in this session". The name is the one the first version of the relay used
 * (test/build-stage.test.cjs looks for the call mark_seen(1)); it only exists inside received(), where `rl` is the relay. */
#define mark_seen(value) do{rl->seen=(value);markers_write(rl,MARK_SEEN);}while(0)
static void received(void *opaque,const DccMessage *message){
    Relay *rl=(Relay *)opaque;DccGuideInfo info;uint32_t now=relay_now(rl);unsigned id=message->id;
    if(id==0x5200){++rl->st.own_5200;rl->dirty=1;return;}   /* our own start request, which the driver prints too */
    if(id==0x5203){++rl->st.rx_5203;rl->dirty=1;return;}
    if(id==0x5201)++rl->st.rx_5201;else if(id==0x5202)++rl->st.rx_5202;else if(id==0x5204)++rl->st.rx_5204;
    dcc_guide_message(&rl->guide,now,message,COMPONENT,&info);
    count_events(rl,info.events);
    if(info.result!=DCC_OK){++rl->st.rejected;rl->dirty=1;if(info.events)publish(rl);return;}
    ++rl->st.applied;rl->st.last_id=id;rl->st.ignored+=info.ignored;rl->dirty=1;
    if(!rl->seen){
        mark_seen(1);
        if(rl->have_loc){uint32_t after=now-rl->t_loc;rl->st.first_rx_after_loc=after?after:1u;}
        dcc_stage_event("rgi",dcc_stage_ms(),"first route guidance message of the phone applied, message id",1,id);stage_flush(rl);
    }
    if(id==0x5201){
        if(rl->have_5201){uint32_t gap=now-rl->t_5201;if(gap<0x80000000u&&gap>rl->st.max_gap_ms)rl->st.max_gap_ms=gap;}
        rl->t_5201=now;rl->have_5201=1;
        if(info.has_state){rl->st.last_state=(uint32_t)info.state;note_state(rl,info.state);}
        trace_5201(rl);
    }else trace_line(rl,id,0,0);
    publish(rl);
}
#undef mark_seen
/* Time passes while nothing is read: the verdicts may change (hide, end, forget). */
static void idle(Relay *rl){
    unsigned events;
    rl->soft_ms+=IDLE_MS;++rl->idle_ticks;
    events=dcc_guide_tick(&rl->guide,relay_now(rl));
    if(events){count_events(rl,events);publish(rl);}
    if(rl->marker_bad&&(rl->idle_ticks&7u)==0)markers_write(rl,rl->marker_bad);
    /* The counters go to the RAM file at most every 1.6 s while something counted, and every 12.8 s for the byte counter alone (the log grows all the time). */
    if(rl->dirty&&(rl->idle_ticks&15u)==0)stage_flush(rl);
    else if(rl->st.bytes!=rl->flushed_bytes&&(rl->idle_ticks&127u)==0)stage_flush(rl);
}
/* AID2 build: the log of the iAP2 driver. The radio starts mm-ipod with "-l/dev/shmem/iap2.log -vvvvvv" and nobody ever shortens that file; it only starts anew when the phone is
 * connected again. In the car it took 5 MB within a minute while covers came over, 8 MB in a quarter of an hour. Hours of driving with one connection would fill the memory of the
 * radio. The writer is this very process: its file number is found (same file, open for writing, standing at the end), put back to the start, and the file is emptied. First the
 * position, then the size: a line written in between is lost, but no hole is left. Everything was read before, and the reader keeps its state, so no message is cut in two for us.
 * When the writer is not found exactly once, nothing is touched. */
static int same_file(const uint32_t *a,const uint32_t *b){return a[0]==b[0]&&a[1]==b[1]&&a[4]==b[4];}   /* struct stat of QNX 6.5: ino, ino_hi, size, size_hi, dev */
static int log_writer(int own,off_t size){
    uint32_t mine[32],other[32];int fd,found=-1;
    memset(mine,0,sizeof(mine));
    if(fstat(own,mine)<0)return -1;
    for(fd=0;fd<IAP2_LOG_FDS;++fd){
        int flags;
        if(fd==own)continue;
        memset(other,0,sizeof(other));
        if(fstat(fd,other)<0||!same_file(mine,other))continue;
        flags=fcntl(fd,F_GETFL);
        if(flags==-1||!(flags&(O_WRONLY|O_RDWR))||lseek(fd,0,SEEK_CUR)!=size)continue;
        if(found>=0)return -1;
        found=fd;
    }
    return found;
}
/* 1 = the log was emptied, it is read from its start again */
static int log_trim(Relay *rl,off_t size){
    int writer,fd;off_t left;
    if(!rl->trim_at)rl->trim_at=IAP2_LOG_MOST;
    if(size<rl->trim_at||size!=rl->position||(rl->quiet<IAP2_LOG_QUIET&&size<2*IAP2_LOG_MOST))return 0;
    writer=log_writer(rl->fd,size);
    if(writer>=0&&lseek(writer,0,SEEK_SET)==0){
        fd=open(INPUT,O_WRONLY|O_TRUNC);
        if(fd>=0)close(fd);
        left=lseek(rl->fd,0,SEEK_END);
        if(left>=0&&left<size){
            rl->position=0;rl->trim_at=IAP2_LOG_MOST;++rl->st.trims;rl->dirty=1;
            if(rl->st.trims==1u)dcc_stage_event("rgi",dcc_stage_ms(),"the iAP2 driver log was emptied (it never stops growing), bytes",1,(uint32_t)size);
            return 1;
        }
        lseek(writer,size,SEEK_SET);
    }
    rl->trim_at=size+IAP2_LOG_MOST/4;++rl->st.trim_failed;rl->dirty=1;      /* tried again when it has grown further */
    if(rl->st.trim_failed==1u)dcc_stage_event("rgi",dcc_stage_ms(),"the iAP2 driver log could not be emptied, bytes",1,(uint32_t)size);
    return 0;
}
/* One pass of the loop. Returns how long to wait before the next one (0: call again at once, there was data). */
static unsigned relay_pump(Relay *rl){
    char chunk[2048];ssize_t bytes;size_t messages=0;off_t end;
    switch_poll(rl);
    if(rl->fd<0){
        rl->fd=open(INPUT,O_RDONLY);
        if(rl->fd<0){if(!rl->st.open_fail)rl->dirty=1;++rl->st.open_fail;if((rl->st.open_fail&7u)==1u)stage_flush(rl);return 250;}
        rl->position=0;dcc_log_init(&rl->reader);
        if(!rl->st.opened)dcc_stage_event("rgi",dcc_stage_ms(),"reading the iAP2 driver log (/dev/shmem/iap2.log)",0,0);
        else{session_next(rl);rl->fresh=1;}   /* opened again: the whole log is read once more from its start, so nothing of the old reading may stay */
        ++rl->st.opened;rl->dirty=1;
    }
    bytes=read(rl->fd,chunk,sizeof(chunk));
    if(bytes>0){
        rl->position+=bytes;rl->st.bytes+=(uint32_t)bytes;rl->quiet=0;
        (void)dcc_log_feed_marked(&rl->reader,chunk,(size_t)bytes,received,marked,rl,&messages);
        if(rl->reader.other_52){rl->st.rx_other+=rl->reader.other_52;rl->reader.other_52=0;rl->dirty=1;}
        return 0;
    }
    if(bytes<0){close(rl->fd);rl->fd=-1;return IDLE_MS;}
    idle(rl);
    ++rl->quiet;
    end=lseek(rl->fd,0,SEEK_END);
    if(end<0){close(rl->fd);rl->fd=-1;return IDLE_MS;}
    if(log_trim(rl,end)){}
    else if(end<rl->position){rl->position=0;dcc_log_init(&rl->reader);++rl->st.resets;session_next(rl);rl->fresh=1;}
    lseek(rl->fd,rl->position,SEEK_SET);
    return IDLE_MS;
}
static void *run(void *unused){
    (void)unused;
    relay_start(&relay);
    for(;;){unsigned wait=relay_pump(&relay);if(wait)delay(wait);}
    return NULL;
}
int dcc_relay_start(void){pthread_t thread;if(pthread_create(&thread,NULL,run,NULL)!=0)return -1;return pthread_detach(thread);}
