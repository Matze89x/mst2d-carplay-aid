/* Host test (freestanding) for src/factory_capture.c: the read-only capture of the factory stream structure.
 * Builds synthetic MPEG-TS (PAT, PMT, PCR, H.264 PES with AUD/SPS/PPS/IDR, null packets) and checks what the capture reports, that no picture
 * bytes appear in the log, and that the limits hold (events, line length, re-entry, junk input). */
#include "dcc_fcap.h"

#if defined(__aarch64__)
#define SYS_write 64
#define SYS_exit 93
static long sys3(long n,long a,long b,long c){
    register long x8 __asm__("x8")=n;register long x0 __asm__("x0")=a;register long x1 __asm__("x1")=b;register long x2 __asm__("x2")=c;
    __asm__ volatile("svc 0":"+r"(x0):"r"(x8),"r"(x1),"r"(x2):"memory");return x0;}
#define ENTRY_ASM "bl test_main"
#else
#define SYS_write 1
#define SYS_exit 60
static long sys3(long n,long a,long b,long c){long r;__asm__ volatile("syscall":"=a"(r):"0"(n),"D"(a),"S"(b),"d"(c):"rcx","r11","memory");return r;}
#define ENTRY_ASM "and $-16,%rsp\n call test_main"
#endif
static void out(const char *s){size_t n=0;while(s[n])n++;sys3(SYS_write,1,(long)s,(long)n);}
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}

static int failures;
static void check(int ok,const char *what){out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok)failures++;}
static size_t slen(const char *s){size_t n=0;while(s[n])n++;return n;}
static int contains(const char *hay,const char *needle){
    size_t h=slen(hay),n=slen(needle),i,k;
    for(i=0;i+n<=h;i++){k=0;while(k<n&&hay[i+k]==needle[k])k++;if(k==n)return 1;}
    return 0;
}
static int count_of(const char *hay,const char *needle){
    size_t h=slen(hay),n=slen(needle),i,k;int c=0;
    for(i=0;i+n<=h;i++){k=0;while(k<n&&hay[i+k]==needle[k])k++;if(k==n)c++;}
    return c;
}

static char text[200000];
static size_t text_n;
static int lines_drained;
static void drain(void){
    char line[DCC_FCAP_LINE_MAX];
    size_t n;
    while((n=dcc_fcap_next_line(line,sizeof(line)))!=0){
        if(text_n+n+1<sizeof(text)){memcpy(text+text_n,line,n);text_n+=n;text[text_n]=0;}
        lines_drained++;
    }
}
static void fresh(void){dcc_fcap_reset();dcc_fcap_set_clock(1);text_n=0;text[0]=0;lines_drained=0;}

/* ---- synthetic transport stream ---- */
static void pkt(uint8_t *p,unsigned pid,int pusi,unsigned cc,unsigned afc,const uint8_t *pl,size_t n){
    memset(p,0xff,188);
    p[0]=0x47;p[1]=(uint8_t)((pusi?0x40:0)|((pid>>8)&0x1f));p[2]=(uint8_t)(pid&0xff);p[3]=(uint8_t)((afc<<4)|(cc&15));
    if(pl&&(afc&1))memcpy(p+4,pl,n);
}
static void put_ts(uint8_t *q,unsigned prefix,uint64_t v){
    q[0]=(uint8_t)((prefix<<4)|(((v>>30)&7)<<1)|1);q[1]=(uint8_t)((v>>22)&0xff);q[2]=(uint8_t)((((v>>15)&0x7f)<<1)|1);
    q[3]=(uint8_t)((v>>7)&0xff);q[4]=(uint8_t)(((v&0x7f)<<1)|1);
}
static void pat(uint8_t *p){
    static const uint8_t body[]={0x00,0x00,0xb0,0x0d,0x00,0x01,0xc1,0x00,0x00,0x00,0x01,0xe0,0x10,0xde,0xad,0xbe,0xef};
    pkt(p,0,1,0,1,body,sizeof(body));
}
static void pmt(uint8_t *p){
    static const uint8_t body[]={0x00,0x02,0xb0,0x12,0x00,0x01,0xc1,0x00,0x00,0xe0,0x00,0xf0,0x00,0x1b,0xe0,0x11,0xf0,0x00,0x01,0x02,0x03,0x04};
    pkt(p,0x10,1,0,1,body,sizeof(body));
}
static void pcr(uint8_t *p,unsigned pid,unsigned cc,uint64_t base,unsigned ext){
    memset(p,0xff,188);
    p[0]=0x47;p[1]=(uint8_t)((pid>>8)&0x1f);p[2]=(uint8_t)(pid&0xff);p[3]=(uint8_t)(0x20|(cc&15));p[4]=183;p[5]=0x10;
    p[6]=(uint8_t)(base>>25);p[7]=(uint8_t)(base>>17);p[8]=(uint8_t)(base>>9);p[9]=(uint8_t)(base>>1);
    p[10]=(uint8_t)(((base&1)<<7)|0x7e|((ext>>8)&1));p[11]=(uint8_t)(ext&0xff);
}
static void null_pkt(uint8_t *p){pkt(p,0x1fff,0,0,1,0,0);}
/* first packet of a video access unit: PES header with PTS and DTS, AUD, SPS, PPS, IDR start. The slice bytes AB CD EF must never reach the log. */
static void video_first(uint8_t *p,unsigned cc,uint64_t pts,uint64_t dts){
    uint8_t body[184];
    static const uint8_t nals[]={0,0,0,1,0x09,0xf0, 0,0,0,1,0x67,0x42,0xc0,0x1f,0xda,0x01,0x00,0xfc, 0,0,0,1,0x68,0xce,0x3c,0x80, 0,0,0,1,0x65};
    size_t n=0,i;
    body[n++]=0;body[n++]=0;body[n++]=1;body[n++]=0xe0;body[n++]=0;body[n++]=0;body[n++]=0x80;body[n++]=0xc0;body[n++]=10;
    put_ts(body+n,3,pts);n+=5;put_ts(body+n,1,dts);n+=5;
    for(i=0;i<sizeof(nals);i++)body[n++]=nals[i];
    while(n<184){body[n++]=0xab;if(n<184)body[n++]=0xcd;if(n<184)body[n++]=0xef;}
    pkt(p,0x11,1,cc,1,body,184);
}
static void video_next(uint8_t *p,unsigned cc){
    uint8_t body[184];size_t n=0;
    while(n<184){body[n++]=0xab;if(n<184)body[n++]=0xcd;if(n<184)body[n++]=0xef;}
    pkt(p,0x11,0,cc,1,body,184);
}
static uint8_t block[34*188];
static void make_block(unsigned first_cc,uint64_t pts){
    int i;
    pat(block);pmt(block+188);pcr(block+2*188,0x1000,0,450000,123);
    video_first(block+3*188,first_cc,pts,pts-3000);
    for(i=0;i<20;i++)video_next(block+(4+i)*188,(first_cc+1+(unsigned)i)&15);
    for(i=24;i<34;i++)null_pkt(block+i*188);
}
static void write_block(uint32_t ms,int segments){
    if(!dcc_fcap_begin(ms,0,segments))return;
    if(segments==1)dcc_fcap_segment(block,sizeof(block));
    else{dcc_fcap_segment(block,17*188);dcc_fcap_segment(block+17*188,17*188);}
    dcc_fcap_end();
}

void test_main(void){
    out("factory capture (host test)\n");

    /* ---- one ordinary block ---- */
    fresh();
    make_block(0,900000);
    write_block(5000,1);
    drain();
    check(contains(text,"# mst2-eu factory-stream capture v1")&&contains(text,"clock=ok"),"header line, clock ok");
    check(contains(text,"what=FIRST pid=0 n=96 hex=47400010"),"first bytes of the first write are kept (96 bytes)");
    check(contains(text,"what=PAT pid=0 n=188 hex=47400010"),"PAT packet recorded");
    check(contains(text,"what=PMT pid=10 n=188 hex=47401010"),"PMT packet found through the PAT (PMT PID 0x10)");
    check(contains(text,"what=SPS pid=0 n=8 hex=6742c01fda0100fc"),"SPS bytes recorded (and cut at the next start code)");
    check(contains(text,"what=PPS pid=0 n=4 hex=68ce3c80"),"PPS bytes recorded");
    check(contains(text,"W t=0 slot=0 n=6392 seg=1 pk=34 sync=0 left=0 cc=0 bad=0 nosync=0 pids=0:1,10:1,1000:1,11:21,1fff:10"),"write line: size, 34 packets, PID histogram");
    check(contains(text,"C t=0 pid=1000 pcr=135000123 pk=2 disc=0"),"PCR value in 27 MHz units (450000*300+123) and its PID");
    check(contains(text,"P t=0 pid=11 sid=e0 pts=900000 dts=897000 f=3 rai=0 len=0 pk=3 nal=9,7,8,5"),"PES header: stream id, PTS, DTS, NAL types");
    check(!contains(text,"abcdef")&&!contains(text,"ab cd ef")&&!contains(text,"cdefab"),"no picture bytes in the log");
    check(dcc_fcap_events()==3,"three events: write, PCR, PES");

    /* ---- continuity: a second block continues, a third one skips ---- */
    make_block(5,990000);
    write_block(5040,1);
    make_block(5,1080000);   /* should have been 10 */
    write_block(5080,1);
    drain();
    check(contains(text,"W t=40 slot=0 n=6392 seg=1 pk=34 sync=0 left=0 cc=0"),"second block continues the counters: no error");
    check(contains(text,"W t=80 slot=0 n=6392 seg=1 pk=34 sync=0 left=0 cc=1"),"a skipped continuity counter is counted");

    /* ---- misaligned start and trailing bytes ---- */
    fresh();
    {   static uint8_t odd[17+2*188+5];
        int i;
        for(i=0;i<17;i++)odd[i]=0x11;
        memcpy(odd+17,block,2*188);
        odd[17+2*188]=0x47;for(i=1;i<5;i++)odd[17+2*188+i]=0x22;
        dcc_fcap_begin(100,1,1);dcc_fcap_segment(odd,sizeof(odd));dcc_fcap_end();
    }
    drain();
    check(contains(text,"slot=1 n=398 seg=1 pk=2 sync=17 left=5"),"offset of the first sync byte and leftover bytes are reported");

    /* ---- writev with two buffers ---- */
    fresh();
    make_block(0,900000);
    write_block(100,2);
    drain();
    check(contains(text,"seg=2 pk=34 sync=0 left=0 cc=0 bad=0 nosync=0 pids=0:1,10:1,1000:1,11:21,1fff:10"),"writev with two buffers gives the same picture");

    /* ---- not a transport stream ---- */
    fresh();
    {   static uint8_t junk[300];
        memset(junk,0x55,sizeof(junk));
        dcc_fcap_begin(7,0,1);dcc_fcap_segment(junk,sizeof(junk));dcc_fcap_segment(0,50);dcc_fcap_segment(junk,0);dcc_fcap_end();
    }
    drain();
    check(contains(text,"sync=none")&&contains(text,"pk=0")&&contains(text,"nosync=1"),"data without sync bytes: reported as such");
    check(contains(text,"what=RAW pid=0 n=64 hex=5555"),"the first 64 bytes of unknown data are kept");
    check(contains(text,"n=350"),"all bytes are counted even for unknown data and empty buffers");

    /* ---- the factory's own chunking: 4-byte header + 184 payload bytes per video packet, the first packet of a picture as 4 + 19 + 165 ---- */
    fresh();
    make_block(0,900000);
    {   int k;
        uint32_t ms=100;
        for(k=0;k<34;k++){
            const uint8_t *q=block+k*188;
            unsigned pid=(unsigned)(((q[1]&0x1f)<<8)|q[2]);
            if(pid==0x11){
                dcc_fcap_begin(ms,0,1);dcc_fcap_segment(q,4);dcc_fcap_end();ms+=1;
                if(k==3){
                    dcc_fcap_begin(ms,0,1);dcc_fcap_segment(q+4,19);dcc_fcap_end();ms+=1;
                    dcc_fcap_begin(ms,0,1);dcc_fcap_segment(q+23,165);dcc_fcap_end();ms+=1;
                }else{dcc_fcap_begin(ms,0,1);dcc_fcap_segment(q+4,184);dcc_fcap_end();ms+=1;}
            }else if(pid==0x1fff){
                dcc_fcap_begin(ms,0,1);dcc_fcap_segment(q,4);dcc_fcap_end();ms+=1;
                dcc_fcap_begin(ms,0,1);dcc_fcap_segment(q+4,184);dcc_fcap_end();ms+=1;
            }else{dcc_fcap_begin(ms,0,1);dcc_fcap_segment(q,188);dcc_fcap_end();ms+=1;}
        }
    }
    drain();
    check(contains(text,"what=PAT pid=0 n=188 hex=47400010")&&contains(text,"what=PMT pid=10 n=188 hex=47401010"),"chunked: PAT and PMT found");
    check(contains(text,"P t=")&&contains(text,"pid=11 sid=e0 pts=900000 dts=897000 f=3 rai=0 len=0 pk=0 nal=9,7,8,5"),"chunked 4+19+165: the PES header and its NAL types are recognised");
    check(contains(text,"what=SPS pid=0 n=8 hex=6742c01fda0100fc")&&contains(text,"what=PPS pid=0 n=4 hex=68ce3c80"),"chunked: SPS and PPS");
    check(contains(text,"C t=")&&contains(text,"pcr=135000123"),"chunked: PCR");
    check(count_of(text,"W t=")>=60,"chunked: the writes (header, payload, whole packets) are recorded one by one");
    check(contains(text,"n=4 seg=1 pk=0 sync=0 left=4 cc=0 bad=0 nosync=0")&&contains(text,"n=184 seg=1 pk=1 sync=0 left=0 cc=0 bad=0 nosync=0 pids=11:1"),"chunked: a 4-byte write carries, the 184-byte write completes the packet");
    check(contains(text,"n=184 seg=1 pk=1 sync=0 left=0 cc=0 bad=0 nosync=0 pids=1fff:1"),"chunked: null packets are counted as null packets");
    check(!contains(text,"nosync=1")&&!contains(text," bad=1"),"chunked: no packet was lost to the sync search");
    check(!contains(text,"abcdef")&&!contains(text,"cdefab"),"chunked: no picture bytes in the log");

    /* ---- chunks and a lost write: the carry is dropped, no wrong packet is built ---- */
    fresh();
    make_block(0,900000);
    dcc_fcap_open(1,0,1,"/dev/x");
    dcc_fcap_begin(2,0,1);dcc_fcap_segment(block+3*188,4);dcc_fcap_end();
    dcc_fcap_close(3,0);
    dcc_fcap_open(4,0,1,"/dev/x");
    dcc_fcap_begin(5,0,1);dcc_fcap_segment(block+4*188+4,184);dcc_fcap_end();
    drain();
    check(contains(text,"n=184 seg=1 pk=0")&&!contains(text,"pk=1 sync=0 left=0 cc=0 bad=0 nosync=0 pids=11:1"),"a close between the pieces drops the carried bytes");

    /* ---- a whole packet after chunks, then a bad sync byte: counted, then found again ---- */
    fresh();
    make_block(0,900000);
    dcc_fcap_begin(1,0,1);dcc_fcap_segment(block,188);dcc_fcap_end();
    dcc_fcap_begin(2,0,1);dcc_fcap_segment(block+188,188);dcc_fcap_end();
    {   uint8_t junk[7]={1,2,3,4,5,6,7};
        dcc_fcap_begin(3,0,1);dcc_fcap_segment(junk,sizeof(junk));dcc_fcap_end();
    }
    dcc_fcap_begin(4,0,1);dcc_fcap_segment(block+2*188,188);dcc_fcap_end();
    dcc_fcap_begin(5,0,1);dcc_fcap_segment(block+4*188,188);dcc_fcap_end();
    drain();
    check(contains(text,"n=7 seg=1 pk=0 sync=none"),"junk between packets: reported as no sync");
    check(contains(text,"pk=1 sync=0")&&count_of(text,"pk=1 sync=0")>=2,"packets after the junk are found again");

    /* ---- more than 512 packets in one write (chunked into one big write): counted, the carry stays right ---- */
    fresh();
    {   static uint8_t big[600*188+50];
        int k;
        for(k=0;k<600;k++){null_pkt(big+k*188);}
        memcpy(big+600*188,block+3*188,50);
        dcc_fcap_begin(1,0,1);dcc_fcap_segment(big,sizeof(big));dcc_fcap_end();
        dcc_fcap_begin(2,0,1);dcc_fcap_segment(block+3*188+50,188-50);dcc_fcap_end();
    }
    drain();
    check(contains(text,"pk=512")&&contains(text,"left=50")&&contains(text,"trunc=1"),"600 packets and 50 bytes: 512 looked at, rest counted, 50 carried");
    check(contains(text,"n=138 seg=1 pk=1 sync=0 left=0"),"the carried 50 bytes and the next 138 make one packet");

    /* ---- open / close, path, limit ---- */
    fresh();
    dcc_fcap_open(10,0,1,"/dev/transport_server/spawn/isoTX");
    dcc_fcap_close(20,0);
    drain();
    check(contains(text,"O t=0 slot=0 iso=1")&&contains(text,"X t=10 slot=0"),"open and close events");
    check(contains(text,"what=PATH slot=0 path=/dev/transport_server/spawn/isoTX"),"opened path recorded");
    fresh();
    {   int i;for(i=0;i<100;i++)dcc_fcap_open((uint32_t)i,i&7,0,"/dev/transport_server/x");}
    drain();
    check(count_of(text,"O t=")==24,"open events are limited to 24");
    check(count_of(text,"what=PATH")<=12,"path records are limited");

    /* ---- limits: events never exceed the array, bursts restart after a pause ---- */
    fresh();
    {   int i;
        uint32_t ms=10000;
        for(i=0;i<400;i++){dcc_fcap_begin(ms,0,1);dcc_fcap_segment(block+24*188,188);dcc_fcap_end();ms+=40;}
        check(dcc_fcap_events()==300,"first burst: 300 detail events, then silence");
        ms+=6000;
        for(i=0;i<150;i++){dcc_fcap_begin(ms,0,1);dcc_fcap_segment(block+24*188,188);dcc_fcap_end();ms+=40;}
        check(dcc_fcap_events()==400,"after a pause of 6 s a new burst of 100 events");
        for(i=0;i<1600;i++){dcc_fcap_begin(ms,0,1);dcc_fcap_segment(block+24*188,188);dcc_fcap_end();ms+=40;}
        check(dcc_fcap_events()==500,"after 60 s of one uninterrupted stream a further burst of 100 events");
        for(i=0;i<5000;i++){ms+=7000;dcc_fcap_begin(ms,0,1);dcc_fcap_segment(block+24*188,188);dcc_fcap_end();}
        check(dcc_fcap_events()<=512,"never more than the array minus the reserve for write-type events");
        drain();
        check(lines_drained>0&&count_of(text,"W t=")==(int)dcc_fcap_events(),"every recorded event is formatted exactly once");
    }

    /* ---- summary ---- */
    fresh();
    {   int i;
        char line[DCC_FCAP_LINE_MAX];
        uint32_t ms=1000;
        dcc_fcap_begin(ms,0,1);dcc_fcap_segment(block+24*188,188);dcc_fcap_end();
        check(dcc_fcap_summary_line(line,sizeof(line),ms)==0,"first call only starts the interval");
        for(i=0;i<250;i++){ms+=40;dcc_fcap_begin(ms,0,1);dcc_fcap_segment(block+24*188,188);dcc_fcap_end();}
        check(dcc_fcap_summary_line(line,sizeof(line),ms-1000)==0,"nothing before 10 s");
        {   size_t n=dcc_fcap_summary_line(line,sizeof(line),ms);
            check(n>0&&line[n-1]=='\n',"summary line after 10 s");
            check(contains(line,"S t=10000 dt=")&&contains(line," w=250")&&contains(line," B=47000")&&contains(line," null=250")&&contains(line,"len=188-188")&&contains(line,"gap=40-40/40"),"summary: counters, sizes and write gaps of the interval");
        }
        check(dcc_fcap_summary_line(line,sizeof(line),ms+100)==0,"and not again at once");
    }

    /* ---- a too small buffer truncates, never overflows ---- */
    fresh();
    make_block(0,900000);
    write_block(5000,1);
    {   char small[48+8];
        size_t n,i,total=0;
        int lines=0;
        for(i=0;i<sizeof(small);i++)small[i]='#';
        while((n=dcc_fcap_next_line(small,48))!=0){
            lines++;total+=n;
            if(!(n<48&&small[n-1]=='\n'&&small[n]==0))break;
        }
        for(i=48;i<sizeof(small);i++)if(small[i]!='#'){lines=-1000;break;}
        check(lines>=8&&total>0,"small buffer: lines are cut, newline and terminator are there, the bytes behind stay untouched");
    }

    /* ---- re-entry: a second begin without end is refused, then everything works again ---- */
    fresh();
    check(dcc_fcap_begin(1,0,1)==1,"begin");
    check(dcc_fcap_begin(2,0,1)==0,"a second begin while one is open is refused (no lock, no wait)");
    dcc_fcap_end();
    dcc_fcap_segment(block,188);dcc_fcap_end();
    check(dcc_fcap_begin(3,0,1)==1,"after end the next write is recorded");
    dcc_fcap_end();
    drain();
    check(count_of(text,"W t=")==2,"the refused write left no event, the stray calls without begin did nothing");

    out(failures?"=== FAILED\n":"=== ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
