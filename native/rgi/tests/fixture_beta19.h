#ifndef DCC_FIXTURE_BETA19_H
#define DCC_FIXTURE_BETA19_H
/* SYNTHETIC test data. It rebuilds the SHAPE of the 32 route guidance messages that a phone sent in one drive of the first vehicle
 * test of this chain, so that the failure found there can be replayed on the host: the order of the message kinds and states
 * (0 3 0 3 3 3 6 0 0 3 1 1, a maneuver, six more state-1 messages, a long silence, five state-6 messages, a second maneuver for the
 * same turn with a new index, seven state-1 messages that come about every 5 s while the car stands), which fields come with which
 * message and the gaps between the messages.
 *
 * What is invented and what is not (honest): the names and the clock times are invented; no street, place, destination, position or
 * clock time of any measurement is in this file. The distance, time and angle values of the structure (B19_TYPE, B19_ANGLE, B19_STEP,
 * B19_DEST, B19_RTT) are numbers modelled on the real recording, numbers only, no text. The gaps are milliseconds counted from the
 * first message, on a time axis that was interpolated from the position messages of that recording: on this axis the long silence is
 * 9.2 s and one of the 5 s steps is 5.7 s. The delta clock of the real recording shows 9.5 s for the long silence and 5.0 to 5.25 s
 * for the rhythm of the standing car; those are the real values. The axis stays as it is so that the tests run byte-identical.
 *
 * Header-only on purpose (no libc): it is included by the library test and by the relay host test. */
#include <stddef.h>
#include <stdint.h>

#define B19_MESSAGES 32u
#define B19_TYPE 1
#define B19_ANGLE (-90)
#define B19_STEP 840
#define B19_DEST 14000
#define B19_RTT 1020
#define B19_ETA_BASE 1700000000u   /* an invented epoch second */
#define B19_STREET "Teststra\xC3\x9F" "e"   /* an invented name with a two-byte UTF-8 letter, to keep the text path honest */
#define B19_AFTER "T-99"

/* arrival of message nr (1..32) in ms after the first one; 32 gaps incl. the long silence before nr 20 and the 5 s rhythm of nr 28..32 */
static const uint32_t b19_time[B19_MESSAGES]={
    0,50,100,150,200,250,300,350,400,450,500,550,       /* nr 1..12: the opening burst */
    800,850,900,1000,1200,1400,3100,                    /* nr 13..19: the maneuver, then state 1 */
    12300,12300,12350,12450,12800,                      /* nr 20..24: after 9.2 s of silence, state 6 */
    12900,12950,13400,                                  /* nr 25..27: the second maneuver, state 1 */
    18400,23300,29000,33900,38900                       /* nr 28..32: the car stands, one message every 5 s */
};
static const int8_t b19_state[B19_MESSAGES]={0,3,0,3,3,3,6,0,0,3,1,1, -1,1,1,1,1,1,1, 6,6,6,6,6, -1, 1,1,1,1,1,1,1};
static unsigned b19_kind(unsigned nr){return nr==13||nr==25?0x5202u:0x5201u;}

static void b19_put16(uint8_t *p,unsigned v){p[0]=(uint8_t)(v>>8);p[1]=(uint8_t)v;}
static void b19_tlv(uint8_t *b,size_t *n,unsigned id,const void *value,size_t length){
    size_t i;b19_put16(b+*n,(unsigned)length+4u);b19_put16(b+*n+2,id);
    for(i=0;i<length;i++)b[*n+4+i]=((const uint8_t *)value)[i];
    *n+=length+4u;
}
static void b19_u8(uint8_t *b,size_t *n,unsigned id,unsigned v){uint8_t x=(uint8_t)v;b19_tlv(b,n,id,&x,1);}
static void b19_u16(uint8_t *b,size_t *n,unsigned id,unsigned v){uint8_t x[2];b19_put16(x,v);b19_tlv(b,n,id,x,2);}
static void b19_u32(uint8_t *b,size_t *n,unsigned id,uint32_t v){uint8_t x[4];x[0]=(uint8_t)(v>>24);x[1]=(uint8_t)(v>>16);x[2]=(uint8_t)(v>>8);x[3]=(uint8_t)v;b19_tlv(b,n,id,x,4);}
static void b19_u64(uint8_t *b,size_t *n,unsigned id,uint64_t v){uint8_t x[8];int i;for(i=0;i<8;i++)x[i]=(uint8_t)(v>>(56-8*i));b19_tlv(b,n,id,x,8);}
static void b19_text(uint8_t *b,size_t *n,unsigned id,const char *s){size_t l=0;while(s[l])l++;b19_tlv(b,n,id,s,l+1u);}   /* with its NUL */

/* The binary frame of message nr (1..32) in b (at least 160 bytes). Returns its length. */
static size_t b19_frame(unsigned nr,uint8_t *b){
    size_t n=6;unsigned rtt;
    b[0]=b[1]=0x40;b19_put16(b+4,b19_kind(nr));
    b19_u16(b,&n,0,0x0010u);
    if(nr==13||nr==25){                              /* 0x5202: the same turn twice, the second time under a new index */
        b19_u16(b,&n,1,nr==13?0u:1u);
        b19_text(b,&n,2,B19_AFTER);
        b19_u8(b,&n,3,B19_TYPE);
        b19_text(b,&n,4,B19_AFTER);
        b19_u32(b,&n,5,B19_STEP);
        b19_u8(b,&n,8,0);
        b19_u8(b,&n,9,0);
        b19_u16(b,&n,11,(unsigned)(uint16_t)(int16_t)B19_ANGLE);
        b19_u16(b,&n,12,0);
    }else{
        b19_u8(b,&n,1,(unsigned)b19_state[nr-1]);
        if(nr>=16)b19_u8(b,&n,2,1);
        if(nr>=17)b19_text(b,&n,3,B19_STREET);
        rtt=nr==11?0u:(nr==5||nr==21)?1080u:B19_RTT;
        if((nr>=5&&nr<=7)||nr==11||nr==12||nr>=14)b19_u64(b,&n,5,(uint64_t)B19_ETA_BASE+nr+rtt);
        if((nr>=5&&nr<=7)||nr==11||nr==12||nr>=14)b19_u64(b,&n,6,rtt);
        if((nr>=5&&nr<=7)||nr==12||nr>=14)b19_u32(b,&n,7,B19_DEST);
        if(nr>=18)b19_u32(b,&n,10,B19_STEP);
        if(nr>=15&&nr<=25)b19_u16(b,&n,13,0);
        if(nr>=26)b19_u16(b,&n,13,1);
        if(nr==10)b19_u16(b,&n,14,0);else if(nr>=14&&nr<=23)b19_u16(b,&n,14,1);else if(nr>=24)b19_u16(b,&n,14,2);
    }
    b19_put16(b+2,(unsigned)n);
    return n;
}
/* The line of the stock driver log for message nr: "... --?-- [msgid=5201] CTRL[40 40 ...] CKSUM[00] )\n". Returns its length (cap 640 is enough). */
static size_t b19_line(unsigned nr,char *out){
    static const char hex[]="0123456789ABCDEF";
    static const char head[]="TID05 RECV(    12): PKT(n=60   HDR[FF 5A 00 3C 40 6E 62 00 12] --?-- [msgid=52";
    uint8_t b[192];size_t len=b19_frame(nr,b),i,n=0;unsigned kind=b19_kind(nr);
    for(i=0;head[i];i++)out[n++]=head[i];
    out[n++]=(char)('0'+((kind>>4)&15));out[n++]=(char)('0'+(kind&15));
    { static const char mid[]="] CTRL[";for(i=0;mid[i];i++)out[n++]=mid[i]; }
    for(i=0;i<len;i++){if(i)out[n++]=' ';out[n++]=hex[b[i]>>4];out[n++]=hex[b[i]&15];}
    { static const char tail[]="] CKSUM[00] )\n";for(i=0;tail[i];i++)out[n++]=tail[i]; }
    return n;
}
#endif
