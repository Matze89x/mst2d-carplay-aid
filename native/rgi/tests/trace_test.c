/* Tests of the trace format (dcc_trace.h): the exact lines, the numbers at their limits, the buffer limit, and the proof that a line holds NUMBERS ONLY:
 * whatever text the phone sent, no byte of it can reach a line, only its length. */
#include "dcc_trace.h"
#include <limits.h>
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
static DccResult apply(DccRoute *r,uint8_t *b,size_t n){DccMessage m;DccResult x=dcc_decode(b,n,&m);return x?x:dcc_route_apply(r,&m,0x10);}

static DccTrace sample(void){
    DccTrace t;memset(&t,0,sizeof(t));
    t.t_ms=123456;t.message=0x5201;t.state=1;t.index=3;t.type=13;t.angle=-90;t.dist=840;t.step=840;t.rtt=1020;t.dest=14000;t.lanes=2;t.street_len=11;t.after_len=4;t.active=1;
    return t;
}
static void exact_lines(void){
    char line[DCC_TRACE_LINE_MAX];DccTrace t=sample();size_t n;
    n=dcc_trace_format(line,sizeof(line),&t);line[n]=0;
    CHECK(!strcmp(line,"t=123456 m=5201 s=1 i=3 ty=13 an=-90 d=840 st=840 r=1020 D=14000 ln=2 tl=11,4 a=1\n")&&n==strlen(line));
    t.message=0x5202;n=dcc_trace_format(line,sizeof(line),&t);line[n]=0;CHECK(strstr(line," m=5202 ")!=NULL);
    t.message=0x5204;n=dcc_trace_format(line,sizeof(line),&t);line[n]=0;CHECK(strstr(line," m=5204 ")!=NULL);
    /* an event line: m=E, then the event code and its number after the fields of the contract */
    t.message=0;t.event=DCC_TRACE_EV_SESSION;t.value=7;t.active=0;n=dcc_trace_format(line,sizeof(line),&t);line[n]=0;
    CHECK(!strcmp(line,"t=123456 m=E s=1 i=3 ty=13 an=-90 d=840 st=840 r=1020 D=14000 ln=2 tl=11,4 a=0 e=5 v=7\n"));
    /* an event wins over a message number: the line is an event line */
    t.message=0x5201;t.event=DCC_TRACE_EV_HIDE;t.value=0;n=dcc_trace_format(line,sizeof(line),&t);line[n]=0;CHECK(strstr(line," m=E ")&&strstr(line," e=1 v=0\n"));
    /* the codes are what the documentation says */
    CHECK(DCC_TRACE_EV_HIDE==1&&DCC_TRACE_EV_END==2&&DCC_TRACE_EV_FORGET==3&&DCC_TRACE_EV_NEW_ROUTE==4&&DCC_TRACE_EV_SESSION==5&&DCC_TRACE_EV_LOC==6&&DCC_TRACE_EV_SWITCH_OFF==7&&DCC_TRACE_EV_SWITCH_ON==8);
    puts("PASS trace lines: the exact format of a message line and of an event line");
}
static void resets_and_limits(void){
    char line[DCC_TRACE_LINE_MAX];DccTrace t=sample();size_t n,need;char small[220];
    n=dcc_trace_format_reset(line,sizeof(line),90000,1,2,4000000000u);line[n]=0;
    CHECK(!strcmp(line,"R t=90000 k=1 n=2 c=4000000000\n"));
    n=dcc_trace_format_reset(line,sizeof(line),0,0,0,0);line[n]=0;CHECK(!strcmp(line,"R t=0 k=0 n=0 c=0\n"));
    /* the numbers at their limits */
    t.t_ms=0xFFFFFFFFu;t.state=INT_MIN;t.index=INT_MIN;t.type=INT_MIN;t.angle=INT_MIN;t.dist=INT_MIN;t.step=INT_MIN;t.rtt=INT_MIN;t.dest=INT_MIN;t.lanes=INT_MIN;
    t.street_len=0xFFFFFFFFu;t.after_len=0xFFFFFFFFu;t.event=DCC_TRACE_EV_SWITCH_ON;t.value=0xFFFFFFFFu;
    n=dcc_trace_format(line,sizeof(line),&t);CHECK(n>0&&n<DCC_TRACE_LINE_MAX);line[n]=0;
    CHECK(strstr(line,"t=4294967295 m=E s=-2147483648 i=-2147483648 ty=-2147483648")&&strstr(line," tl=4294967295,4294967295 a=1 e=8 v=4294967295\n"));
    need=n;
    /* a smaller buffer: exactly the needed size works, one byte less refuses (returns 0), nothing is ever written behind the buffer */
    CHECK(need<=sizeof(small)-1);
    memset(small,'#',sizeof(small));CHECK(dcc_trace_format(small,need,&t)==need&&small[need]=='#');
    memset(small,'#',sizeof(small));CHECK(dcc_trace_format(small,need-1,&t)==0&&small[need-1]=='#'&&small[need]=='#');
    memset(small,'#',sizeof(small));CHECK(dcc_trace_format(small,0,&t)==0&&small[0]=='#');
    memset(small,'#',sizeof(small));CHECK(dcc_trace_format_reset(small,10,1,1,1,1)==0&&small[10]=='#');
    CHECK(DCC_TRACE_LINE_MAX>=need+16&&DCC_TRACE_LIMIT==16384u);
    puts("PASS trace limits: INT_MIN and 2^32-1 print, the buffer is never overrun, the longest line fits in DCC_TRACE_LINE_MAX with room to spare");
}
/* A line is a row of key=value words. The keys are fixed words; a value holds digits, '-' and ',' only (the message is four digits or E). */
static int line_is_numbers_only(const char *line){
    static const char *keys[]={"t","m","s","i","ty","an","d","st","r","D","ln","tl","a","e","v"};
    const char *p=line;unsigned count=0;
    if(!strncmp(p,"R t=",4))p+=2;   /* a reset line: R, then words of the same kind (t k n c) */
    else if(strncmp(p,"t=",2))return 0;
    while(*p&&*p!='\n'){
        const char *eq=strchr(p,'=');const char *end;size_t klen,i;int known=0;
        if(!eq)return 0;
        klen=(size_t)(eq-p);
        for(i=0;i<sizeof(keys)/sizeof(keys[0]);i++)if(strlen(keys[i])==klen&&!strncmp(keys[i],p,klen))known=1;
        if(klen==1&&(*p=='k'||*p=='n'||*p=='c'))known=1;
        if(!known)return 0;
        end=eq+1;
        if(klen==1&&*p=='m'){if(*end=='E')end++;else{unsigned d=0;while(end[d]>='0'&&end[d]<='9')d++;if(d!=4)return 0;end+=4;}}
        else{if(!(*end>='0'&&*end<='9')&&*end!='-')return 0;while((*end>='0'&&*end<='9')||*end=='-'||*end==',')end++;}
        if(*end!=' '&&*end!='\n')return 0;
        count++;
        p=*end==' '?end+1:end;
    }
    return *p=='\n'&&p[1]==0&&count>=4;
}
static void numbers_only(void){
    static const char *texts[]={
        "ZIELSTRASSE-GEHEIM","Strasse 12345 und 67890","a=b c=d\nt=1 m=E","\x01\x02\x7f\xC3\xA4\xC3\x9F\xFF end",
        "tl=999,999 a=1 e=5 v=5","R t=1 k=1 n=1 c=1"};
    unsigned k;size_t i;
    for(k=0;k<sizeof(texts)/sizeof(texts[0]);k++){
        uint8_t b[600];DccRoute r;size_t n;char line[DCC_TRACE_LINE_MAX];DccTrace t;size_t length;const char *text=texts[k];size_t tl=strlen(text);
        dcc_route_init(&r);
        n=begin(b,0x5202);add16(b,&n,1,0);add8(b,&n,3,1);add(b,&n,4,text,tl);add(b,&n,2,text,tl);add32(b,&n,5,840);add16(b,&n,11,(unsigned)(uint16_t)(int16_t)-90);done(b,n);
        (void)apply(&r,b,n);   /* a text that is not valid UTF-8 refuses the whole message: then nothing is stored, and the line must still be clean */
        n=begin(b,0x5201);add8(b,&n,1,1);add(b,&n,3,text,tl);add64(b,&n,6,1020);add32(b,&n,7,14000);add32(b,&n,10,840);add16(b,&n,13,0);done(b,n);
        (void)apply(&r,b,n);
        dcc_trace_snapshot(&t,&r,5000,0x5201,0,0,1);
        length=dcc_trace_format(line,sizeof(line),&t);CHECK(length>0);line[length]=0;
        CHECK(line_is_numbers_only(line));
        /* neither the text nor its digits or separators are in the line: a text can only change a length, nothing more */
        CHECK(strstr(line,"GEHEIM")==NULL&&strstr(line,"12345")==NULL&&strstr(line,"67890")==NULL&&strstr(line,"Strasse")==NULL&&strstr(line,"\xC3")==NULL);
        for(i=0;i+1<length;i++)CHECK((unsigned char)line[i]>=' '&&(unsigned char)line[i]<0x7f);   /* printable, and the only newline is the last byte */
        CHECK(memchr(line,'\n',length)==line+length-1);
        if(k==0)CHECK(!strcmp(r.road,text)&&strstr(line," tl=18,18 ")!=NULL);   /* only the length of "ZIELSTRASSE-GEHEIM" is left of it */
    }
    /* the longest texts that fit (255 bytes each) and the most lanes: the line stays short */
    {
        uint8_t b[900],inner[16];DccRoute r;size_t n,m,i2;char line[DCC_TRACE_LINE_MAX],big[256];DccTrace t;size_t length;
        memset(big,'x',255);big[255]=0;dcc_route_init(&r);
        n=begin(b,0x5202);add16(b,&n,1,0);add8(b,&n,3,2);add(b,&n,4,big,255);add32(b,&n,5,2147483647u);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
        n=begin(b,0x5204);add16(b,&n,1,0);
        for(i2=0;i2<DCC_ROUTE_LANES;i2++){m=0;add16(inner,&m,0,(unsigned)i2);add8(inner,&m,1,1);add(b,&n,2,inner,m);}
        done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
        n=begin(b,0x5201);add8(b,&n,1,1);add(b,&n,3,big,255);add64(b,&n,6,2147483647u);add32(b,&n,7,2147483647u);add32(b,&n,10,2147483647u);add16(b,&n,13,0);add16(b,&n,16,0);add8(b,&n,18,1);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
        dcc_trace_snapshot(&t,&r,0xFFFFFFFFu,0x5201,0,0,1);
        length=dcc_trace_format(line,sizeof(line),&t);CHECK(length>0&&length<DCC_TRACE_LINE_MAX-16);line[length]=0;
        CHECK(line_is_numbers_only(line)&&strstr(line," tl=255,255 ")&&strstr(line," ln=8 ")&&strstr(line," st=2147483647 ")&&strstr(line," r=2147483647 "));
        CHECK(strchr(line,'x')==NULL);
    }
    puts("PASS numbers only: no text, digit, separator or control byte of a text of the phone reaches a line, only its length");
}
static void from_the_model(void){
    uint8_t b[300];DccRoute r;size_t n;char line[DCC_TRACE_LINE_MAX];DccTrace t;size_t length;
    dcc_route_init(&r);
    /* nothing yet: the unknown values */
    dcc_trace_snapshot(&t,&r,0,0,DCC_TRACE_EV_SESSION,1,0);length=dcc_trace_format(line,sizeof(line),&t);line[length]=0;
    CHECK(!strcmp(line,"t=0 m=E s=0 i=-1 ty=-1 an=1000 d=-1 st=0 r=-1 D=-1 ln=0 tl=0,0 a=0 e=5 v=1\n"));
    n=begin(b,0x5202);add16(b,&n,1,0);add8(b,&n,3,1);add(b,&n,4,"T-99",4);add32(b,&n,5,840);add16(b,&n,11,(unsigned)(uint16_t)(int16_t)-90);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    n=begin(b,0x5201);add8(b,&n,1,1);add(b,&n,3,"Teststrasse",11);add64(b,&n,6,1020);add32(b,&n,7,14000);add32(b,&n,10,840);add16(b,&n,13,0);done(b,n);CHECK(apply(&r,b,n)==DCC_OK);
    dcc_trace_snapshot(&t,&r,5000,0x5201,0,0,1);length=dcc_trace_format(line,sizeof(line),&t);line[length]=0;
    CHECK(!strcmp(line,"t=5000 m=5201 s=1 i=0 ty=1 an=-90 d=840 st=840 r=1020 D=14000 ln=0 tl=11,4 a=1\n"));
    r.active=1;dcc_trace_snapshot(&t,&r,5000,0x5202,0,0,0);length=dcc_trace_format(line,sizeof(line),&t);line[length]=0;
    CHECK(strstr(line," m=5202 ")&&strstr(line," a=0\n"));   /* `shown` is what counts, not route.active */
    puts("PASS trace values come from the model: state, index, type, angle, distances, lane count and the two text lengths");
}
int main(void){
    exact_lines();
    resets_and_limits();
    numbers_only();
    from_the_model();
    puts("TRACE FORMAT TESTS PASSED");
    return 0;
}
