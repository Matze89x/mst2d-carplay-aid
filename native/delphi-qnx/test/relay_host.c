/* Host test (freestanding) for the route guidance relay in src/relay.c. The source is included directly; the C library, the clock and the
 * files of /dev/shmem are fakes (a small file system in memory, a clock the test sets). It plays the SYNTHETIC replay of the shape of the first
 * vehicle drive (rgi/tests/fixture_beta19.h) through the real relay loop (relay_pump) and checks what the HMI and the sender would see:
 * the state file, the three marker files (in place, in order, retried when a write fails), the counter file, the events, the session changes and
 * numbers, the time limits and the 32-bit wrap, the arrow switch file (read once per second, nothing shown while OFF, route and cache kept) and the
 * numbers-only trace file (what is written, the 16 KiB limit, no byte of a text).
 * It does not prove that mm-ipod, the iAP2 driver log or an iPhone behave this way in the radio. */
#ifdef SAN_BUILD
/* Sanitizer build (see native/rgi/README.md): the file and clock fakes get other names, so that they do not replace the functions of the C library
 * that the sanitizer runtime itself calls. Only the names change, not one line of the test. */
#define open fake_open
#define close fake_close
#define lseek fake_lseek
#define fstat fake_fstat
#define fcntl fake_fcntl
#define write fake_write
#define read fake_read
#define dlopen fake_dlopen
#define dlsym fake_dlsym
#define pthread_create fake_pthread_create
#define pthread_detach fake_pthread_detach
#define delay fake_delay
#define memcpy fake_memcpy
#define memset fake_memset
#define memcmp fake_memcmp
#define strlen fake_strlen
#endif
#define IAP2_LOG_MOST 60000l
#include "../src/relay.c"
#include "../../rgi/tests/fixture_beta19.h"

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
static void num(unsigned v){char b[12];unsigned n=dcc_stage_u32(b,v);b[n]=0;out(b);}

/* ---- the fake file system: 16 files, 128 KB each ---- */
#define NFILES 16
#define DATA 131072
struct ffile{char name[64];char data[DATA+1];long size;int used;unsigned truncs,writes;};
static struct ffile files[NFILES];
static struct{int file;long pos;int open,mode;}fds[8];
static int fail_read;
static const char *deny;           /* open() of this path fails (a marker that can not be written) */
static const char *fail_read_of;   /* read() of this file fails */
static int wlog[512];static unsigned wlogn;   /* the file (index) of every write(), in order */
static unsigned arrows_tries;                 /* open() calls on the arrow switch file, whether it exists or not */
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
int open(const char *path,int flags,...){
    int f=-1,i;
    if(same(path,"/dev/shmem/mst2-eu-feat-arrows"))arrows_tries++;
    if(deny&&same(path,deny))return -1;
    for(i=0;i<NFILES;i++)if(files[i].used&&same(files[i].name,path))f=i;
    if(f<0){
        if(!(flags&O_CREAT))return -1;
        for(i=0;i<NFILES;i++)if(!files[i].used){f=i;files[i].used=1;files[i].size=0;files[i].truncs=0;files[i].writes=0;
            {int k=0;for(;path[k]&&k<63;k++)files[i].name[k]=path[k];files[i].name[k]=0;}break;}
    }
    if(f<0)return -1;
    if(flags&O_TRUNC){files[f].size=0;files[f].truncs++;}
    for(i=0;i<8;i++)if(!fds[i].open){fds[i].open=1;fds[i].file=f;fds[i].pos=0;fds[i].mode=flags&3;return i;}
    return -1;
}
int close(int fd){fds[fd].open=0;return 0;}
int fstat(int fd,void *p){uint32_t *w=p;if(fd<0||fd>=8||!fds[fd].open)return -1;w[0]=77u;w[1]=0;w[2]=(uint32_t)files[fds[fd].file].size;w[4]=(uint32_t)fds[fd].file+1u;return 0;}
int fcntl(int fd,int c,...){return c==3&&fd>=0&&fd<8&&fds[fd].open?fds[fd].mode:-1;}
off_t lseek(int fd,off_t off,int w){if(w==SEEK_CUR)return fds[fd].pos+=off;if(w==SEEK_END)fds[fd].pos=files[fds[fd].file].size+off;else fds[fd].pos=off;return fds[fd].pos;}
ssize_t write(int fd,const void *b,size_t n){struct ffile *f=&files[fds[fd].file];
    if(fds[fd].pos+(long)n>DATA)return -1;
    f->writes++;if(wlogn<sizeof(wlog)/sizeof(wlog[0]))wlog[wlogn++]=(int)(f-files);
    memcpy(f->data+fds[fd].pos,b,n);fds[fd].pos+=(long)n;if(fds[fd].pos>f->size)f->size=fds[fd].pos;return (ssize_t)n;}
ssize_t read(int fd,void *b,size_t n){struct ffile *f=&files[fds[fd].file];long left;
    if(fail_read){fail_read=0;return -1;}
    if(fail_read_of&&same(f->name,fail_read_of))return -1;
    left=f->size-fds[fd].pos;
    if(left<=0)return 0;if((long)n<left)left=(long)n;memcpy(b,f->data+fds[fd].pos,(size_t)left);fds[fd].pos+=left;return left;}
/* the radio's clock: milliseconds in a 64-bit counter, read as the 32-bit {seconds, nanoseconds} of QNX 6.5; it wraps like the real one */
static uint64_t fake_ms;
static int clock_fails;
static int fake_clock(int id,void *p){uint32_t *w=(uint32_t *)p;if(clock_fails||id!=2)return -1;w[0]=(uint32_t)(fake_ms/1000u);w[1]=(uint32_t)((fake_ms%1000u)*1000000u+500000u);return 0;}
void *dlopen(const char *p,int f){(void)p;(void)f;return 0;}
void *dlsym(void *h,const char *s){(void)h;return same(s,"clock_gettime")?(void *)fake_clock:0;}
static int thread_ok;
int pthread_create(pthread_t *t,const void *a,void *(*f)(void *),void *x){(void)t;(void)a;(void)f;(void)x;return thread_ok?0:-1;}
int pthread_detach(pthread_t t){(void)t;return 0;}
int delay(unsigned ms){(void)ms;return 0;}

static int failures;
static void check(int ok,const char *what){out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok)failures++;}
static unsigned bad,total;
#define EXPECT(c) do{total++;if(!(c)){bad++;if(bad<=5){out("    expectation failed, line ");num(__LINE__);out("\n");}}}while(0)

static struct ffile *file_named(const char *n){for(int i=0;i<NFILES;i++)if(files[i].used&&same(files[i].name,n))return &files[i];return 0;}
static void put(const char *name,const char *text){
    int fd=open(name,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd>=0){write(fd,text,strlen(text));close(fd);}
}
static void drop(const char *name){for(int i=0;i<NFILES;i++)if(files[i].used&&same(files[i].name,name))files[i].used=0;}
static const char *text_of(const char *name){struct ffile *f=file_named(name);if(!f)return "";f->data[f->size]=0;return f->data;}
static int is(const char *name,const char *text){struct ffile *f=file_named(name);long n=(long)strlen(text);return f&&f->size==n&&memcmp(f->data,text,(size_t)n)==0;}
static int starts(const char *name,const char *text){struct ffile *f=file_named(name);long n=(long)strlen(text);return f&&f->size>=n&&memcmp(f->data,text,(size_t)n)==0;}
static int has(const char *name,const char *needle){
    struct ffile *f=file_named(name);long n=(long)strlen(needle);
    if(!f)return 0;
    for(long i=0;i+n<=f->size;i++)if(memcmp(f->data+i,needle,(size_t)n)==0)return 1;
    return 0;
}
static int lines_of(const char *name){struct ffile *f=file_named(name);int n=0;if(!f)return 0;for(long i=0;i<f->size;i++)if(f->data[i]=='\n')n++;return n;}
static long size_of(const char *name){struct ffile *f=file_named(name);return f?f->size:-1;}
static unsigned truncs_of(const char *name){struct ffile *f=file_named(name);return f?f->truncs:0;}
static unsigned writes_of(const char *name){struct ffile *f=file_named(name);return f?f->writes:0;}
/* where in the write log the first write of a file is (-1: none) */
static int first_write_of(const char *name){struct ffile *f=file_named(name);unsigned i;if(!f)return -1;for(i=0;i<wlogn;i++)if(wlog[i]==(int)(f-files))return (int)i;return -1;}
/* how often a text stands in a file */
static unsigned count_in(const char *name,const char *needle){
    struct ffile *f=file_named(name);long n=(long)strlen(needle);unsigned c=0;
    if(!f||n==0)return 0;
    for(long i=0;i+n<=f->size;i++)if(memcmp(f->data+i,needle,(size_t)n)==0)c++;
    return c;
}

#define STATE "/dev/shmem/mst2-eu-rgi.state"
#define STAGE "/dev/shmem/mst2-eu-stage-rgi.txt"
#define TRACE_FILE "/dev/shmem/mst2-eu-rgi.trace"
#define ARROWS_FILE "/dev/shmem/mst2-eu-feat-arrows"
/* the value of a counter in the stage file, -1: no such counter */
static long stage_value(const char *name){
    struct ffile *f=file_named(STAGE);size_t nl=strlen(name);long i=0;
    if(!f)return -1;
    while(i<f->size){
        long e=i,k;
        while(e<f->size&&f->data[e]!='\n')e++;
        if(e-i>(long)nl+1&&memcmp(f->data+i,name,nl)==0&&f->data[i+(long)nl]=='='){long v=0;for(k=i+(long)nl+1;k<e;k++)v=v*10+(f->data[k]-'0');return v;}
        i=e+1;
    }
    return -1;
}
static int stage_is(const char *name,long value){return stage_value(name)==value;}

static Relay R;
/* a fresh world: no file, the clock at `start`, the relay started */
static void begin(uint64_t start,int clock_on){
    for(int i=0;i<NFILES;i++)files[i].used=0;
    for(int i=0;i<8;i++)fds[i].open=0;
    fake_ms=start;clock_fails=!clock_on;fail_read=0;deny=0;fail_read_of=0;wlogn=0;arrows_tries=0;bad=total=0;
    relay_start(&R);
}
static void log_create(void){put(INPUT,"");}
static void log_append(const char *t,size_t n,size_t chunk){
    struct ffile *f=file_named(INPUT);size_t at=0;
    if(!f||f->size+(long)n>DATA){check(0,"the fake log file has room for the test");return;}
    while(at<n){size_t k=n-at<chunk?n-at:chunk;memcpy(f->data+f->size,t+at,k);f->size+=(long)k;at+=k;if(at<n)relay_pump(&R);}
}
/* pump until the relay is idle (it has read everything and ran one idle pass) */
static void drain(void){unsigned w,guard=0;do{w=relay_pump(&R);}while(w==0&&++guard<100000u);}
static void feed(const char *t,size_t n,size_t chunk){log_append(t,n,chunk);drain();}
static void feed_text(const char *t){feed(t,strlen(t),2048);}
/* time passes: the clock moves in steps of at most 100 ms, the relay's idle pass runs after each */
static void advance(uint64_t ms){while(ms){uint64_t step=ms>100?100:ms;fake_ms+=step;ms-=step;drain();}}
/* the radio's own line of the mm-ipod driver log for a frame of ours (hex text as the stock decoder prints it) */
static size_t ctrl_line(const uint8_t *b,size_t len,char *out_text){
    static const char hex[]="0123456789ABCDEF";static const char head[]="TID05 RECV(    12): PKT(n=60 --?-- [msgid=52xx] CTRL[";size_t i,n=0;
    for(i=0;head[i];i++)out_text[n++]=head[i];
    for(i=0;i<len;i++){if(i)out_text[n++]=' ';out_text[n++]=hex[b[i]>>4];out_text[n++]=hex[b[i]&15];}
    { static const char tail[]="] CKSUM[00] )\n";for(i=0;tail[i];i++)out_text[n++]=tail[i]; }
    return n;
}
static const char link_line[]="TID03 RECV(    41): PKT(n=26) [1D00] StartIdentification: (n=  4)\n";
static const char loc_line[]="    (n=  85)[FFFB] LocationInformation:\n";
static const char *const key_order[]={"active","state","type","angle","lht","roads","dist","step","street","after","rtt","dest","eta","mstate","junction","lanes"};
/* the state file has the keys of the contract, in the order of the contract (16 lines while no lane is drawn) */
static int keys_in_order(const char *t){
    unsigned k=0;
    while(*t){
        const char *e=t;size_t l;
        while(*e&&*e!='\n')e++;
        if(!*e||k>=sizeof(key_order)/sizeof(key_order[0]))return 0;
        l=strlen(key_order[k]);
        if((size_t)(e-t)<l+1||memcmp(t,key_order[k],l)!=0||t[l]!='=')return 0;
        k++;t=e+1;
    }
    return k==sizeof(key_order)/sizeof(key_order[0]);
}

/* ================================================================================================================================= */
static int active_after(unsigned nr){return nr>=7&&nr!=10;}   /* AID2 build: state 6 (nr 7, 20 to 25) is shown, the two zeros behind nr 7 are within the hold time */
static int state_active(void){return starts(STATE,"active=1\n");}
static int arrow_ok(void){return has(STATE,"\ntype=1\nangle=-90\nlht=0\n")&&has(STATE,"\nstep=840\n");}

/* The replay of the first drive through the relay. Everything that must hold is counted into bad/total (one line at the end), the final state
 * and counter text go to state_out/stage_out, so that runs with other chunk sizes and other clocks can be compared with the first one. */
static void replay(uint64_t start,size_t chunk,char *state_out,char *stage_out,int check_files){
    char line[700],inactive[32];unsigned nr,k,expect_active=0,learned=0;uint64_t base;size_t len;unsigned writes;int last_st=0;
    begin(start,1);
    log_create();drain();
    EXPECT(R.st.opened==1&&R.session==1);
    EXPECT(is("/dev/shmem/mst2-eu-rgi-seen","0\n")&&is("/dev/shmem/mst2-eu-rgi-loc","0\n")&&is("/dev/shmem/mst2-eu-rgi-session","1\n")&&is(STATE,"active=0\nstate=0\n"));
    feed(link_line,sizeof(link_line)-1,chunk);                         /* the first link start belongs to the session that is already running */
    EXPECT(is("/dev/shmem/mst2-eu-rgi-session","1\n")&&R.session==1);
    advance(200);
    feed(loc_line,sizeof(loc_line)-1,chunk);
    EXPECT(is("/dev/shmem/mst2-eu-rgi-loc","1\n")&&is("/dev/shmem/mst2-eu-rgi-seen","0\n"));
    advance(300);base=fake_ms;
    for(nr=1;nr<=B19_MESSAGES;nr++){
        uint64_t target=base+b19_time[nr-1];
        writes=truncs_of(STATE);
        while(fake_ms<target){
            uint64_t step=target-fake_ms;if(step>100)step=100;fake_ms+=step;drain();
            EXPECT(state_active()==(int)expect_active);
            if(learned&&expect_active)EXPECT(arrow_ok());
        }
        EXPECT(truncs_of(STATE)==writes);                                 /* a gap without a message does not rewrite the state file (no churn, no clearing) */
        len=b19_line(nr,line);feed(line,len,chunk);
        EXPECT(R.st.applied==nr&&R.st.rejected==0);
        expect_active=(unsigned)active_after(nr);
        EXPECT(state_active()==(int)expect_active);
        if(b19_state[nr-1]>=0)last_st=b19_state[nr-1];
        if(!expect_active){memcpy(inactive,"active=0\nstate=0\n",18);inactive[15]=(char)('0'+last_st);EXPECT(is(STATE,inactive));}   /* nothing but the state when it is not shown */
        if(nr==1)EXPECT(is("/dev/shmem/mst2-eu-rgi-seen","1\n")&&R.st.first_rx_after_loc==300u);
        if(nr==11)EXPECT(has(STATE,"\nrtt=-1\ndest=14000\neta=-1\n")&&has(STATE,"\ntype=-1\nangle=1000\n"));   /* 0 s and an ETA of "now", the length of the route known from before but not in THIS message: the time is not known, it is no 0 */
        if(nr==12)EXPECT(has(STATE,"\nrtt=1020\ndest=14000\neta=1700001032\n"));
        if(nr==15)learned=1;
        if(learned&&expect_active)EXPECT(arrow_ok()&&keys_in_order(text_of(STATE)));
        if(nr>=20&&nr<=25)EXPECT(has(STATE,"active=1\nstate=1\n")&&arrow_ok());
        if(nr==4)EXPECT(R.st.state_seq==10303u);
        if(nr==1)EXPECT(R.st.state_seq==10u);
    }
    stage_flush(&R);
    EXPECT(stage_is("route_messages_applied",32)&&stage_is("route_messages_not_applied",0)&&stage_is("last_message_id",0x5201)&&stage_is("route_active",1));
    EXPECT(stage_is("rx_5201",30)&&stage_is("rx_5202",2)&&stage_is("rx_5203",0)&&stage_is("rx_5204",0)&&stage_is("rx_52_other",0)&&stage_is("own_5200_seen",0));
    EXPECT(stage_value("rx_5201")+stage_value("rx_5202")+stage_value("rx_5204")==stage_value("route_messages_applied")+stage_value("route_messages_not_applied"));   /* every counted 0x5201/2/4 is either applied or not applied */
    EXPECT(stage_is("last_state",1)&&stage_is("loc_seen",1)&&stage_is("session_no",1)&&stage_is("fields_ignored",0)&&stage_is("iap2_log_restarts",0));
    EXPECT(stage_is("max_gap_5201_ms",9200)&&stage_is("first_rx_after_loc_ms",300));
    EXPECT(stage_is("hidden_by_silence",0)&&stage_is("ended_by_state0",0)&&stage_is("forgotten_cache",0)&&stage_is("new_route_detected",0));
    EXPECT(stage_is("state_seq",103603161));                              /* 0 3 6 0 3 1 6 1: the last eight changes, a leading 1 keeps the 0 in front */
    EXPECT(lines_of(DCC_STAGE_EVENTS)==3&&size_of(DCC_STAGE_EVENTS)<420);  /* open, location, first message: events stay sparse */
    EXPECT(size_of(STAGE)<1160);
    /* silence after the last message: shown for exactly HIDE_MS, then hidden once; it never clears the route */
    for(k=0;k<440;k++){advance(100);EXPECT(state_active());}
    advance(1000);EXPECT(state_active()&&arrow_ok());                      /* 45000 ms after the last 0x5201: still shown */
    writes=truncs_of(STATE);
    advance(100);EXPECT(is(STATE,"active=0\nstate=1\n")&&truncs_of(STATE)==writes+1);
    stage_flush(&R);EXPECT(stage_is("hidden_by_silence",1)&&stage_is("route_active",0)&&stage_is("forgotten_cache",0)&&stage_is("ended_by_state0",0));
    fake_ms+=3600000u;drain();                                             /* an hour without a word */
    EXPECT(is(STATE,"active=0\nstate=1\n")&&truncs_of(STATE)==writes+1);
    stage_flush(&R);EXPECT(stage_is("hidden_by_silence",1)&&stage_is("forgotten_cache",0));
    len=b19_line(30,line);feed(line,len,chunk);                           /* the phone speaks again: the arrow is still there */
    EXPECT(state_active()&&arrow_ok());
    stage_flush(&R);EXPECT(stage_is("rx_5201",31)&&stage_is("hidden_by_silence",1));
    if(check_files){check(bad==0,"replay: every checkpoint holds");}
    if(state_out){size_t n=strlen(text_of(STATE));memcpy(state_out,text_of(STATE),n+1);}
    if(stage_out){const char *s=text_of(STAGE);size_t n=0;while(s[n]&&s[n]!='\n')n++;if(s[n])n++;memcpy(stage_out,s+n,strlen(s+n)+1);}   /* without the line that has the time */
}

static void frame_lane_window(uint8_t *b,size_t *n,unsigned index){
    uint8_t inner[40];size_t p=0;
    *n=6;b[0]=b[1]=0x40;b19_put16(b+4,0x5204);
    b19_u16(b,n,0,0x10);b19_u16(b,n,1,index);
    p=0;b19_u16(inner,&p,0,0);b19_u8(inner,&p,1,1);b19_tlv(b,n,2,inner,p);
    p=0;b19_u16(inner,&p,0,1);b19_u8(inner,&p,1,2);b19_tlv(b,n,2,inner,p);
    b19_put16(b+2,(unsigned)*n);
}


/* ================================================================================================================================= */
/* frames and helpers of the tests of the switch, the trace and the markers */
static size_t f5201(uint8_t *b,unsigned state,int index,const char *road){
    size_t n=6;b[0]=b[1]=0x40;b19_put16(b+4,0x5201);b19_u16(b,&n,0,0x10);b19_u8(b,&n,1,state);
    if(road)b19_text(b,&n,3,road);
    if(index>=0)b19_u16(b,&n,13,(unsigned)index);
    b19_put16(b+2,(unsigned)n);return n;
}
static size_t f5202(uint8_t *b,unsigned index,unsigned type,const char *after){
    size_t n=6;b[0]=b[1]=0x40;b19_put16(b+4,0x5202);b19_u16(b,&n,0,0x10);b19_u16(b,&n,1,index);b19_u8(b,&n,3,type);
    if(after)b19_text(b,&n,4,after);
    b19_u32(b,&n,5,500);b19_u16(b,&n,11,(unsigned)(uint16_t)(int16_t)-90);b19_put16(b+2,(unsigned)n);return n;
}
static void send_frame(const uint8_t *b,size_t n){char line[700];size_t len=ctrl_line(b,n,line);feed(line,len,2048);}
static void send5201(unsigned state,int index,const char *road){uint8_t b[160];send_frame(b,f5201(b,state,index,road));}
static void send5202(unsigned index,unsigned type,const char *after){uint8_t b[160];send_frame(b,f5202(b,index,type,after));}

/* Every line of a trace file is numbers only: `key=value` words, the keys from the fixed list, a value of digits, '-' and ',' (or E after m=), and
 * the file ends with a newline. A byte of any text would fail this. */
static int trace_clean(const char *name){
    static const char *const keys[]={"t","m","s","i","ty","an","d","st","r","D","ln","tl","a","e","v","k","n","c"};
    struct ffile *f=file_named(name);long i=0;
    if(!f||f->size==0)return 0;
    while(i<f->size){
        long e=i,p;
        while(e<f->size&&f->data[e]!='\n')e++;
        if(e>=f->size)return 0;
        p=i;
        if(f->data[p]=='R'&&f->data[p+1]==' ')p+=2;
        else if(!(f->data[p]=='t'&&f->data[p+1]=='='))return 0;
        while(p<e){
            long k0=p,kl,v0;unsigned k;int known=0;
            while(p<e&&f->data[p]!='='&&f->data[p]!=' ')p++;
            if(p>=e||f->data[p]!='=')return 0;
            kl=p-k0;
            for(k=0;k<sizeof(keys)/sizeof(keys[0]);k++)if((long)strlen(keys[k])==kl&&memcmp(keys[k],f->data+k0,(size_t)kl)==0)known=1;
            if(!known)return 0;
            p++;v0=p;
            if(kl==1&&f->data[k0]=='m'&&f->data[p]=='E')p++;
            else{while(p<e&&((f->data[p]>='0'&&f->data[p]<='9')||f->data[p]=='-'||f->data[p]==','))p++;if(p==v0)return 0;}
            if(p<e){if(f->data[p]!=' ')return 0;p++;if(p>=e)return 0;}
        }
        i=e+1;
    }
    return 1;
}

/* ---- the markers: in place, in order, a failed write is counted and tried again, session numbers do not repeat ---- */
static void test_markers(void){
    begin(1000,1);
    check(first_write_of(LOC)>=0&&first_write_of(LOC)<first_write_of(SESSION)&&first_write_of(SESSION)<first_write_of(SEEN),"the first session writes the markers in the order loc, session, seen");
    check(truncs_of(SEEN)==0&&truncs_of(LOC)==0&&truncs_of(SESSION)==0,"and in place: no marker is ever truncated first");

    /* a later run of the relay in the same boot (mm-ipod restarted, RAM still there) goes on counting */
    begin(1000,1);put(SESSION,"41\n");relay_start(&R);
    check(R.session==42&&is(SESSION,"42\n")&&R.st.session==42,"a new run of the relay: the session number goes on (41 -> 42)");
    begin(1000,1);put(SESSION,"9\n");relay_start(&R);
    check(R.session==10&&is(SESSION,"10\n"),"9 -> 10: a longer number replaces the shorter one");
    begin(1000,1);put(SESSION,"999999999\n");relay_start(&R);
    check(R.session==1&&is(SESSION,"1\n"),"after 999999999 it starts again at 1 (the sender reads nine digits), the longer old text is replaced as a whole");
    begin(1000,1);put(SESSION,"x7\n");relay_start(&R);check(R.session==1&&is(SESSION,"1\n"),"an unreadable number: 1");
    begin(1000,1);put(SESSION,"");relay_start(&R);check(R.session==1&&is(SESSION,"1\n"),"an empty file: 1");
    begin(1000,1);put(SESSION,"0\n");relay_start(&R);check(R.session==1,"0: 1");
    begin(1000,1);put(SESSION,"1234567890\n");relay_start(&R);check(R.session==1,"ten digits: 1");
    begin(1000,1);put(SESSION,"3");relay_start(&R);check(R.session==4&&is(SESSION,"4\n"),"a number without a newline reads as well");

    /* a failed write: counted once per try, remembered, written again in the idle pass */
    begin(1000,1);log_create();drain();
    feed(link_line,sizeof(link_line)-1,2048);
    deny=SEEN;
    send5201(1,0,0);
    check(is(SEEN,"0\n")&&(R.marker_bad&MARK_SEEN)&&R.seen==1,"seen can not be written: the old 0 stays, the relay remembers that it owes the 1");
    stage_flush(&R);check(stage_value("marker_write_failed")>=1,"and counts the failed write");
    advance(2000);stage_flush(&R);check(is(SEEN,"0\n")&&stage_value("marker_write_failed")>=3&&(R.marker_bad&MARK_SEEN),"it tries again every 0.8 s while the file can not be written (2 s: at least two more tries)");
    deny=0;advance(1000);check(is(SEEN,"1\n")&&R.marker_bad==0,"the file can be written again: seen is 1, nothing is owed");
    deny=SESSION;feed(link_line,sizeof(link_line)-1,2048);
    check(R.session==2&&is(SESSION,"1\n")&&(R.marker_bad&MARK_SESSION)&&is(LOC,"0\n")&&is(SEEN,"0\n"),"a new session whose number can not be written: the others are written, the number is owed");
    deny=0;advance(1000);check(is(SESSION,"2\n")&&R.marker_bad==0,"and written later");
    deny=LOC;feed_text(loc_line);check(is(LOC,"0\n")&&(R.marker_bad&MARK_LOC),"loc that can not be written: owed");
    deny=0;advance(1000);check(is(LOC,"1\n")&&R.marker_bad==0&&R.loc==1,"and written later");
    stage_flush(&R);check(stage_value("marker_write_failed")>=4,"each failure was counted");
}

/* ---- the arrow switch ---- */
static void test_switch(void){
    char line[700];size_t len;unsigned i,steps;
    /* no file: ON; read once per second */
    begin(1000,1);log_create();drain();
    check(!R.sw.off&&arrows_tries==1,"no switch file: ON, read at the first pass");
    len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    check(state_active()&&arrow_ok(),"ON: the arrow is shown");
    advance(10000);
    check(arrows_tries==11,"10 s of 100 ms passes: the switch file was opened 10 more times, once per second");
    stage_flush(&R);check(stage_is("switch_off_active",0)&&stage_is("switch_changes",0),"counters: not off, no change");

    /* OFF */
    put(ARROWS_FILE,"0\n");
    check(!R.sw.off&&state_active(),"the file is only looked at once per second: not at the same instant");
    for(steps=0;steps<10&&!R.sw.off;steps++)advance(100);
    check(R.sw.off&&steps<=10,"a file that starts with 0: OFF within a second");
    check(is(STATE,"active=0\nstate=1\n"),"OFF is published at once: active=0, only the state (nothing for the HMI to show)");
    check(R.guide.route.active&&R.guide.hold.active&&R.guide.route.maneuvers[0].valid&&R.guide.hold.known&&R.guide.route.current_index==0,"OFF changes nothing in the route, the cache or the verdict of the relay");
    stage_flush(&R);check(stage_is("switch_off_active",1)&&stage_is("switch_changes",1)&&stage_is("route_active",0),"counters: switch_off_active 1, one change, route_active (what is shown) 0");
    len=b19_line(17,line);feed(line,len,2048);
    check(is(STATE,"active=0\nstate=1\n")&&same(R.guide.route.road,B19_STREET)&&R.st.applied>=1,"messages are still read and kept while OFF; the state file stays inactive");
    advance(60000);stage_flush(&R);
    check(R.guide.route.maneuvers[0].valid&&stage_is("hidden_by_silence",1),"the silence logic still runs while OFF (hidden after 45 s), and the cache is still there");
    len=b19_line(18,line);feed(line,len,2048);
    check(is(STATE,"active=0\nstate=1\n")&&R.guide.route.active,"a message while OFF: still nothing shown, the model is live");

    /* ON again */
    put(ARROWS_FILE,"1\n");
    for(steps=0;steps<10&&R.sw.off;steps++)advance(100);
    check(!R.sw.off&&state_active()&&arrow_ok()&&has(STATE,"\nstreet=Teststra"),"the file says 1: ON, shown again at once with the cache of before (arrow, angle, step) and what came in meanwhile");
    stage_flush(&R);check(stage_is("switch_off_active",0)&&stage_is("switch_changes",2)&&stage_is("route_active",1),"counters: back to 0, two changes");

    /* what counts as OFF and what as ON */
    put(ARROWS_FILE,"0");advance(1000);check(R.sw.off,"'0' without a newline is OFF");
    put(ARROWS_FILE,"");advance(1000);check(!R.sw.off&&state_active(),"an empty file is ON");
    put(ARROWS_FILE,"00");advance(1000);check(R.sw.off,"'00' is OFF (the first character counts)");
    put(ARROWS_FILE,"x");advance(1000);check(!R.sw.off,"'x' is ON");
    put(ARROWS_FILE,"0 off");advance(1000);check(R.sw.off,"'0 off' is OFF");
    put(ARROWS_FILE," 0");advance(1000);check(!R.sw.off,"a space in front of the 0: ON (only the FIRST character counts)");
    put(ARROWS_FILE,"0\n");advance(1000);check(R.sw.off,"OFF again");
    drop(ARROWS_FILE);advance(1000);check(!R.sw.off&&state_active(),"the file is deleted: ON");
    put(ARROWS_FILE,"0\n");advance(1000);check(R.sw.off,"OFF once more");
    fail_read_of=ARROWS_FILE;advance(3000);check(R.sw.off,"a failing read of the file keeps the verdict (OFF stays OFF)");
    fail_read_of=0;put(ARROWS_FILE,"1\n");advance(1000);check(!R.sw.off,"the read works again: ON");
    fail_read_of=ARROWS_FILE;advance(3000);check(!R.sw.off&&state_active(),"a failing read keeps ON as well");
    fail_read_of=0;

    /* events: the shared log is small, switching has a few lines of it */
    for(i=0;i<10;i++){put(ARROWS_FILE,"0\n");advance(1000);put(ARROWS_FILE,"1\n");advance(1000);}
    check(count_in(DCC_STAGE_EVENTS,"arrow switch")==6,"ten more OFF/ON rounds: no more than 6 lines of the shared event log in all");
    check(count_in(TRACE_FILE," e=7 v=0\n")>=10&&count_in(TRACE_FILE," e=8 v=0\n")>=10&&trace_clean(TRACE_FILE),"every change is a line of the trace (e=7 off, e=8 on)");

    /* the relay starts while the file says OFF: nothing is ever published */
    begin(1000,1);put(ARROWS_FILE,"0\n");log_create();drain();
    check(R.sw.off&&is(STATE,"active=0\nstate=0\n"),"the relay starts with the file at 0: OFF at its first pass");
    len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    check(is(STATE,"active=0\nstate=1\n")&&R.guide.route.active,"messages come in, the model is live, nothing is shown");
    stage_flush(&R);check(stage_is("switch_off_active",1)&&stage_is("route_active",0)&&stage_is("route_messages_applied",2),"counters agree");
    put(ARROWS_FILE,"1\n");advance(1000);check(state_active()&&arrow_ok(),"ON: the arrow is there at once");

    /* once per second also without a radio clock (the relay counts its own passes) and across the wrap of the clock */
    begin(1000,0);log_create();drain();advance(10000);check(arrows_tries==11,"no radio clock: once per second of the relay's own passes");
    begin(0xFFFFFFFFull-3000u,1);log_create();drain();advance(10000);check(arrows_tries==11,"the 32-bit clock wraps in the middle: still once per second");
    begin(100000,1);log_create();drain();advance(3000);fake_ms-=50000;drain();drain();
    check(arrows_tries>=3,"the clock steps back: the file is read at the next pass, never less often");
}

/* ---- the trace ---- */
static void test_trace(void){
    char line[700];size_t len;unsigned i,max_size=0,clears;
    /* start, session, location */
    begin(1000,1);log_create();drain();
    check(starts(TRACE_FILE,"R t=0 k=0 n=0 c=")&&count_in(TRACE_FILE," m=E s=0 i=-1 ty=-1 an=1000 d=-1 st=0 r=-1 D=-1 ln=0 tl=0,0 a=0 e=5 v=1\n")==1,"the trace starts with an R line and the line of session 1");
    feed(link_line,sizeof(link_line)-1,2048);feed_text(loc_line);feed_text(loc_line);
    check(count_in(TRACE_FILE," e=6 v=0\n")==1,"the first location line of the session is one event line, the second changes nothing");
    /* 35 equal 0x5201: the first, then every 10th */
    for(i=0;i<35;i++)send5201(1,0,"Teststrasse");
    check(count_in(TRACE_FILE," m=5201 ")==4,"35 equal 0x5201: the first, the 10th, 20th and 30th are lines (state change, then the sign of life)");
    check(count_in(TRACE_FILE," m=5201 s=1 i=0 ty=-1 an=1000 d=-1 st=0 r=-1 D=-1 ln=0 tl=11,0 a=1\n")>=1,"a line has the numbers of the model: state 1, index 0, the street only as its length");
    /* a maneuver for the current index: always a line */
    send5202(0,13,"Neuweg");
    check(count_in(TRACE_FILE," m=5202 s=1 i=0 ty=13 an=-90 d=-1 st=500 r=-1 D=-1 ln=0 tl=11,6 a=1\n")==1,"a 0x5202 is a line, with the type and the step of the maneuver");
    send5201(1,0,"Teststrasse");
    check(count_in(TRACE_FILE," m=5201 ")==4,"the 0x5201 after it: nothing new (the 0x5202 line already said type 13)");
    send5201(3,0,"Teststrasse");check(count_in(TRACE_FILE," m=5201 ")==5,"a new state: a line");
    send5201(3,1,"Teststrasse");check(count_in(TRACE_FILE," m=5201 ")==6&&has(TRACE_FILE," i=1 ty=-1 "),"a new index: a line (the maneuver of index 1 is not known yet: type -1)");
    send5202(1,2,0);check(count_in(TRACE_FILE," m=5202 ")==2,"the second maneuver: a line");
    send5201(3,1,"Teststrasse");check(count_in(TRACE_FILE," m=5201 ")==6,"and the 0x5201 after it adds nothing");
    send5201(3,0,"Teststrasse");check(count_in(TRACE_FILE," m=5201 ")==7&&has(TRACE_FILE," i=0 ty=13 "),"the current maneuver changes back to the first: a line (index and type)");
    {uint8_t b[96];size_t n=6;b[0]=b[1]=0x40;b19_put16(b+4,0x5204);b19_u16(b,&n,0,0x10);b19_u16(b,&n,1,0);b19_put16(b+2,(unsigned)n);send_frame(b,n);}
    check(count_in(TRACE_FILE," m=5204 ")==1,"a lane window (0x5204): a line");
    check(trace_clean(TRACE_FILE),"every byte of the file belongs to a numbers-only line");

    /* the events of the time logic */
    begin(1000,1);log_create();drain();
    len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    advance(45000);check(count_in(TRACE_FILE," e=1 ")==0,"45 s of silence: not hidden yet, no line");
    advance(200);check(count_in(TRACE_FILE," e=1 v=0\n")==1&&has(TRACE_FILE," a=0 e=1 "),"a little later: one hide event, and the line says a=0");
    advance(30000);check(count_in(TRACE_FILE," e=1 ")==1&&count_in(TRACE_FILE," e=3 ")==0,"nothing more from silence, nothing forgotten");
    send5201(0,-1,0);
    advance(3200);check(count_in(TRACE_FILE," e=2 v=0\n")==0,"state 0 after a hidden route: nothing to end");
    advance(30000);check(count_in(TRACE_FILE," e=3 v=0\n")==1&&has(TRACE_FILE," e=3 v=0\n")&&trace_clean(TRACE_FILE),"30 s of state 0: one forget event");
    begin(1000,1);log_create();drain();
    send5202(0,13,0);send5202(1,13,0);send5202(2,13,0);send5201(1,2,0);send5201(0,-1,0);
    advance(3200);check(count_in(TRACE_FILE," e=2 v=0\n")==1,"state 0 for 3 s while shown: one end event");
    send5201(1,0,0);
    check(count_in(TRACE_FILE," e=4 v=0\n")==1&&stage_value("new_route_detected")>=0,"a new route (index back to 0 after a state-0 phase): one new-route event");
    stage_flush(&R);check(stage_is("new_route_detected",1)&&stage_is("ended_by_state0",1),"and the counters agree with the lines");

    /* a text can not get into the file */
    begin(1000,1);log_create();drain();
    send5202(0,13,"weiterfahren");
    send5201(1,0,"hauptstrasse nr 7 geheim");
    check(count_in(TRACE_FILE,"geheim")==0&&count_in(TRACE_FILE,"strasse")==0&&count_in(TRACE_FILE,"weiter")==0&&count_in(TRACE_FILE," 7 ")==0,"street texts of the phone: no byte of them in the file");
    check(count_in(TRACE_FILE," tl=24,12 ")>=1&&trace_clean(TRACE_FILE),"only their lengths (24 and 12), and every line is numbers only");

    /* the limit of 16 KiB: emptied, not renamed, goes on with an R line */
    begin(1000,1);log_create();drain();
    clears=0;
    for(i=0;i<400;i++){
        long size;
        send5202(i%3u,13,0);
        size=size_of(TRACE_FILE);
        if((unsigned)size>max_size)max_size=(unsigned)size;
        if(size>16384)clears=1;   /* here: the limit was passed */
    }
    stage_flush(&R);
    check(clears==0&&max_size<=16384&&max_size>16384-200,"400 lines: the file fills up to the limit and never passes 16384 bytes");
    check(stage_value("trace_clears")>=1&&stage_value("trace_clears")<=3,"it was emptied (counted)");
    check(starts(TRACE_FILE,"R t=")&&count_in(TRACE_FILE," k=1 n=")==1&&trace_clean(TRACE_FILE)&&truncs_of(TRACE_FILE)==(unsigned)stage_value("trace_clears"),"after the emptying the file starts with an R line (k=1), by truncating the same file");
    check(!file_named("/dev/shmem/mst2-eu-rgi.trace.tmp"),"no second file, no rename");

    /* a trace that can not be written does not disturb anything else */
    begin(1000,1);log_create();drain();deny=TRACE_FILE;
    len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    check(state_active()&&arrow_ok()&&is("/dev/shmem/mst2-eu-rgi-seen","1\n")&&R.st.applied==2,"the trace file can not be opened: state file, markers and counters are the same");
    deny=0;

    /* the replay of the first drive leaves a clean trace of a few dozen lines */
    {
        char state_a[600],stage_a[2000];
        replay(1000,2048,state_a,stage_a,0);
        check(trace_clean(TRACE_FILE)&&lines_of(TRACE_FILE)>=15&&lines_of(TRACE_FILE)<=40&&size_of(TRACE_FILE)<5000&&count_in(TRACE_FILE," m=5202 ")==2&&count_in(TRACE_FILE," e=5 v=1\n")==1,"the replay of the first drive: a clean trace of a few dozen short lines, two 0x5202 lines, one session line");
        check(count_in(TRACE_FILE," e=1 v=0\n")==1&&count_in(TRACE_FILE," m=5201 s=1 i=0 ty=1 an=-90 d=-1 st=840 r=1020 D=14000 ln=0 tl=0,4 a=1\n")==1,"the hide after the silence is an event line, and the line of the arrow of the first turn has its numbers");
        check(count_in(TRACE_FILE," m=5201 s=1 i=-1 ty=-1 an=1000 d=-1 st=0 r=-1 D=14000 ln=0 tl=0,0 a=1\n")==1,"message 11 (0 s, no length in the same message): the time is -1 in the line, the length of the route is the old one");
    }
}

/* ---- the driver log is emptied when it gets too big (log_trim) ---- */
static int writer_fd;
static void writer_line(void){static char noise[2000];int i;for(i=0;i<1999;i++)noise[i]='x';noise[1999]='\n';(void)write(writer_fd,noise,2000);}
static void test_trim(void){
    static char line[8192];size_t len;int i;long last;
    begin(1000,1);log_create();drain();
    len=b19_line(12,line);feed(line,len,2048);
    check(state_active(),"trim: a route is shown");
    writer_fd=open(INPUT,O_WRONLY);lseek(writer_fd,0,SEEK_END);
    while(size_of(INPUT)<57000)writer_line();
    drain();for(i=0;i<8;i++){fake_ms+=100;drain();}
    last=size_of(INPUT);
    check(last<60000&&!R.st.trims,"trim: below the limit nothing happens");
    while(size_of(INPUT)<60000)writer_line();
    drain();check(size_of(INPUT)>=60000,"trim: not while lines are coming in");
    for(i=0;i<5;i++){fake_ms+=100;drain();}
    check(size_of(INPUT)==0&&R.st.trims==1&&R.st.trim_failed==0,"trim: quiet: emptied");
    check(state_active()&&R.st.resets==0,"trim: the route stays, no new session");
    (void)write(writer_fd,line,b19_line(14,line));
    check(size_of(INPUT)==(long)b19_line(14,line),"trim: the writer goes on at the start, no hole");
    i=(int)R.st.applied+(int)R.st.ignored+(int)R.st.rejected;drain();
    check(R.position==size_of(INPUT)&&(int)R.st.applied+(int)R.st.ignored+(int)R.st.rejected>i,"trim: and is read");
    /* a message half before, half after */
    len=b19_line(12,line);
    while(size_of(INPUT)<60000)writer_line();
    (void)write(writer_fd,line,len/2);drain();for(i=0;i<5;i++){fake_ms+=100;drain();}
    check(R.st.trims==2&&size_of(INPUT)==0,"trim: emptied in the middle of a line");
    {uint32_t n=R.st.rx_5201;(void)write(writer_fd,line+len/2,len-len/2);drain();check(R.st.rx_5201==n+1u,"trim: the message is whole all the same");}
    /* never quiet: at twice the size it is done anyway */
    last=0;for(i=0;i<200;i++){writer_line();fake_ms+=100;drain();writer_line();drain();if(size_of(INPUT)>last)last=size_of(INPUT);}
    check(R.st.trims>=4&&last>=60000&&last<=124000,"trim: lines all the time: done at twice the size, again and again");
    /* the writer is not found: nothing is touched, tried again later */
    close(writer_fd);
    begin(1000,1);log_create();drain();
    writer_fd=open(INPUT,O_WRONLY);
    while(size_of(INPUT)<62000)writer_line();
    lseek(writer_fd,5,SEEK_SET);
    drain();for(i=0;i<30;i++){fake_ms+=100;drain();}
    check(size_of(INPUT)>=62000&&R.st.trims==0&&R.st.trim_failed==1,"trim: writer not at the end: left alone, counted once");
    lseek(writer_fd,0,SEEK_END);
    {int second=open(INPUT,O_WRONLY);lseek(second,0,SEEK_END);while(size_of(INPUT)<80000)writer_line();lseek(second,0,SEEK_END);drain();for(i=0;i<30;i++){fake_ms+=100;drain();}
     check(size_of(INPUT)>=80000&&R.st.trims==0&&R.st.trim_failed==2,"trim: two writers: left alone");close(second);}
    close(writer_fd);
}
void test_main(void){
    static char state_a[600],stage_a[2000],state_b[600],stage_b[2000];
    char line[700];size_t len;uint8_t frame[96];size_t n;unsigned i,before,writes;
    static const struct{uint64_t start;size_t chunk;const char *what;} runs[]={
        {1000u,2048u,"replay of the first drive, clock at 1 s, 2048 byte reads"},
        {1000u,7u,"replay, the log arrives in pieces of 7 bytes: the same result"},
        {1000u,1u,"replay, the log arrives byte by byte: the same result"},
        {0xFFFFFFFFull-20000u,2048u,"replay with the 32-bit clock wrapping 20 s after the start: the same result"},
        {0xFFFFFFFFull-9100u,7u,"replay with the clock wrapping inside the 9.2 s silence: the same result"},
        {0x7FFFFFFFull-5000u,1u,"replay with the clock crossing 2^31: the same result"},
        {0x100000000ull*3u+5u,2048u,"replay with the clock far beyond 2^32 ms (49.7 days, a 64-bit counter here): the same result"}
    };
    out("route guidance relay (host test with a fake file system and clock)\n");

    /* ---- the constants the sender, the HMI and the relay agree on ---- */
    check(DCC_HIDE_MS==45000u&&DCC_END_HOLD_MS==3000u&&DCC_END_FORGET_MS==30000u&&DCC_REROUTE_HOLD_MS==20000u&&DCC_ARRIVE_SHOW_MS==5000u,"time constants: hide 45 s, end 3 s, forget 30 s, reroute 20 s, arrival 5 s");
    check(same(OUTPUT,"/dev/shmem/mst2-eu-rgi.state")&&same(SEEN,"/dev/shmem/mst2-eu-rgi-seen")&&same(LOC,"/dev/shmem/mst2-eu-rgi-loc")&&same(SESSION,"/dev/shmem/mst2-eu-rgi-session"),"file names of the state file and the three markers");

    /* ---- start without a log ---- */
    begin(1000,1);
    check(R.session==1&&R.have_clock&&is(SEEN,"0\n")&&is(LOC,"0\n")&&is(SESSION,"1\n")&&is(STATE,"active=0\nstate=0\n"),"start: seen 0, loc 0, session 1, the state file says nothing is active");
    check(relay_pump(&R)==250&&relay_pump(&R)==250&&stage_is("iap2_log_open_failed",1)&&stage_is("iap2_log_opened",0),"no log yet: it waits 250 ms and counts the failed open (flushed at the first one)");
    for(i=0;i<20;i++)relay_pump(&R);
    check(truncs_of(STAGE)==3&&stage_is("iap2_log_open_failed",17),"22 failed opens: the counter file is written at the 1st, 9th and 17th only");
    log_create();
    check(relay_pump(&R)==100&&R.st.opened==1&&has(DCC_STAGE_EVENTS,"reading the iAP2 driver log"),"the log appears: opened once, one event");
    check(R.position==0&&R.session==1,"opening the log the first time is no new session");

    /* ---- the replay of the first drive ---- */
    for(i=0;i<sizeof(runs)/sizeof(runs[0]);i++){
        char *state=i?state_b:state_a,*stage=i?stage_b:stage_a;
        replay(runs[i].start,runs[i].chunk,state,stage,1);
        out("       (");num((unsigned)total);out(" expectations)\n");
        if(i){check(same(state,state_a)&&same(stage,stage_a),runs[i].what);}
        else check(1,runs[0].what);
    }
    check(has(STATE,"active=1\nstate=1\ntype=1\nangle=-90\nlht=0\nroads=\ndist=840\nstep=840\nstreet=Teststra\xC3\x9F" "e\nafter=T-99\nrtt=1020\ndest=14000\neta=17000"),"state file after the replay: the contract's lines and their order, the arrow of the first turn");

    /* ---- the old failure: 9.2 s without a 0x5201 and the arrow was gone ---- */
    begin(1000,1);log_create();drain();
    len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    check(state_active()&&arrow_ok(),"maneuver, then the list that names it: the arrow is in the state file");
    writes=truncs_of(STATE);
    for(i=0;i<5;i++)advance(1000);
    check(state_active()&&arrow_ok()&&truncs_of(STATE)==writes,"5.0 s of silence (the old limit): still shown, still the same arrow, the state file not rewritten");
    for(i=0;i<5;i++)advance(1000);
    check(state_active()&&arrow_ok(),"10 s of silence: still the arrow, type 1, angle -90, step 840");
    check(R.guide.route.maneuvers[0].valid&&R.guide.hold.known,"the route and the cache are still in the relay");

    /* ---- counters of everything that is not a plain route message ---- */
    begin(1000,1);log_create();drain();
    static const uint8_t own5200[]={0x40,0x40,0x00,0x0C,0x52,0x00,0x00,0x06,0x00,0x00,0x00,0x10},msg5203[]={0x40,0x40,0x00,0x0C,0x52,0x03,0x00,0x06,0x00,0x00,0x00,0x10},msg5205[]={0x40,0x40,0x00,0x06,0x52,0x05};
    n=ctrl_line(own5200,sizeof(own5200),line);feed(line,n,2048);
    n=ctrl_line(msg5203,sizeof(msg5203),line);feed(line,n,2048);
    stage_flush(&R);
    check(stage_is("own_5200_seen",1)&&stage_is("rx_5203",1)&&stage_is("route_messages_applied",0)&&stage_is("route_messages_not_applied",0)&&is(SEEN,"0\n"),"our own 0x5200 and a 0x5203 are counted, they are neither applied nor rejected, and they do not set 'seen'");
    n=ctrl_line(msg5205,sizeof(msg5205),line);feed(line,n,2048);
    stage_flush(&R);
    check(stage_is("rx_52_other",1)&&stage_is("route_messages_applied",0)&&stage_is("route_messages_not_applied",0),"a 0x52xx the decoder refuses is counted as rx_52_other");
    n=6;frame[0]=frame[1]=0x40;b19_put16(frame+4,0x5201);b19_u16(frame,&n,0,9);b19_u8(frame,&n,1,1);b19_put16(frame+2,(unsigned)n);
    len=ctrl_line(frame,n,line);feed(line,len,2048);
    stage_flush(&R);
    check(stage_is("rx_5201",1)&&stage_is("route_messages_not_applied",1)&&stage_is("route_messages_applied",0)&&is(SEEN,"0\n")&&is(STATE,"active=0\nstate=0\n"),"a 0x5201 for another component is counted and rejected, nothing changes");
    n=6;frame[0]=frame[1]=0x40;b19_put16(frame+4,0x5201);b19_u16(frame,&n,0,0x10);b19_u8(frame,&n,1,9);b19_u32(frame,&n,10,250);b19_put16(frame+2,(unsigned)n);
    len=ctrl_line(frame,n,line);feed(line,len,2048);
    stage_flush(&R);
    check(stage_is("rx_5201",2)&&stage_is("route_messages_applied",1)&&stage_is("fields_ignored",1)&&stage_is("last_state",0)&&is(SEEN,"1\n"),"state 9 is skipped as a field (counted), the rest of the message is used, 'seen' is set");
    frame_lane_window(frame,&n,0);len=ctrl_line(frame,n,line);feed(line,len,2048);
    stage_flush(&R);
    check(stage_is("rx_5204",1)&&stage_is("route_messages_applied",2)&&stage_is("last_message_id",0x5204),"a lane window (0x5204) before the 0x5201 that names it is applied");
    n=6;frame[0]=frame[1]=0x40;b19_put16(frame+4,0x5201);b19_u16(frame,&n,0,0x10);b19_u8(frame,&n,1,1);b19_u16(frame,&n,13,0);b19_u16(frame,&n,16,0);b19_u8(frame,&n,18,1);b19_put16(frame+2,(unsigned)n);
    len=ctrl_line(frame,n,line);feed(line,len,2048);
    check(state_active()&&has(STATE,"\nlanes=2\nlane0=0,1,"),"then the window shows: lanes=2 and lane0 in the state file");

    /* ---- sessions ---- */
    begin(1000,1);log_create();drain();
    feed(link_line,sizeof(link_line)-1,2048);
    check(R.session==1&&is(SESSION,"1\n"),"the first StartIdentification of the log: still session 1");
    feed_text(loc_line);len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    check(is(LOC,"1\n")&&is(SEEN,"1\n")&&state_active()&&arrow_ok(),"session 1: location seen, route shown with its arrow");
    feed_text(loc_line);stage_flush(&R);
    check(stage_is("loc_seen",1)&&lines_of(DCC_STAGE_EVENTS)==3,"a second location line in the same session changes nothing and is no new event");
    before=writes_of(SESSION);wlogn=0;
    feed(link_line,sizeof(link_line)-1,2048);
    check(R.session==2&&is(SESSION,"2\n")&&is(LOC,"0\n")&&is(SEEN,"0\n")&&is(STATE,"active=0\nstate=0\n")&&writes_of(SESSION)==before+1,"a second StartIdentification: session 2, markers back to 0, the state file empty");
    check(first_write_of(LOC)>=0&&first_write_of(LOC)<first_write_of(SESSION)&&first_write_of(SESSION)<first_write_of(SEEN),"a new session writes the markers in the order loc, session, seen");
    check(truncs_of(SEEN)==0&&truncs_of(LOC)==0&&truncs_of(SESSION)==0,"the markers are written in place: never truncated first, so a reader never finds one empty");
    stage_flush(&R);
    check(stage_is("session_no",2)&&stage_is("loc_seen",0)&&stage_is("first_rx_after_loc_ms",0)&&stage_is("rx_5201",1)&&stage_is("rx_5202",1)&&stage_is("route_messages_applied",2),"session 2: new session number, loc_seen back to 0, the counters go on");
    check(has(DCC_STAGE_EVENTS,"new iAP2 session, number 2"),"the new session is an event");
    len=b19_line(15,line);feed(line,len,2048);
    check(state_active()&&has(STATE,"\ntype=-1\nangle=1000\n")&&!arrow_ok(),"session 2: the old maneuver is gone (state 1 with a list, but nothing cached)");
    advance(1000);feed_text(loc_line);advance(700);len=b19_line(15,line);feed(line,len,2048);
    stage_flush(&R);
    check(stage_is("first_rx_after_loc_ms",0)&&stage_is("route_messages_applied",4),"a location line after the first message of a session: nothing is timed (the time is only taken for the first message, and only after a location line)");
    feed(link_line,sizeof(link_line)-1,2048);
    check(R.session==3&&is(SESSION,"3\n"),"a third StartIdentification: session 3");
    /* a log that starts over (mm-ipod restarted, the file is shorter than what was read) */
    {struct ffile *f=file_named(INPUT);f->size=0;}
    drain();
    stage_flush(&R);
    check(R.session==4&&is(SESSION,"4\n")&&stage_is("iap2_log_restarts",1)&&stage_is("session_no",4)&&is(STATE,"active=0\nstate=0\n")&&R.position==0,"the log shrinks: restart counted, new session 4, nothing of the old reading kept");
    feed(link_line,sizeof(link_line)-1,2048);
    check(R.session==4,"the StartIdentification that opens the restarted log is the start of session 4, not another one");
    feed(link_line,sizeof(link_line)-1,2048);
    check(R.session==5,"a further StartIdentification is session 5");
    /* ---- the log read fails: it is opened again and read from its start, which is a new session ---- */
    begin(1000,1);log_create();drain();
    feed(link_line,sizeof(link_line)-1,2048);len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    check(R.session==1&&state_active()&&arrow_ok(),"reopen test: session 1 with a shown arrow");
    before=R.st.opened;fail_read=1;drain();stage_flush(&R);
    check(R.fd<0&&R.session==1,"a failing read: the log is closed");
    drain();stage_flush(&R);
    check(R.st.opened==before+1&&stage_is("iap2_log_opened",(long)before+1)&&R.session==2&&is(SESSION,"2\n")&&has(DCC_STAGE_EVENTS,"new iAP2 session, number 2"),"the next pass opens it again (counted): a new session");
    check(state_active()&&arrow_ok()&&R.session==2&&is(SEEN,"1\n"),"the log is read from its start again: the old StartIdentification is the opening one (no third session), the route is rebuilt from it");

    /* ---- the clock steps back: no hide, no huge gap ---- */
    begin(100000,1);log_create();drain();
    len=b19_line(12,line);feed(line,len,2048);len=b19_line(14,line);feed(line,len,2048);
    advance(3000);fake_ms-=50000;drain();drain();
    check(state_active(),"the clock steps back by 50 s: still shown");
    len=b19_line(16,line);feed(line,len,2048);stage_flush(&R);
    check(state_active()&&stage_value("max_gap_5201_ms")<100000&&stage_value("max_gap_5201_ms")>=0,"the gap across the step back is not counted as a gap");
    advance(44000);check(state_active(),"and the time limit counts on from there: 44 s later still shown");
    advance(1100);check(!state_active(),"45.1 s later hidden");

    /* ---- a state 0 that lasts: ended after 3 s, forgotten after 30 s ---- */
    begin(1000,1);log_create();drain();
    len=b19_line(13,line);feed(line,len,2048);len=b19_line(15,line);feed(line,len,2048);
    n=6;frame[0]=frame[1]=0x40;b19_put16(frame+4,0x5201);b19_u16(frame,&n,0,0x10);b19_u8(frame,&n,1,0);b19_put16(frame+2,(unsigned)n);
    len=ctrl_line(frame,n,line);feed(line,len,2048);
    check(state_active()&&starts(STATE,"active=1\nstate=0\n"),"state 0: not dropped at once");
    advance(2900);check(state_active(),"2.9 s later still shown");
    advance(200);stage_flush(&R);
    check(is(STATE,"active=0\nstate=0\n")&&stage_is("ended_by_state0",1)&&stage_is("forgotten_cache",0)&&R.guide.route.maneuvers[0].valid,"after 3 s of state 0: not shown, counted once, the route is still kept");
    advance(26000);stage_flush(&R);
    check(stage_is("forgotten_cache",0)&&R.guide.route.maneuvers[0].valid,"29.1 s after the state 0: nothing forgotten yet");
    advance(1000);stage_flush(&R);
    check(stage_is("forgotten_cache",1)&&!R.guide.route.maneuvers[0].valid&&stage_is("ended_by_state0",1),"30 s of state 0: forgotten (once), the cache is empty");
    advance(30000);stage_flush(&R);
    check(stage_is("forgotten_cache",1)&&stage_is("ended_by_state0",1)&&stage_is("hidden_by_silence",0),"a longer state 0 does not count again");

    /* ---- no clock in the radio: the relay counts its own 100 ms passes ---- */
    begin(1000,0);log_create();drain();
    check(!R.have_clock,"no clock: the relay notices at its start");
    len=b19_line(12,line);feed(line,len,2048);
    for(i=0;i<448;i++)drain();
    check(state_active(),"no clock: 44.9 s after a 0x5201 still shown");
    drain();check(state_active(),"no clock: 45.0 s still shown");
    drain();check(!state_active()&&is(STATE,"active=0\nstate=1\n"),"no clock: 45.1 s hidden");
    begin(1000,0);log_create();drain();
    feed_text(loc_line);drain();drain();len=b19_line(12,line);feed(line,len,2048);stage_flush(&R);
    check(is(LOC,"1\n")&&stage_is("first_rx_after_loc_ms",300)&&state_active(),"no clock: the time from the location line to the first message is counted in passes");

    /* ---- the counter file is not written more often than it has to be ---- */
    begin(1000,1);log_create();drain();
    {char noise[41];for(i=0;i<40;i++)noise[i]='x';noise[39]='\n';noise[40]=0;
     before=truncs_of(STATE);
     for(i=0;i<1000;i++){feed(noise,40,2048);advance(0);fake_ms+=100;}}
    check(truncs_of(STAGE)>=5&&truncs_of(STAGE)<=9,"1000 passes with a growing log and nothing else: the counter file is written about every 12.8 s (a few times, not every pass)");
    check(truncs_of(STATE)==before,"and the state file is not written at all");
    stage_flush(&R);before=truncs_of(STAGE);
    for(i=0;i<500;i++){fake_ms+=100;drain();}
    check(truncs_of(STAGE)==before&&size_of(STAGE)<1160,"500 passes without any change: no write, and the file stays small");
    len=b19_line(12,line);feed(line,len,2048);len=b19_line(14,line);feed(line,len,2048);
    before=truncs_of(STAGE);for(i=0;i<32;i++){fake_ms+=100;drain();}
    check(truncs_of(STAGE)==before+1,"after a message: the counters are written once, at the next 1.6 s mark, then quiet");
    check(has(STAGE,"iap2_log_opened=1\n")&&has(STAGE,"iap2_log_open_failed=0\n")&&has(STAGE,"iap2_log_bytes_read=")&&has(STAGE,"route_messages_applied=")&&has(STAGE,"route_messages_not_applied=")&&has(STAGE,"last_message_id=")&&has(STAGE,"route_active=")&&has(STAGE,"iap2_log_restarts="),"the eight old counters are still there");
    check(has(STAGE,"rx_5201=")&&has(STAGE,"rx_5202=")&&has(STAGE,"rx_5203=")&&has(STAGE,"rx_5204=")&&has(STAGE,"rx_52_other=")&&has(STAGE,"own_5200_seen=")&&has(STAGE,"last_state=")&&has(STAGE,"loc_seen=")&&has(STAGE,"session_no=")&&has(STAGE,"hidden_by_silence=")&&has(STAGE,"ended_by_state0=")&&has(STAGE,"forgotten_cache=")&&has(STAGE,"max_gap_5201_ms=")&&has(STAGE,"fields_ignored=")&&has(STAGE,"first_rx_after_loc_ms=")&&has(STAGE,"state_seq="),"and the sixteen counters of the contract");
    check(has(STAGE,"switch_off_active=")&&has(STAGE,"switch_changes=")&&has(STAGE,"marker_write_failed=")&&has(STAGE,"trace_clears="),"and the four counters of the switch, the markers and the trace");
    check(starts(STAGE,"# mst2-eu stage v1 rgi t="),"the stage file starts with its header");

    test_markers();
    test_switch();
    test_trace();
    test_trim();

    /* ---- the thread ---- */
    thread_ok=1;check(dcc_relay_start()==0,"dcc_relay_start: 0 when the thread starts");
    thread_ok=0;check(dcc_relay_start()==-1,"dcc_relay_start: -1 when it does not");

    out(failures?"=== FAILED\n":"=== ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}
#ifdef SAN_BUILD
int main(void){test_main();return 0;}
#else
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
#endif
