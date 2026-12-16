#include "dcc_log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#x);exit(1);}}while(0)
typedef struct{unsigned calls;uint16_t id;uint16_t fields;} Sink;
static void capture(void *context,const DccMessage *message){
    Sink *sink=(Sink *)context;sink->calls++;sink->id=message->id;sink->fields=message->count;
}
static void split_everywhere(void){
    const char text[]="noise --?-- [msgid=5201] CTRL[40 40 00 0b 52 01 00 05 00 01 01] CKSUM[aa]";
    size_t split;
    for(split=0;split<sizeof(text)-1;split++){
        DccLogReader reader;Sink sink={0};size_t count=99,second=99;
        dcc_log_init(&reader);
        CHECK(dcc_log_feed(&reader,text,split,capture,&sink,&count)==DCC_OK);
        CHECK(dcc_log_feed(&reader,text+split,sizeof(text)-1-split,capture,&sink,&second)==DCC_OK);
        CHECK(count+second==1&&sink.calls==1&&sink.id==0x5201&&sink.fields==1);
    }
    puts("PASS every split of stock CTRL diagnostic framing");
}
static void malformed_is_atomic(void){
    const char bad[]="CTRL[40 4x]",good[]="CTRL[40 40 00 06 52 01]";
    DccLogReader reader;Sink sink={0};size_t count=99;
    dcc_log_init(&reader);
    CHECK(dcc_log_feed(&reader,bad,sizeof(bad)-1,capture,&sink,&count)==DCC_FRAME);
    CHECK(count==0&&sink.calls==0&&reader.used==0&&!reader.capturing);
    CHECK(dcc_log_feed(&reader,good,sizeof(good)-1,capture,&sink,&count)==DCC_OK);
    CHECK(count==1&&sink.calls==1&&sink.id==0x5201);
    puts("PASS malformed capture reset and recovery");
}
/* Events in stream order: 'M' a message (with its id in the next slot), 'L' the location phrase, 'S' the link start phrase. */
typedef struct{unsigned n;unsigned kind[32];unsigned id[32];} Trace;
static void trace_message(void *context,const DccMessage *message){Trace *t=(Trace *)context;if(t->n<32){t->kind[t->n]='M';t->id[t->n]=message->id;t->n++;}}
static void trace_mark(void *context,DccLogMark mark){Trace *t=(Trace *)context;if(t->n<32){t->kind[t->n]=mark==DCC_LOG_MARK_LOCATION?'L':'S';t->id[t->n]=0;t->n++;}}
static void run_chunks(const char *text,size_t length,size_t chunk,Trace *t,DccLogReader *reader){
    size_t at;
    memset(t,0,sizeof(*t));dcc_log_init(reader);
    for(at=0;at<length;at+=chunk){
        size_t count=0,take=length-at<chunk?length-at:chunk;
        dcc_log_feed_marked(reader,text+at,take,trace_message,trace_mark,t,&count);
    }
}
static const char session_text[]=
    "TID01 RECV(    20): PKT(n=30) [1D00] StartIdentification: foo\n"
    "TID05 RECV(    12): PKT(n=60 HDR[FF 5A]) --?-- [msgid=5201] CTRL[40 40 00 0b 52 01 00 05 00 01 01] CKSUM[aa] )\n"
    "TID02 SEND(n=  85)[FFFB] LocationInformation: GPRMC\n"
    "--?-- [msgid=5200] CTRL[40 40 00 0C 52 00 00 06 00 00 00 10]\n"
    "--?-- [msgid=5202] CTRL[40 40 00 0c 52 02 00 06 00 01 00 03]\n"
    "TID02 SEND(n=  85)[FFFB] LocationInformation: GPRMC\n";
static void marks_in_order(void){
    static const unsigned kinds[]={'S','M','L','M','M','L'},ids[]={0,0x5201,0,0x5200,0x5202,0};
    size_t sizes[3]={1,7,2048},split,i,k;Trace t;DccLogReader reader;
    for(k=0;k<3;k++){
        run_chunks(session_text,sizeof(session_text)-1,sizes[k],&t,&reader);
        CHECK(t.n==6);
        for(i=0;i<6;i++)CHECK(t.kind[i]==kinds[i]&&t.id[i]==ids[i]);
    }
    /* every single split position of the whole text, two chunks */
    for(split=0;split<sizeof(session_text)-1;split++){
        size_t count=0;memset(&t,0,sizeof(t));dcc_log_init(&reader);
        dcc_log_feed_marked(&reader,session_text,split,trace_message,trace_mark,&t,&count);
        dcc_log_feed_marked(&reader,session_text+split,sizeof(session_text)-1-split,trace_message,trace_mark,&t,&count);
        CHECK(t.n==6);for(i=0;i<6;i++)CHECK(t.kind[i]==kinds[i]&&t.id[i]==ids[i]);
    }
    /* dcc_log_feed (no mark callback) sees the same messages and does not trip over the phrases */
    {size_t count=0;Sink sink={0};dcc_log_init(&reader);CHECK(dcc_log_feed(&reader,session_text,sizeof(session_text)-1,capture,&sink,&count)==DCC_OK&&count==3&&sink.calls==3);}
    /* a NULL mark callback with the marked entry point is allowed */
    {size_t count=0;Sink sink={0};dcc_log_init(&reader);CHECK(dcc_log_feed_marked(&reader,session_text,sizeof(session_text)-1,capture,NULL,&sink,&count)==DCC_OK&&count==3);}
    puts("PASS the two phrases arrive in stream order between the messages, in every split and with chunks of 1, 7 and 2048");
}
static unsigned count_marks(const char *text,unsigned *location,unsigned *link,size_t chunk){
    Trace t;DccLogReader reader;unsigned i;
    run_chunks(text,strlen(text),chunk,&t,&reader);*location=*link=0;
    for(i=0;i<t.n;i++){if(t.kind[i]=='L')++*location;if(t.kind[i]=='S')++*link;}
    return t.n;
}
static void marks_do_not_overmatch(void){
    static const struct{const char *text;unsigned location,link;} cases[]={
        {"[FFFA] StartLocationInformation",0,0},
        {"RECV [FFFB] LocationInformatio\n",0,0},
        {"RECV [FFFB]  LocationInformation\n",0,0},
        {"RECV [fffb] LocationInformation\n",0,0},
        {"RECV [1D01] StartIdentification\n",0,0},
        {"RECV [1D00] StartIdentificatio[1D00] StartIdentification\n",0,1},
        {"[[FFFB] LocationInformation",1,0},
        {"[FFFB] [FFFB] LocationInformation",1,0},
        {"[1D00] [1D00] [1D00] StartIdentification",0,1},
        {"[FFFB] LocationInformation[FFFB] LocationInformation",2,0},
        {"[1D00] StartIdentification[FFFB] LocationInformation[1D00] StartIdentification",1,2},
        {"[1D00] StartIdentification: [FFFB] LocationInformation (one line quoting both)",1,1},
        {"",0,0},
        {"[",0,0}
    };
    size_t i,k;size_t sizes[3]={1,7,2048};
    for(k=0;k<3;k++)for(i=0;i<sizeof(cases)/sizeof(cases[0]);i++){
        unsigned location,link;count_marks(cases[i].text,&location,&link,sizes[k]);
        if(location!=cases[i].location||link!=cases[i].link){fprintf(stderr,"case %u chunk %u: %u/%u\n",(unsigned)i,(unsigned)sizes[k],location,link);exit(1);}
    }
    puts("PASS near misses of both phrases are not marks, repeated opening brackets restart, back-to-back phrases count twice");
}
static void other_52_counts(void){
    DccLogReader reader;Trace t;size_t count;
    /* 0x5205 is no message this module knows: refused, counted, and the next good message still comes */
    static const char unknown[]="CTRL[40 40 00 06 52 05] CTRL[40 40 00 06 52 01]";
    /* wrong length inside a 0x52xx frame */
    static const char torn[]="CTRL[40 40 00 0f 52 01 00 05 00 01 01] CTRL[40 40 00 06 52 04]";
    /* not a 0x52xx message: refused, not counted */
    static const char foreign[]="CTRL[40 40 00 06 1d 00] CTRL[40 4x] CTRL[40 40]";
    memset(&t,0,sizeof(t));dcc_log_init(&reader);count=0;
    dcc_log_feed_marked(&reader,unknown,sizeof(unknown)-1,trace_message,trace_mark,&t,&count);
    CHECK(reader.other_52==1&&count==1&&t.n==1&&t.id[0]==0x5201);
    reader.other_52=0;
    dcc_log_feed_marked(&reader,torn,sizeof(torn)-1,trace_message,trace_mark,&t,&count);
    CHECK(reader.other_52==1);
    reader.other_52=0;
    dcc_log_feed_marked(&reader,foreign,sizeof(foreign)-1,trace_message,trace_mark,&t,&count);
    CHECK(reader.other_52==0);
    /* the counter lives with the reader: the owner resets it, a re-init clears it */
    dcc_log_feed_marked(&reader,unknown,sizeof(unknown)-1,trace_message,trace_mark,&t,&count);CHECK(reader.other_52==1);dcc_log_init(&reader);CHECK(reader.other_52==0&&reader.location_match==0&&reader.link_match==0);
    puts("PASS refused 0x52xx frames are counted for the owner, other refusals are not");
}
static void argument_errors(void){
    DccLogReader reader;size_t count=0;
    dcc_log_init(&reader);
    CHECK(dcc_log_feed_marked(NULL,"x",1,NULL,NULL,NULL,&count)==DCC_ARGUMENT);
    CHECK(dcc_log_feed_marked(&reader,NULL,1,NULL,NULL,NULL,&count)==DCC_ARGUMENT);
    CHECK(dcc_log_feed_marked(&reader,"x",1,NULL,NULL,NULL,NULL)==DCC_ARGUMENT);
    CHECK(dcc_log_feed_marked(&reader,NULL,0,NULL,NULL,NULL,&count)==DCC_OK&&count==0);
    puts("PASS argument checks of the marked entry point");
}
int main(void){split_everywhere();malformed_is_atomic();marks_in_order();marks_do_not_overmatch();other_52_counts();argument_errors();puts("LOG READER TESTS PASSED");return 0;}
