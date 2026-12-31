/* Host test (hosted libc, no radio) for include/dcc_hif.h: the frames between the telephone program and the radio module.
 * Every buffer handed to the header ENDS exactly at an inaccessible page: one byte read or written too far is a crash here, not a guess.
 * Proven here: round trip of every builder through the parsers; every cut of every frame type is an error; oversized length fields; the device
 * address of 0x0402 / 0x0407 / 0x0409 reaches no parsed structure; the journal helper gives length and yes/no only; the counter table. */
#include "dcc_hif.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>   /* the repo's own include/string.h (memcpy, memset, memcmp, strlen only) */
#include <sys/mman.h>
#include <unistd.h>

static int failures,checks;
static void check(int ok,const char *what){checks++;printf("%s%s\n",ok?"  ok   ":"  FAIL ",what);if(!ok)failures++;}

/* ---- the guard ---- */
static unsigned char *region;static size_t region_size;
static void guard_setup(void){
    size_t page=(size_t)sysconf(_SC_PAGESIZE);
    region_size=((3u*(DCC_HIF_MAX_PAYLOAD+64u))/page+1u)*page;
    region=mmap(0,region_size+page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
    if(region==MAP_FAILED){perror("mmap");exit(2);}
    if(mprotect(region+region_size,page,PROT_NONE)!=0){perror("mprotect");exit(2);}
}
/* n bytes whose last byte is the last accessible one; n = 0 gives the address of the forbidden page itself */
static unsigned char *at_end(size_t n){return region+region_size-n;}
static unsigned char *put_at_end(const unsigned char *bytes,size_t n){unsigned char *p=at_end(n);if(n)memcpy(p,bytes,n);return p;}

/* a frame made by the test itself, through the ONE header function of dcc_hif.h (so a changed header layout moves the samples with it) */
static size_t frame_of(unsigned char *out,unsigned id,const unsigned char *payload,unsigned length){
    dcc_hif_hdr_put(out,id,length);
    if(length)memcpy(out+DCC_HIF_HDR_LEN,payload,length);
    return DCC_HIF_HDR_LEN+length;
}

/* ---- the samples: one whole, valid frame per type ---- */
/* marker bytes stand where the device address is; no other byte of these samples has one of these six values */
#define M0 0xA5
#define M1 0x5A
#define M2 0xC3
#define M3 0x3C
#define M4 0x96
#define M5 0x69
static const unsigned char marker[6]={M0,M1,M2,M3,M4,M5};
static const unsigned char pay_start[]={0x01,0x23,0x00,0x07};
static const unsigned char pay_auth_req[]={M0,M1,M2,M3,M4,M5,0x00,0x00,0x00,0x01};
static const unsigned char pay_auth_rsp[]={M5,M4,M3,M2,M1,M0,0x00,0x00,0x00,0x01,0x01};
static const unsigned char pay_connect[]={0x80,M0,M1,M2,M3,M4,M5,0x00,0x00,0x00,0x01,0x02};
static const unsigned char pay_disc_ind[]={0x00,M0,M1,M2,M3,M4,M5,0x13,0x00,0x00,0x00,0x01,0x02};
static const unsigned char pay_data[]={0x01,0x00,0x08,0xFF,0x55,0x02,0x00,0xEE,0x10,0x41,0x42};
static const unsigned char pay_flow[]={0x01,0x01};
static const unsigned char pay_confirm[]={0x01,0x07};
static const unsigned char pay_service[]={0x01,0x00,0x06,0x01,0x11,0x01,0x01,0x11,0x01};
static const unsigned char pay_disc_req[]={0x00,0x00,0x00,0x01,0x02};

enum{K_START,K_AUTH_REQ,K_AUTH_RSP,K_CONNECT,K_DISC_IND,K_DATA_IN,K_DATA_OUT,K_FLOW,K_CONFIRM_SID,K_CONFIRM_DATA,K_SERVICE,K_DISC_REQ,K_COUNT};
struct sample{const char *name;unsigned id;const unsigned char *payload;unsigned length;};
static const struct sample samples[K_COUNT]={
    {"0x0401 start",DCC_HIF_ID_START,pay_start,sizeof pay_start},
    {"0x0402 authorisation request",DCC_HIF_ID_AUTH,pay_auth_req,sizeof pay_auth_req},
    {"0x0402 authorisation reply",DCC_HIF_ID_AUTH,pay_auth_rsp,sizeof pay_auth_rsp},
    {"0x0407 connect",DCC_HIF_ID_CONNECT,pay_connect,sizeof pay_connect},
    {"0x0409 disconnect indication",DCC_HIF_ID_DISC_IND,pay_disc_ind,sizeof pay_disc_ind},
    {"0x6300 data",DCC_HIF_ID_DATA,pay_data,sizeof pay_data},
    {"0x6200 data send",DCC_HIF_ID_DATA_SEND,pay_data,sizeof pay_data},
    {"0x6302 flow control",DCC_HIF_ID_FLOW,pay_flow,sizeof pay_flow},
    {"0x6205 confirm",DCC_HIF_ID_SERVICE_ID,pay_confirm,sizeof pay_confirm},
    {"0x6200 confirm",DCC_HIF_ID_DATA_SEND,pay_confirm,sizeof pay_confirm},
    {"0x6205 service identifier set",DCC_HIF_ID_SERVICE_ID,pay_service,sizeof pay_service},
    {"0x0309 disconnect",DCC_HIF_ID_DISCONNECT,pay_disc_req,sizeof pay_disc_req},
};
/* the typed parser of a sample kind; the result structure is written into a caller area that was filled before */
union parsed{struct dcc_hif_start start;struct dcc_hif_auth_req auth_req;struct dcc_hif_auth_rsp auth_rsp;struct dcc_hif_connect connect;
    struct dcc_hif_disc_ind disc_ind;struct dcc_hif_data data;struct dcc_hif_flow flow;struct dcc_hif_confirm confirm;
    struct dcc_hif_service_id service;struct dcc_hif_disconnect disconnect;};
static int parse_kind(int kind,const struct dcc_hif_frame *f,union parsed *u){
    switch(kind){
    case K_START:return dcc_hif_parse_start(f,&u->start);
    case K_AUTH_REQ:return dcc_hif_parse_auth_req(f,&u->auth_req);
    case K_AUTH_RSP:return dcc_hif_parse_auth_rsp(f,&u->auth_rsp);
    case K_CONNECT:return dcc_hif_parse_connect(f,&u->connect);
    case K_DISC_IND:return dcc_hif_parse_disc_ind(f,&u->disc_ind);
    case K_DATA_IN:case K_DATA_OUT:return dcc_hif_parse_data(f,&u->data);
    case K_FLOW:return dcc_hif_parse_flow(f,&u->flow);
    case K_CONFIRM_SID:case K_CONFIRM_DATA:return dcc_hif_parse_confirm(f,&u->confirm);
    case K_SERVICE:return dcc_hif_parse_service_id(f,&u->service);
    default:return dcc_hif_parse_disconnect(f,&u->disconnect);
    }
}
static int all_bytes(const void *p,size_t n,unsigned char v){const unsigned char *b=p;size_t i;for(i=0;i<n;i++)if(b[i]!=v)return 0;return 1;}
static int has_byte(const void *p,unsigned char v,size_t n){const unsigned char *b=p;size_t i;for(i=0;i<n;i++)if(b[i]==v)return 1;return 0;}
static int has_marker_byte(const void *p,size_t n){const unsigned char *b=p;size_t i,k;for(i=0;i<n;i++)for(k=0;k<6;k++)if(b[i]==marker[k])return 1;return 0;}

/* build with the room EXACT at the guard, then read back as exactly one frame, also at the guard */
static int one_at_guard(const unsigned char *bytes,size_t n,struct dcc_hif_frame *f){return dcc_hif_one(put_at_end(bytes,n),n,f);}

static void test_round_trips(void){
    unsigned char local[1024];struct dcc_hif_frame f;int n;
    printf("round trips\n");
    {   /* 0x6205, both identifiers 16 bit (factory) */
        struct dcc_hif_service_id s;unsigned char *o=at_end(13);
        n=dcc_hif_build_service_id_factory(o,13,1);
        check(n==13&&dcc_hif_one(o,13,&f)==1&&f.id==0x6205&&f.length==9&&dcc_hif_parse_service_id(&f,&s)==1&&s.instance==1&&s.first_bytes==2&&s.service_bytes==2
              &&s.first[0]==0x11&&s.first[1]==0x01&&s.service[0]==0x11&&s.service[1]==0x01&&s.factory==1
              &&memcmp(f.payload,pay_service,sizeof pay_service)==0,"0x6205 factory identifier: 13 bytes, block 6, both 0x1101, flagged as factory");
    }
    {   /* 0x6205, 16 bit + 128 bit, and 32 bit + 32 bit, 128 + 128 (the largest block, 34) */
        static const unsigned char first16[2]={0x11,0x01};unsigned char u128[16],u32[4]={0xDE,0xAD,0xBE,0xEF};struct dcc_hif_service_id s;unsigned i;unsigned char *o;
        for(i=0;i<16;i++)u128[i]=(unsigned char)(0x10+i);
        o=at_end(4+3+20);n=dcc_hif_build_service_id(o,27,0,first16,2,u128,16);
        check(n==27&&dcc_hif_one(o,27,&f)==1&&dcc_hif_parse_service_id(&f,&s)==1&&s.instance==0&&s.first_bytes==2&&s.service_bytes==16&&memcmp(s.first,first16,2)==0
              &&memcmp(s.service,u128,16)==0&&s.factory==0&&f.payload[1]==0&&f.payload[2]==20&&f.payload[3]==1&&f.payload[6]==3,"0x6205 with a 128 bit service identifier: types 1 and 3, block 20, bytes unchanged");
        o=at_end(4+3+10);n=dcc_hif_build_service_id(o,17,2,u32,4,u32,4);
        check(n==17&&dcc_hif_one(o,17,&f)==1&&dcc_hif_parse_service_id(&f,&s)==1&&s.first_bytes==4&&s.service_bytes==4&&memcmp(s.service,u32,4)==0&&f.payload[3]==2,"0x6205 with two 32 bit identifiers: type 2");
        o=at_end(4+3+34);n=dcc_hif_build_service_id(o,41,255,u128,16,u128,16);
        check(n==41&&dcc_hif_one(o,41,&f)==1&&dcc_hif_parse_service_id(&f,&s)==1&&s.instance==255&&s.first_bytes==16&&s.service_bytes==16&&dcc_hif_be16(f.payload+1)==34,"0x6205 with two 128 bit identifiers: the largest block, 34");
        check(dcc_hif_build_service_id(local,sizeof local,0,first16,3,u128,16)==DCC_HIF_E_ARG&&dcc_hif_build_service_id(local,sizeof local,0,first16,2,u128,0)==DCC_HIF_E_ARG
              &&dcc_hif_build_service_id(local,sizeof local,0,NULL,2,u128,16)==DCC_HIF_E_ARG&&dcc_hif_build_service_id(local,sizeof local,256,first16,2,u128,16)==DCC_HIF_E_ARG,"0x6205: identifier sizes other than 2/4/16, NULL and instance 256 are refused");
    }
    {   /* 0x6200: 1 byte, a middle size, and the largest chunk */
        unsigned char data[DCC_HIF_TX_CHUNK];struct dcc_hif_data d;unsigned i;unsigned char *o;int ok=1;static const unsigned sizes[]={1,2,200,666,667};
        for(i=0;i<sizeof data;i++)data[i]=(unsigned char)(i*7u+3u);
        for(i=0;i<5;i++){
            size_t total=4u+3u+sizes[i];o=at_end(total);
            /* first the SOURCE at the guard (the builder reads no byte too many), then the TARGET at the guard (it writes none too many) */
            n=dcc_hif_build_data_send(local,sizeof local,1,put_at_end(data,sizes[i]),sizes[i]);
            if(n!=(int)total||memcmp(local+7,data,sizes[i])!=0)ok=0;
            n=dcc_hif_build_data_send(o,total,1,data,sizes[i]);
            if(!(n==(int)total&&dcc_hif_one(o,total,&f)==1&&f.id==0x6200&&dcc_hif_parse_data(&f,&d)==1&&d.id==0x6200&&d.first==1&&d.length==sizes[i]&&memcmp(d.data,data,sizes[i])==0))ok=0;
        }
        check(ok,"0x6200 data send with 1, 2, 200, 666 and 667 bytes: instance, length and every byte come back");
        check(dcc_hif_build_data_send(local,sizeof local,1,data,0)==DCC_HIF_E_ARG&&dcc_hif_build_data_send(region,region_size,1,data,668)==DCC_HIF_E_ARG
              &&dcc_hif_build_data_send(local,sizeof local,1,NULL,4)==DCC_HIF_E_ARG&&dcc_hif_build_data_send(local,sizeof local,256,data,4)==DCC_HIF_E_ARG,"0x6200: an empty chunk, 668 bytes, NULL and instance 256 are refused");
    }
    {   struct dcc_hif_flow w;unsigned char *o=at_end(6);
        n=dcc_hif_build_flow_rsp(o,6,1,0);
        check(n==6&&dcc_hif_one(o,6,&f)==1&&f.id==0x6302&&dcc_hif_parse_flow(&f,&w)==1&&w.instance==1&&w.value==0&&w.pause==0,"0x6302 answer, value 0: instance 1, no pause");
        n=dcc_hif_build_flow_rsp(o,6,0,5);
        check(n==6&&dcc_hif_one(o,6,&f)==1&&dcc_hif_parse_flow(&f,&w)==1&&w.instance==0&&w.value==5&&w.pause==1,"0x6302 answer, value 5: pause");
        check(dcc_hif_build_flow_rsp(local,sizeof local,256,0)==DCC_HIF_E_ARG&&dcc_hif_build_flow_rsp(local,sizeof local,0,256)==DCC_HIF_E_ARG,"0x6302: values above one byte are refused");
    }
    {   struct dcc_hif_disconnect x;unsigned char *o=at_end(9);
        n=dcc_hif_build_disconnect(o,9,2);
        check(n==9&&dcc_hif_one(o,9,&f)==1&&f.id==0x0309&&dcc_hif_parse_disconnect(&f,&x)==1&&x.function==1&&x.instance==2&&memcmp(f.payload,pay_disc_req,5)==0,"0x0309 disconnect: function 1 (serial only), instance 2");
        check(dcc_hif_build_disconnect(local,sizeof local,256)==DCC_HIF_E_ARG,"0x0309: instance 256 is refused");
    }
    {   /* the header: what the builder wrote is what the ONE header function reads, and the two bytes of each field are really different */
        unsigned id=0,length=0;unsigned char h[4];
        dcc_hif_hdr_put(h,0x6205,0x0123);dcc_hif_hdr_get(h,&id,&length);
        check(id==0x6205&&length==0x0123&&h[0]==0x05&&h[1]==0x62&&h[2]==0x23&&h[3]==0x01,"header: id and length low byte first (the assumed layout), put and get agree");
    }
}

static void test_builder_room(void){
    /* every room from 0 to one byte short: refused, and not one byte written (the area sits at the guard, so a write past it would crash) */
    static const unsigned char first16[2]={0x11,0x01};unsigned char u128[16];unsigned char data[32];int ok[4]={1,1,1,1};size_t room;unsigned i;
    printf("builders and their room\n");
    for(i=0;i<16;i++)u128[i]=(unsigned char)i;
    for(i=0;i<32;i++)data[i]=(unsigned char)(i+1);
    for(room=0;room<27;room++){unsigned char *o=at_end(room);memset(o,0xEE,room);
        if(dcc_hif_build_service_id(o,room,0,first16,2,u128,16)!=DCC_HIF_E_ROOM||!all_bytes(o,room,0xEE))ok[0]=0;}
    for(room=0;room<4+3+32;room++){unsigned char *o=at_end(room);memset(o,0xEE,room);
        if(dcc_hif_build_data_send(o,room,1,data,32)!=DCC_HIF_E_ROOM||!all_bytes(o,room,0xEE))ok[1]=0;}
    for(room=0;room<6;room++){unsigned char *o=at_end(room);memset(o,0xEE,room);
        if(dcc_hif_build_flow_rsp(o,room,1,1)!=DCC_HIF_E_ROOM||!all_bytes(o,room,0xEE))ok[2]=0;}
    for(room=0;room<9;room++){unsigned char *o=at_end(room);memset(o,0xEE,room);
        if(dcc_hif_build_disconnect(o,room,1)!=DCC_HIF_E_ROOM||!all_bytes(o,room,0xEE))ok[3]=0;}
    check(ok[0],"0x6205: every room from 0 to 26 of 27 is refused and nothing is written");
    check(ok[1],"0x6200: every room from 0 to 38 of 39 is refused and nothing is written");
    check(ok[2],"0x6302: every room from 0 to 5 of 6 is refused and nothing is written");
    check(ok[3],"0x0309: every room from 0 to 8 of 9 is refused and nothing is written");
    check(dcc_hif_build_disconnect(NULL,64,1)==DCC_HIF_E_ARG&&dcc_hif_build_flow_rsp(NULL,64,1,1)==DCC_HIF_E_ARG&&dcc_hif_build_data_send(NULL,64,1,data,4)==DCC_HIF_E_ARG
          &&dcc_hif_build_service_id_factory(NULL,64,1)==DCC_HIF_E_ARG,"builders: no buffer is refused");
    {   /* more room than needed: only the frame is written */
        unsigned char *o=at_end(20);memset(o,0xEE,20);
        check(dcc_hif_build_disconnect(o,20,1)==9&&all_bytes(o+9,11,0xEE),"builders: with room to spare only the frame itself is written");
    }
}

static void test_samples_parse(void){
    /* the whole samples are good, and carry the values that were put in */
    unsigned char raw[64];struct dcc_hif_frame f;union parsed u;size_t n;int k,ok=1;
    printf("whole frames\n");
    for(k=0;k<K_COUNT;k++){n=frame_of(raw,samples[k].id,samples[k].payload,samples[k].length);
        if(one_at_guard(raw,n,&f)!=1||f.id!=samples[k].id||f.length!=samples[k].length||parse_kind(k,&f,&u)!=1){ok=0;printf("    bad: %s\n",samples[k].name);}}
    check(ok,"all twelve sample frames are split and parsed");
    n=frame_of(raw,DCC_HIF_ID_START,pay_start,sizeof pay_start);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_start(&f,&u.start)==1&&u.start.has_version==1&&u.start.version==0x0123&&u.start.length==4,"0x0401: version 0x0123 from the first two bytes, length 4");
    n=frame_of(raw,DCC_HIF_ID_AUTH,pay_auth_req,sizeof pay_auth_req);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_auth_req(&f,&u.auth_req)==1&&u.auth_req.service_mask==1&&u.auth_req.serial==1,"0x0402 request: service mask 1, serial bit set");
    {unsigned char p[10];memcpy(p,pay_auth_req,10);p[6]=0x12;p[7]=0x34;p[8]=0x56;p[9]=0x78;n=frame_of(raw,DCC_HIF_ID_AUTH,p,10);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_auth_req(&f,&u.auth_req)==1&&u.auth_req.service_mask==0x12345678u&&u.auth_req.serial==0,"0x0402 request: mask 0x12345678 high byte first, serial bit clear");}
    n=frame_of(raw,DCC_HIF_ID_AUTH,pay_auth_rsp,sizeof pay_auth_rsp);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_auth_rsp(&f,&u.auth_rsp)==1&&u.auth_rsp.function==1&&u.auth_rsp.accept==1,"0x0402 reply: function 1, accept 1");
    n=frame_of(raw,DCC_HIF_ID_CONNECT,pay_connect,sizeof pay_connect);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_connect(&f,&u.connect)==1&&u.connect.status==0x80&&u.connect.function==1&&u.connect.instance==2&&u.connect.ok==1&&u.connect.serial==1,"0x0407: status 0x80 = success, function 1, instance 2");
    {unsigned char p[12];memcpy(p,pay_connect,12);p[0]=0x00;n=frame_of(raw,DCC_HIF_ID_CONNECT,p,12);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_connect(&f,&u.connect)==1&&u.connect.ok==1,"0x0407: status 0x00 = success");
     p[0]=0x04;p[10]=0x10;n=frame_of(raw,DCC_HIF_ID_CONNECT,p,12);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_connect(&f,&u.connect)==1&&u.connect.ok==0&&u.connect.status==4&&u.connect.function==0x10&&u.connect.serial==0,"0x0407: status 4 = no success; function 0x10 is not the serial one");}
    n=frame_of(raw,DCC_HIF_ID_DISC_IND,pay_disc_ind,sizeof pay_disc_ind);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_disc_ind(&f,&u.disc_ind)==1&&u.disc_ind.status==0&&u.disc_ind.reason==0x13&&u.disc_ind.function==1&&u.disc_ind.instance==2&&u.disc_ind.serial==1,"0x0409: status 0, reason 0x13, function 1, instance 2");
    n=frame_of(raw,DCC_HIF_ID_DATA,pay_data,sizeof pay_data);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_data(&f,&u.data)==1&&u.data.id==0x6300&&u.data.first==1&&u.data.length==8&&u.data.data==f.payload+3&&u.data.data[7]==0x42,"0x6300: first byte 1, 8 data bytes, the pointer shows into the caller's buffer");
    {static const unsigned char empty[3]={0x01,0x00,0x00};n=frame_of(raw,DCC_HIF_ID_DATA,empty,3);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_data(&f,&u.data)==1&&u.data.length==0,"0x6300 with no data bytes: length 0, nothing behind the frame is touched");}
    n=frame_of(raw,DCC_HIF_ID_FLOW,pay_flow,sizeof pay_flow);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_flow(&f,&u.flow)==1&&u.flow.instance==1&&u.flow.value==1&&u.flow.pause==1,"0x6302: instance 1, pause");
    n=frame_of(raw,DCC_HIF_ID_SERVICE_ID,pay_confirm,sizeof pay_confirm);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_confirm(&f,&u.confirm)==1&&u.confirm.id==0x6205&&u.confirm.instance==1&&u.confirm.status==DCC_HIF_STATUS_BUSY,"0x6205 confirm: instance 1, status 7 (busy)");
    n=frame_of(raw,DCC_HIF_ID_DATA_SEND,pay_confirm,sizeof pay_confirm);one_at_guard(raw,n,&f);
    check(dcc_hif_parse_confirm(&f,&u.confirm)==1&&u.confirm.id==0x6200&&u.confirm.status==7,"0x6200 confirm: same layout, the id is kept");
    /* a parser asked for another id says so and copies nothing */
    {int wrong=1;struct dcc_hif_frame g;
     n=frame_of(raw,0x0408,pay_connect,sizeof pay_connect);one_at_guard(raw,n,&g);
     for(k=0;k<K_COUNT;k++){memset(&u,0x77,sizeof u);if(parse_kind(k,&g,&u)!=DCC_HIF_E_ID||!all_bytes(&u,sizeof u,0x77))wrong=0;}
     check(wrong,"id 0x0408 (not a disconnect): every parser answers 'not my id' and writes nothing");}
    {struct dcc_hif_connect c;n=frame_of(raw,DCC_HIF_ID_CONNECT,pay_connect,sizeof pay_connect);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_connect(NULL,&c)==DCC_HIF_E_ARG&&dcc_hif_parse_connect(&f,NULL)==DCC_HIF_E_ARG&&dcc_hif_parse_data(&f,NULL)==DCC_HIF_E_ARG&&dcc_hif_parse_start(NULL,NULL)==DCC_HIF_E_ARG,"parsers: NULL is refused");}
}

static void test_truncated(void){
    /* every cut of every sample frame, the cut buffer ending at the guard */
    unsigned char raw[64];int k,ok_one=1,ok_next=1,ok_inner=1,ok_long=1;size_t n,cut;
    printf("truncated input\n");
    for(k=0;k<K_COUNT;k++){
        n=frame_of(raw,samples[k].id,samples[k].payload,samples[k].length);
        for(cut=0;cut<n;cut++){
            struct dcc_hif_frame f;size_t pos=0;int r;const unsigned char *b=put_at_end(raw,cut);
            memset(&f,0x77,sizeof f);
            if(dcc_hif_one(b,cut,&f)!=DCC_HIF_E_SHORT||!all_bytes(&f,sizeof f,0x77)){ok_one=0;printf("    one: %s cut %u\n",samples[k].name,(unsigned)cut);}
            r=dcc_hif_next(b,cut,&pos,&f);
            if(r!=(cut?DCC_HIF_E_SHORT:DCC_HIF_END)||pos!=0||!all_bytes(&f,sizeof f,0x77)){ok_next=0;printf("    next: %s cut %u\n",samples[k].name,(unsigned)cut);}
        }
        /* a frame that is whole but whose payload is shorter than the layout: the typed parser refuses and writes nothing */
        if(k!=K_START)for(cut=0;cut<samples[k].length;cut++){
            struct dcc_hif_frame f;union parsed u;size_t m=frame_of(raw,samples[k].id,samples[k].payload,(unsigned)cut);int r;
            memset(&u,0x77,sizeof u);
            if(one_at_guard(raw,m,&f)!=1){ok_inner=0;continue;}
            r=parse_kind(k,&f,&u);
            if(r!=DCC_HIF_E_SHORT||!all_bytes(&u,sizeof u,0x77)){ok_inner=0;printf("    inner: %s payload %u gives %d\n",samples[k].name,(unsigned)cut,r);}
        }
        /* one byte more than the layout: another layout than assumed, nothing is copied (this is what keeps a shifted address out) */
        if(k!=K_START){
            struct dcc_hif_frame f;union parsed u;unsigned char longer[40];size_t m;int r;
            memcpy(longer,samples[k].payload,samples[k].length);longer[samples[k].length]=0x00;
            m=frame_of(raw,samples[k].id,longer,samples[k].length+1);
            memset(&u,0x77,sizeof u);
            r=one_at_guard(raw,m,&f)==1?parse_kind(k,&f,&u):0;
            if(r!=DCC_HIF_E_LAYOUT||!all_bytes(&u,sizeof u,0x77)){ok_long=0;printf("    long: %s gives %d\n",samples[k].name,r);}
        }
    }
    check(ok_one,"every cut (0 to full-1) of all twelve frames: 'exactly one frame' reports truncated, the frame structure stays untouched, the guard is not hit");
    check(ok_next,"every cut of all twelve frames: the splitter reports end at 0 bytes and truncated otherwise, position and frame stay untouched");
    check(ok_inner,"every shortened payload (0 to full-1) of the eleven fixed layouts: the typed parser reports truncated and writes nothing");
    check(ok_long,"one byte too many in each of the eleven fixed layouts: 'layout', nothing is written");
    {   /* the lenient one: 0x0401 */
        struct dcc_hif_frame f;struct dcc_hif_start s;int ok=1;
        for(cut=0;cut<2;cut++){size_t m=frame_of(raw,DCC_HIF_ID_START,pay_start,(unsigned)cut);one_at_guard(raw,m,&f);
            if(dcc_hif_parse_start(&f,&s)!=1||s.has_version!=0||s.version!=0||s.length!=cut)ok=0;}
        check(ok,"0x0401 with 0 or 1 payload bytes: accepted, no version, nothing behind the frame is read");
    }
    {   /* several frames in one buffer, then an incomplete rest */
        unsigned char *b;size_t pos=0,total=0;struct dcc_hif_frame f;int r1,r2,r3,r4;size_t before;
        total+=frame_of(raw+total,DCC_HIF_ID_START,pay_start,sizeof pay_start);
        total+=frame_of(raw+total,DCC_HIF_ID_FLOW,pay_flow,sizeof pay_flow);
        total+=frame_of(raw+total,0x1234,NULL,0);
        b=put_at_end(raw,total);
        r1=dcc_hif_next(b,total,&pos,&f);r1=r1==1&&f.id==0x0401&&f.length==4&&pos==8;
        r2=dcc_hif_next(b,total,&pos,&f);r2=r2==1&&f.id==0x6302&&f.length==2&&pos==14;
        r3=dcc_hif_next(b,total,&pos,&f);r3=r3==1&&f.id==0x1234&&f.length==0&&pos==18;
        r4=dcc_hif_next(b,total,&pos,&f)==DCC_HIF_END&&pos==18;
        check(r1&&r2&&r3&&r4,"three frames in one buffer (one with no payload): split in order, then 'end'");
        check(dcc_hif_one(b,total,&f)==DCC_HIF_E_LAYOUT,"'exactly one frame' on a buffer with three: layout");
        raw[total]=0x01;raw[total+1]=0x04;b=put_at_end(raw,total+2);pos=0;
        (void)dcc_hif_next(b,total+2,&pos,&f);(void)dcc_hif_next(b,total+2,&pos,&f);(void)dcc_hif_next(b,total+2,&pos,&f);before=pos;
        check(dcc_hif_next(b,total+2,&pos,&f)==DCC_HIF_E_SHORT&&pos==before,"two stray bytes behind the third frame: truncated, the position stays");
        pos=total+3;
        check(dcc_hif_next(b,total+2,&pos,&f)==DCC_HIF_E_ARG&&dcc_hif_next(NULL,4,&pos,&f)==DCC_HIF_E_ARG&&dcc_hif_next(b,4,NULL,&f)==DCC_HIF_E_ARG&&dcc_hif_next(b,4,&pos,NULL)==DCC_HIF_E_ARG
              &&dcc_hif_one(b,total,NULL)==DCC_HIF_E_ARG,"splitter: a position behind the buffer and NULL are refused");
    }
}

static void test_oversized(void){
    unsigned char *big=malloc(DCC_HIF_HDR_LEN+DCC_HIF_MAX_PAYLOAD+2u);struct dcc_hif_frame f;size_t pos;unsigned char raw[64];size_t n;
    printf("oversized length fields\n");
    if(!big)exit(2);
    memset(big,0x11,DCC_HIF_HDR_LEN+DCC_HIF_MAX_PAYLOAD+2u);
    dcc_hif_hdr_put(big,0x0777,DCC_HIF_MAX_PAYLOAD);
    check(dcc_hif_one(put_at_end(big,DCC_HIF_HDR_LEN+DCC_HIF_MAX_PAYLOAD),DCC_HIF_HDR_LEN+DCC_HIF_MAX_PAYLOAD,&f)==1&&f.length==DCC_HIF_MAX_PAYLOAD,"a frame with exactly the largest payload (4096) is accepted");
    dcc_hif_hdr_put(big,0x0777,DCC_HIF_MAX_PAYLOAD+1u);pos=0;memset(&f,0x77,sizeof f);
    check(dcc_hif_next(put_at_end(big,DCC_HIF_HDR_LEN+DCC_HIF_MAX_PAYLOAD+1u),DCC_HIF_HDR_LEN+DCC_HIF_MAX_PAYLOAD+1u,&pos,&f)==DCC_HIF_E_BIG&&pos==0&&all_bytes(&f,sizeof f,0x77),
          "length field 4097 with all its bytes present: 'too big', nothing filled");
    dcc_hif_hdr_put(raw,0x6300,0xFFFFu);pos=0;
    check(dcc_hif_next(put_at_end(raw,4),4,&pos,&f)==DCC_HIF_E_BIG&&dcc_hif_one(put_at_end(raw,4),4,&f)==DCC_HIF_E_BIG,"length field 0xFFFF on a 4 byte buffer: 'too big', the guard is not hit");
    dcc_hif_hdr_put(raw,0x6300,9u);pos=0;
    check(dcc_hif_next(put_at_end(raw,12),12,&pos,&f)==DCC_HIF_E_SHORT&&pos==0,"length field 9 with 8 bytes present: truncated");
    {   /* inner length fields of the data frames */
        unsigned char p[16];struct dcc_hif_data d;int r;
        memcpy(p,pay_data,sizeof pay_data);p[1]=0xFF;p[2]=0xFF;n=frame_of(raw,DCC_HIF_ID_DATA,p,sizeof pay_data);one_at_guard(raw,n,&f);
        memset(&d,0x77,sizeof d);r=dcc_hif_parse_data(&f,&d);
        check(r==DCC_HIF_E_SHORT&&all_bytes(&d,sizeof d,0x77),"0x6300 whose inner length says 65535 in an 11 byte payload: truncated, no pointer handed out");
        p[1]=0x00;p[2]=0x09;n=frame_of(raw,DCC_HIF_ID_DATA,p,sizeof pay_data);one_at_guard(raw,n,&f);
        memset(&d,0x77,sizeof d);r=dcc_hif_parse_data(&f,&d);
        check(r==DCC_HIF_E_SHORT&&all_bytes(&d,sizeof d,0x77),"0x6300 whose inner length is one more than is there: truncated");
        p[2]=0x07;n=frame_of(raw,DCC_HIF_ID_DATA_SEND,p,sizeof pay_data);one_at_guard(raw,n,&f);
        memset(&d,0x77,sizeof d);r=dcc_hif_parse_data(&f,&d);
        check(r==DCC_HIF_E_LAYOUT&&all_bytes(&d,sizeof d,0x77),"0x6200 whose inner length is one less than is there: layout");
    }
    {   /* the block of 0x6205 */
        unsigned char p[48];struct dcc_hif_service_id s;unsigned i;
        memcpy(p,pay_service,sizeof pay_service);p[1]=0xFF;p[2]=0xFF;n=frame_of(raw,DCC_HIF_ID_SERVICE_ID,p,sizeof pay_service);one_at_guard(raw,n,&f);
        check(dcc_hif_parse_service_id(&f,&s)==DCC_HIF_E_SHORT,"0x6205 whose block length says 65535: truncated");
        memcpy(p,pay_service,sizeof pay_service);p[3]=0x03;n=frame_of(raw,DCC_HIF_ID_SERVICE_ID,p,sizeof pay_service);one_at_guard(raw,n,&f);
        check(dcc_hif_parse_service_id(&f,&s)==DCC_HIF_E_LAYOUT,"0x6205 whose first type says 128 bit in a 6 byte block: layout, nothing behind the frame is read");
        memcpy(p,pay_service,sizeof pay_service);p[6]=0x03;n=frame_of(raw,DCC_HIF_ID_SERVICE_ID,p,sizeof pay_service);one_at_guard(raw,n,&f);
        check(dcc_hif_parse_service_id(&f,&s)==DCC_HIF_E_LAYOUT,"0x6205 whose second type says 128 bit in a 6 byte block: layout");
        memcpy(p,pay_service,sizeof pay_service);p[3]=0x04;n=frame_of(raw,DCC_HIF_ID_SERVICE_ID,p,sizeof pay_service);one_at_guard(raw,n,&f);
        check(dcc_hif_parse_service_id(&f,&s)==DCC_HIF_E_LAYOUT,"0x6205 with the unknown type 4: layout");
        for(i=0;i<sizeof p;i++)p[i]=0;p[0]=1;p[2]=35;p[3]=3;p[20]=3;n=frame_of(raw,DCC_HIF_ID_SERVICE_ID,p,38);one_at_guard(raw,n,&f);
        check(dcc_hif_parse_service_id(&f,&s)==DCC_HIF_E_LAYOUT,"0x6205 with a block of 35 bytes (one above the largest): layout");
        p[2]=5;p[3]=1;n=frame_of(raw,DCC_HIF_ID_SERVICE_ID,p,8);one_at_guard(raw,n,&f);
        check(dcc_hif_parse_service_id(&f,&s)==DCC_HIF_E_LAYOUT,"0x6205 with a block of 5 bytes (one below the smallest): layout");
    }
    free(big);
}

static void test_privacy(void){
    /* the address bytes are a marker pattern; no byte of any parsed structure may have one of the six marker values. The structures are cleared first,
     * so padding cannot hide or fake anything. */
    unsigned char raw[64];struct dcc_hif_frame f;size_t n;
    printf("privacy\n");
    {struct dcc_hif_auth_req a;memset(&a,0,sizeof a);n=frame_of(raw,DCC_HIF_ID_AUTH,pay_auth_req,sizeof pay_auth_req);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_auth_req(&f,&a)==1&&!has_marker_byte(&a,sizeof a),"0x0402 request: no address byte in the parsed structure");}
    {struct dcc_hif_auth_rsp a;memset(&a,0,sizeof a);n=frame_of(raw,DCC_HIF_ID_AUTH,pay_auth_rsp,sizeof pay_auth_rsp);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_auth_rsp(&f,&a)==1&&!has_marker_byte(&a,sizeof a),"0x0402 reply: no address byte in the parsed structure");}
    {struct dcc_hif_connect c;memset(&c,0,sizeof c);n=frame_of(raw,DCC_HIF_ID_CONNECT,pay_connect,sizeof pay_connect);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_connect(&f,&c)==1&&!has_marker_byte(&c,sizeof c),"0x0407: no address byte (bytes 1-6) in the parsed structure");}
    {struct dcc_hif_disc_ind d;memset(&d,0,sizeof d);n=frame_of(raw,DCC_HIF_ID_DISC_IND,pay_disc_ind,sizeof pay_disc_ind);one_at_guard(raw,n,&f);
     check(dcc_hif_parse_disc_ind(&f,&d)==1&&!has_marker_byte(&d,sizeof d),"0x0409: no address byte (bytes 1-6) in the parsed structure");}
    {   /* every other value of the frames is as large as it gets: each address byte in turn carries a value no other byte has */
        int ok=1;unsigned at;
        for(at=1;at<=6;at++){unsigned char p[13];struct dcc_hif_connect c;struct dcc_hif_disc_ind d;
            memset(p,0,sizeof p);p[at]=0xB7;
            memset(&c,0,sizeof c);n=frame_of(raw,DCC_HIF_ID_CONNECT,p,12);one_at_guard(raw,n,&f);
            if(dcc_hif_parse_connect(&f,&c)!=1||has_byte(&c,0xB7,sizeof c))ok=0;
            memset(&d,0,sizeof d);n=frame_of(raw,DCC_HIF_ID_DISC_IND,p,13);one_at_guard(raw,n,&f);
            if(dcc_hif_parse_disc_ind(&f,&d)!=1||has_byte(&d,0xB7,sizeof d))ok=0;}
        for(at=0;at<6;at++){unsigned char p[11];struct dcc_hif_auth_req a;struct dcc_hif_auth_rsp b;
            memset(p,0,sizeof p);p[at]=0xB7;
            memset(&a,0,sizeof a);n=frame_of(raw,DCC_HIF_ID_AUTH,p,10);one_at_guard(raw,n,&f);
            if(dcc_hif_parse_auth_req(&f,&a)!=1||has_byte(&a,0xB7,sizeof a))ok=0;
            memset(&b,0,sizeof b);n=frame_of(raw,DCC_HIF_ID_AUTH,p,11);one_at_guard(raw,n,&f);
            if(dcc_hif_parse_auth_rsp(&f,&b)!=1||has_byte(&b,0xB7,sizeof b))ok=0;}
        check(ok,"each single address byte of 0x0402 (both ways), 0x0407 and 0x0409 in turn: it never reaches a structure");
    }
    {   /* the counter table of a run over these frames holds ids and lengths only */
        struct dcc_hif_hist h;memset(&h,0,sizeof h);dcc_hif_hist_init(&h);   /* cleared first: the padding of the rows is not the table's content */
        n=frame_of(raw,DCC_HIF_ID_CONNECT,pay_connect,sizeof pay_connect);one_at_guard(raw,n,&f);dcc_hif_hist_frame(&h,&f);
        n=frame_of(raw,DCC_HIF_ID_DISC_IND,pay_disc_ind,sizeof pay_disc_ind);one_at_guard(raw,n,&f);dcc_hif_hist_frame(&h,&f);
        n=frame_of(raw,DCC_HIF_ID_AUTH,pay_auth_req,sizeof pay_auth_req);one_at_guard(raw,n,&f);dcc_hif_hist_frame(&h,&f);
        check(h.total==3&&!has_marker_byte(&h,sizeof h),"the counter table after the three address frames: no address byte in it");
    }
    {   /* the journal helper: length and yes/no, nothing else */
        struct dcc_hif_data d;unsigned length=99,match=99;unsigned char p[16];
        n=frame_of(raw,DCC_HIF_ID_DATA,pay_data,sizeof pay_data);one_at_guard(raw,n,&f);dcc_hif_parse_data(&f,&d);
        dcc_hif_data_note(&d,&length,&match);
        check(length==8&&match==1,"journal helper: 8 bytes that begin with the link-start pattern give length 8, match 1");
        memcpy(p,pay_data,sizeof pay_data);p[8]=0x11;n=frame_of(raw,DCC_HIF_ID_DATA,p,sizeof pay_data);one_at_guard(raw,n,&f);dcc_hif_parse_data(&f,&d);
        dcc_hif_data_note(&d,&length,&match);
        check(length==8&&match==0,"journal helper: the sixth pattern byte differs: match 0");
        memcpy(p,pay_data,sizeof pay_data);p[3]=0xFE;n=frame_of(raw,DCC_HIF_ID_DATA,p,sizeof pay_data);one_at_guard(raw,n,&f);dcc_hif_parse_data(&f,&d);
        dcc_hif_data_note(&d,&length,&match);
        check(match==0,"journal helper: the first pattern byte differs: match 0");
        {static const unsigned char five[8]={0x01,0x00,0x05,0xFF,0x55,0x02,0x00,0xEE};n=frame_of(raw,DCC_HIF_ID_DATA,five,8);one_at_guard(raw,n,&f);dcc_hif_parse_data(&f,&d);
         dcc_hif_data_note(&d,&length,&match);
         check(length==5&&match==0,"journal helper: only the first five pattern bytes, ending at the guard: match 0, nothing behind is read");}
        {static const unsigned char six[9]={0x01,0x00,0x06,0xFF,0x55,0x02,0x00,0xEE,0x10};n=frame_of(raw,DCC_HIF_ID_DATA,six,9);one_at_guard(raw,n,&f);dcc_hif_parse_data(&f,&d);
         dcc_hif_data_note(&d,&length,&match);
         check(length==6&&match==1,"journal helper: exactly the six pattern bytes: match 1");}
        length=99;match=99;dcc_hif_data_note(NULL,&length,&match);dcc_hif_data_note(&d,NULL,NULL);
        check(length==0&&match==0&&dcc_hif_link_start(NULL,6)==0,"journal helper: no data gives length 0, match 0; NULL outputs are allowed");
    }
}

static void test_histogram(void){
    struct dcc_hif_hist h;const struct dcc_hif_hist_row *row;unsigned i;
    printf("counter table\n");
    memset(&h,0x77,sizeof h);dcc_hif_hist_init(&h);
    check(h.used==0&&h.total==0&&h.other==0&&dcc_hif_hist_count(&h,0x0401)==0&&dcc_hif_hist_find(&h,0x0401)==NULL,"empty table: nothing counted, nothing found");
    dcc_hif_hist_add(&h,0x0401,4);dcc_hif_hist_add(&h,0x6300,200);dcc_hif_hist_add(&h,0x6300,12);dcc_hif_hist_add(&h,0x6300,57);dcc_hif_hist_add(&h,0x6302,2);
    row=dcc_hif_hist_find(&h,0x6300);
    check(h.total==5&&h.used==3&&dcc_hif_hist_count(&h,0x0401)==1&&dcc_hif_hist_count(&h,0x6300)==3&&dcc_hif_hist_count(&h,0x6302)==1&&dcc_hif_hist_count(&h,0x0407)==0,"five frames of three ids: 1, 3 and 1; an id never seen counts 0");
    check(row&&row->length_min==12&&row->length_max==200&&dcc_hif_hist_find(&h,0x0401)->length_min==4&&dcc_hif_hist_find(&h,0x0401)->length_max==4,"lengths of 0x6300: smallest 12, largest 200; a single frame has both equal");
    dcc_hif_hist_add(&h,0x0000,0);
    check(dcc_hif_hist_count(&h,0x0000)==1&&h.used==4,"id 0 with length 0 is a row like any other");
    dcc_hif_hist_init(&h);
    for(i=0;i<DCC_HIF_HIST_ROWS;i++)dcc_hif_hist_add(&h,0x1000+i,i);
    dcc_hif_hist_add(&h,0x2000,1);dcc_hif_hist_add(&h,0x2001,1);dcc_hif_hist_add(&h,0x1000,9);
    check(h.used==DCC_HIF_HIST_ROWS&&h.other==2&&h.total==DCC_HIF_HIST_ROWS+3&&dcc_hif_hist_count(&h,0x2000)==0&&dcc_hif_hist_count(&h,0x1000)==2&&dcc_hif_hist_count(&h,0x1000+DCC_HIF_HIST_ROWS-1)==1,
          "a full table: new ids go to 'other', known ids still count, the total covers all");
    dcc_hif_hist_init(&h);dcc_hif_hist_add(&h,0x6300,1);h.row[0].count=0xFFFFFFFFu;h.total=0xFFFFFFFFu;dcc_hif_hist_add(&h,0x6300,1);
    check(h.row[0].count==0xFFFFFFFFu&&h.total==0xFFFFFFFFu,"counters stop at the top instead of wrapping to 0");
    dcc_hif_hist_init(&h);h.used=1000;dcc_hif_hist_add(&h,0x7777,1);
    check(h.used==DCC_HIF_HIST_ROWS&&h.other==1,"a damaged row count does not lead past the table");
    dcc_hif_hist_init(&h);dcc_hif_hist_add(&h,0x6300,70000);
    check(dcc_hif_hist_find(&h,0x6300)->length_max==0xFFFF,"a length above 16 bit is held at 65535");
    dcc_hif_hist_add(NULL,1,1);dcc_hif_hist_init(NULL);dcc_hif_hist_frame(&h,NULL);
    check(dcc_hif_hist_count(NULL,1)==0&&h.total==1,"NULL is ignored");
}

int main(void){
    guard_setup();
    test_round_trips();
    test_builder_room();
    test_samples_parse();
    test_truncated();
    test_oversized();
    test_privacy();
    test_histogram();
    printf("%d checks, %d %s\n",checks,failures,failures?"FAILED":"failures: ALL OK");
    return failures?1:0;
}
