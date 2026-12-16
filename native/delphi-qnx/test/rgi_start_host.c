/* Host test (freestanding) for the 0x5200 sender in src/rgi_start.c. The source is included directly; the C library and the
 * iap2 client functions are fakes. It checks WHEN a frame is sent, WHAT is sent and which counters are written: waiting for the stock
 * location update, the fallback after RGI_LOC_WAIT_MS, a new session starting afresh, the cadence (5 x 2 s, then every 30 s), the end by
 * "seen", old states without the marker files, the arrow switch file (nothing is sent while it says OFF; read once per second; sent again after
 * ON), and the counter file. It does not prove that the real libiap2client.so, mm-ipod, the relay
 * or an iPhone behave this way. */
#ifdef SAN_BUILD
/* Sanitizer build (see native/rgi/README.md): the file fakes get other names, so that they do not replace the functions of the C library that the
 * sanitizer runtime itself calls. Only the names change, not one line of the test. */
#define open fake_open
#define close fake_close
#define lseek fake_lseek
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
#include "../src/rgi_start.c"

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

#define NFILES 16
struct ffile{char name[64];char data[4096];long size;int used;};
static struct ffile files[NFILES];
static struct{int file;long pos;int open;}fds[8];
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static unsigned arrows_tries;        /* open() calls on the arrow switch file, whether it exists or not */
static const char *fail_read_of;     /* read() of this file fails */
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
int open(const char *path,int flags,...){
    int f=-1,i;
    if(same(path,"/dev/shmem/mst2-eu-feat-arrows"))arrows_tries++;
    for(i=0;i<NFILES;i++)if(files[i].used&&same(files[i].name,path))f=i;
    if(f<0){
        if(!(flags&O_CREAT))return -1;
        for(i=0;i<NFILES;i++)if(!files[i].used){f=i;files[i].used=1;files[i].size=0;
            {int k=0;for(;path[k]&&k<63;k++)files[i].name[k]=path[k];files[i].name[k]=0;}break;}
    }
    if(f<0)return -1;
    if(flags&O_TRUNC)files[f].size=0;
    for(i=0;i<8;i++)if(!fds[i].open){fds[i].open=1;fds[i].file=f;fds[i].pos=0;return i;}
    return -1;
}
int close(int fd){fds[fd].open=0;return 0;}
off_t lseek(int fd,off_t off,int w){if(w==SEEK_END)fds[fd].pos=files[fds[fd].file].size+off;else fds[fd].pos=off;return fds[fd].pos;}
ssize_t write(int fd,const void *b,size_t n){struct ffile *f=&files[fds[fd].file];
    if(fds[fd].pos+(long)n>(long)sizeof(f->data))return -1;
    memcpy(f->data+fds[fd].pos,b,n);fds[fd].pos+=(long)n;if(fds[fd].pos>f->size)f->size=fds[fd].pos;return (ssize_t)n;}
ssize_t read(int fd,void *b,size_t n){struct ffile *f=&files[fds[fd].file];long left=f->size-fds[fd].pos;
    if(fail_read_of&&same(f->name,fail_read_of))return -1;
    if(left<=0)return 0;if((long)n<left)left=(long)n;memcpy(b,f->data+fds[fd].pos,(size_t)left);fds[fd].pos+=left;return left;}
void *dlopen(const char *p,int f){(void)p;(void)f;return 0;}
void *dlsym(void *h,const char *s){(void)h;(void)s;return 0;}
int pthread_create(pthread_t *t,const void *a,void *(*f)(void *),void *x){(void)t;(void)a;(void)f;(void)x;return -1;}
int pthread_detach(pthread_t t){(void)t;return 0;}
int delay(unsigned ms){(void)ms;return 0;}

static void put(const char *name,const char *text){
    int fd=open(name,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd>=0){write(fd,text,strlen(text));close(fd);}
}
static void drop(const char *name){for(int i=0;i<NFILES;i++)if(files[i].used&&same(files[i].name,name))files[i].used=0;}
static struct ffile *file_named(const char *n){for(int i=0;i<NFILES;i++)if(files[i].used&&same(files[i].name,n))return &files[i];return 0;}
static int has(const char *name,const char *needle){
    struct ffile *f=file_named(name);long n=(long)strlen(needle);
    if(!f)return 0;
    for(long i=0;i+n<=f->size;i++)if(memcmp(f->data+i,needle,(size_t)n)==0)return 1;
    return 0;
}
static int lines_of(const char *name){struct ffile *f=file_named(name);int n=0;if(!f)return 0;for(long i=0;i<f->size;i++)if(f->data[i]=='\n')n++;return n;}

static unsigned connects,sends,disconnects;
static int connect_ok=1,send_result=12;
static unsigned char last_frame[16];
static unsigned last_len;
static const char *last_path;
static int last_flags=-1;
static int fake_token;
static void *fake_connect(const char *p,int f){connects++;last_path=p;last_flags=f;return connect_ok?&fake_token:0;}
static int fake_send(void *c,const void *b,unsigned n){(void)c;sends++;last_len=n;for(unsigned i=0;i<n&&i<16;i++)last_frame[i]=((const unsigned char *)b)[i];return send_result;}
static int fake_disconnect(void *c){(void)c;disconnects++;return 0;}
static const RgiStartOps ops={fake_connect,fake_send,fake_disconnect};

static int failures;
static void check(int ok,const char *what){out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok)failures++;}

#define STAGE "/dev/shmem/mst2-eu-stage-rgisend.txt"
#define KILL "/dev/shmem/mst2-eu-disable"
#define ARROWS "/dev/shmem/mst2-eu-feat-arrows"
static RgiStartState st;
static unsigned long clk;
/* a fresh world: no file, a fresh sender state, the clock at 0 */
static void begin(void){
    for(int i=0;i<NFILES;i++)files[i].used=0;
    for(int i=0;i<8;i++)fds[i].open=0;
    connects=sends=disconnects=0;connect_ok=1;send_result=12;arrows_tries=0;fail_read_of=0;
    rgi_start_state_init(&st);clk=0;
}
/* everything the hooks have to say before the sender may act */
static void arm(void){put(RGI_READY,"offered\n");put(RGI_SEEN,"0\n");put(RGI_PERMIT,"1");}
static int step_at(unsigned long ms){clk=ms;return rgi_start_step(&st,clk,&ops);}
/* the counter file says name=value */
static int stage_is(const char *name,unsigned value){
    char line[64];unsigned n=0;
    while(name[n]){line[n]=name[n];n++;}
    line[n++]='=';n+=dcc_stage_u32(line+n,value);line[n++]='\n';line[n]=0;
    return has(STAGE,line);
}

static RgiStartInputs inp(int seen,int loc,unsigned long session){
    RgiStartInputs in;in.arrows_off=0;in.blocked=0;in.permit=1;in.offered=1;in.seen=seen;in.loc=loc;in.session=session;return in;
}

void test_main(void){
    unsigned i,before;
    unsigned long t;
    out("0x5200 sender (host test with fakes)\n");

    check(RGI_LOC_WAIT_MS==20000ul&&RGI_FAST_TRIES==5u&&RGI_FAST_GAP_MS==2000ul&&RGI_SLOW_GAP_MS==30000ul,"constants: 20 s location wait, 5 tries every 2 s, then every 30 s");

    /* ---- the old safety gates stay: nothing is sent (the location and session markers are fine, so it is the gates that hold it back) ---- */
    begin();put(RGI_LOC,"1\n");put(RGI_SESSION,"1\n");
    step_at(500);check(sends==0,"no ready file: nothing sent");
    put(RGI_READY,"pending\n");step_at(1000);check(sends==0,"ready=pending: nothing sent");
    put(RGI_READY,"omitted\n");step_at(1500);check(sends==0,"ready=omitted (after a rejection): nothing sent");
    put(RGI_READY,"offered\n");put(RGI_SEEN,"0\n");
    step_at(2000);check(sends==0,"offered, but no permit file (the hook has not allowed it): nothing sent");
    put(RGI_PERMIT,"0");step_at(2500);check(sends==0,"permit file says 0 (a connection at a lower level): nothing sent");
    put(RGI_PERMIT,"1");put(RGI_NOSEND,"x");step_at(3000);check(sends==0,"nosend file present: nothing sent");
    drop(RGI_NOSEND);put(KILL,"x");step_at(3500);check(sends==0,"kill switch file present: nothing sent");
    drop(KILL);
    check(!file_named(RGI_NOSEND)&&!file_named(KILL),"(the switches are off again)");

    /* ---- location already seen: the first frame goes out at once, with the same 12 bytes as always ---- */
    step_at(4000);
    check(sends==1&&connects==1&&disconnects==1,"loc=1, permit, offered: first frame sent at once, client closed again");
    check(last_len==12&&last_frame[0]==0x40&&last_frame[1]==0x40&&last_frame[2]==0&&last_frame[3]==12&&last_frame[4]==0x52&&last_frame[5]==0
          &&last_frame[6]==0&&last_frame[7]==6&&last_frame[8]==0&&last_frame[9]==0&&last_frame[10]==0&&last_frame[11]==0x10,
          "frame is 40 40 00 0c 52 00 00 06 00 00 00 10");
    check(last_path&&same(last_path,"/dev/ipod0")&&last_flags==0,"device /dev/ipod0, flags 0");
    check(has(RGI_LOG,"0x5200 sent through the stock iAP2 client"),"log line written");
    check(has(DCC_STAGE_EVENTS,"rgisend 0x5200 start request sent to the phone, attempt 1"),"event 'start request sent to the phone, attempt 1' written (diagnose reads it)");
    check(stage_is("tx_5200_total",1)&&stage_is("tx_5200_in_session",1)&&stage_is("wait_loc_active",0)&&stage_is("loc_fallback_used",0)&&stage_is("sessions_seen",1),
          "counters: total 1, in session 1, not waiting, no fallback, one session");
    check(has(STAGE,"# mst2-eu stage v1 rgisend t="),"counter file has the stage header of part 'rgisend'");

    /* ---- the wait for the stock location update ---- */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"0\n");
    step_at(500);
    check(sends==0&&stage_is("wait_loc_active",1),"loc=0: nothing sent, wait_loc_active=1");
    step_at(10500);step_at(19000);
    check(sends==0,"loc=0 for 18500 ms of the session: still nothing");
    check(stage_is("tx_5200_total",0)&&stage_is("loc_fallback_used",0),"counters unchanged while waiting");
    put(RGI_LOC,"1\n");step_at(19500);
    check(sends==1,"loc turns 1: sent in the next tick (before the fallback time)");
    check(stage_is("tx_5200_total",1)&&stage_is("wait_loc_active",0)&&stage_is("loc_fallback_used",0)&&stage_is("loc_wait_last_ms",19000),
          "counters: wait over, no fallback used, waited 19000 ms");
    check(has(DCC_STAGE_EVENTS,"rgisend 0x5200 sender: stock location update seen, waited ms 19000"),"event: location seen after the wait");

    /* ---- the fallback after LOC_WAIT_MS ---- */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"0\n");
    step_at(500);step_at(20499);
    check(sends==0,"fallback: 19999 ms after the start of the session: nothing yet");
    step_at(20500);
    check(sends==1,"fallback: exactly 20000 ms after the start of the session: sent");
    check(stage_is("loc_fallback_used",1)&&stage_is("wait_loc_active",0)&&stage_is("tx_5200_total",1)&&stage_is("loc_wait_last_ms",20000),"fallback counted once, not waiting any more");
    check(has(DCC_STAGE_EVENTS,"rgisend 0x5200 sender: no stock location update, asking anyway after the wait, waited ms 20000"),"event: fallback written");
    step_at(22500);step_at(24500);
    check(sends==3&&stage_is("loc_fallback_used",1),"later tries of the same session do not count the fallback again");
    put(RGI_LOC,"1\n");step_at(26500);
    check(stage_is("loc_fallback_used",1)&&sends==4,"the location update arriving late changes nothing (the cadence goes on)");

    /* ---- the cadence: 5 tries 2 s apart, then every 30 s ---- */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");
    step_at(500);check(sends==1,"cadence: try 1 at once");
    step_at(1500);step_at(2499);check(sends==1,"cadence: not before 2 s");
    step_at(2500);check(sends==2,"cadence: try 2 after 2 s");
    step_at(4500);step_at(6500);step_at(8500);
    check(sends==5,"cadence: five tries 2 s apart");
    step_at(10500);step_at(20500);step_at(38499);
    check(sends==5,"cadence: after five tries not after 2 s, nor 10 s, nor 29.999 s");
    step_at(38500);check(sends==6,"cadence: the sixth try 30 s after the fifth");
    step_at(40500);step_at(68499);check(sends==6,"cadence: and not before the next 30 s");
    step_at(68500);check(sends==7,"cadence: every 30 s");
    check(stage_is("tx_5200_total",7)&&stage_is("tx_5200_in_session",7),"counters follow the sends");
    check(has(DCC_STAGE_EVENTS,"start request sent to the phone, attempt 5")&&!has(DCC_STAGE_EVENTS,"attempt 6"),"events at the tries 1 and 5 (not at every try)");

    /* ---- a new session starts afresh (continues from the slow phase above) ---- */
    before=sends;
    put(RGI_LOC,"0\n");put(RGI_SESSION,"2\n");           /* the relay: loc 0, then the new number */
    step_at(69000);
    check(sends==before,"new session: nothing in the tick that notices it");
    check(stage_is("sessions_seen",2)&&stage_is("tx_5200_in_session",0)&&stage_is("wait_loc_active",1)&&stage_is("session_no",2)&&stage_is("tx_5200_total",7),
          "new session: sessions_seen 2, in-session counter back to 0, waiting for loc again, total kept");
    step_at(70000);step_at(80000);
    check(sends==before,"new session: waits for the location update again (no fast tries from the old slow phase)");
    put(RGI_LOC,"1\n");step_at(80500);
    check(sends==before+1,"new session: loc=1: asked at once");
    step_at(82500);step_at(84500);step_at(86500);step_at(88500);
    check(sends==before+5&&stage_is("tx_5200_in_session",5),"new session: five tries 2 s apart again");
    step_at(90500);step_at(118499);
    check(sends==before+5,"new session: then 30 s");
    step_at(118500);check(sends==before+6,"new session: the sixth after 30 s");

    /* the relay wrote the new session number but loc still says 1 (the old value): the tick that notices the number does not send */
    before=sends;put(RGI_SESSION,"3\n");
    step_at(119000);
    check(sends==before,"session change with a stale loc=1: no frame in that tick");
    step_at(119500);
    check(sends==before+1&&stage_is("tx_5200_in_session",1)&&stage_is("sessions_seen",3),"... the next tick (loc still 1) asks at once, counted in the new session");
    check(has(DCC_STAGE_EVENTS,"rgisend 0x5200 sender: iAP2 session noticed, session 3"),"event: session noticed");

    /* the same number again is not a new session */
    before=sends;step_at(120000);step_at(121500);put(RGI_SESSION,"3\n");step_at(121600);
    check(stage_is("sessions_seen",3)&&sends==before+1,"same session number: no restart, cadence goes on (2 s after the last try)");

    /* ---- seen ends the asking; seen back to 0 asks again ---- */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");
    step_at(500);step_at(2500);
    put(RGI_SEEN,"1\n");before=sends;
    for(t=60000;t<=180000;t+=60000)step_at(t);
    check(sends==before,"first 0x52xx seen: no more frames");
    check(stage_is("wait_loc_active",0),"seen: not waiting");
    put(RGI_SEEN,"0\n");step_at(240000);
    check(sends==before,"seen back to 0 (new identification): no frame in the tick that notices it");
    step_at(240500);
    check(sends==before+1,"seen back to 0: asks again at the next tick (loc still 1)");
    check(has(DCC_STAGE_EVENTS,"route messages gone (new identification), asking again, session 1"),"event: asked again after seen went back to 0");
    check(stage_is("sessions_seen",1)&&stage_is("tx_5200_in_session",1),"seen restart: same session number, in-session counter restarted");
    step_at(242500);check(sends==before+2,"seen restart: the fast cadence again");

    /* a read of seen that was caught in the middle of a rewrite: 1, 0, 1 must not produce a frame */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");put(RGI_SEEN,"1\n");
    step_at(500);put(RGI_SEEN,"");step_at(1000);put(RGI_SEEN,"1\n");step_at(1500);step_at(2000);
    check(sends==0,"a torn read of seen (1, empty, 1) sends nothing");

    /* seen back to 0 in an old state without the markers: the 20 s wait counts from the restart */
    begin();arm();put(RGI_SEEN,"1\n");
    step_at(500);put(RGI_SEEN,"0\n");step_at(60000);step_at(60500);
    check(sends==0,"no markers, seen back to 0: not at once (the wait counts from the restart)");
    step_at(79999);check(sends==0,"... not 19999 ms after the restart");
    step_at(80000);check(sends==1&&stage_is("loc_fallback_used",1),"... and 20 s after it, by the fallback");

    /* ---- old state: the relay writes neither loc nor session ---- */
    begin();arm();
    step_at(500);
    check(sends==0&&stage_is("wait_loc_active",1)&&stage_is("sessions_seen",0)&&stage_is("session_no",0),"no marker files: counted from the first tick, waiting, no session seen");
    step_at(20499);check(sends==0,"no marker files: nothing for 19999 ms");
    step_at(20500);check(sends==1&&stage_is("loc_fallback_used",1)&&stage_is("sessions_seen",0),"no marker files: sent after 20 s by the fallback, never blocked");
    step_at(22500);step_at(24500);step_at(26500);step_at(28500);
    check(sends==5,"no marker files: five tries 2 s apart");
    step_at(58499);check(sends==5,"no marker files: then 30 s");
    step_at(58500);check(sends==6,"no marker files: the sixth after 30 s");

    /* the session marker appears late (the relay started after the sender): that is a new session, started afresh */
    begin();arm();put(RGI_LOC,"1\n");
    step_at(500);
    check(sends==1&&stage_is("sessions_seen",0),"loc=1 without a session file: sent at the first tick");
    put(RGI_SESSION,"1\n");step_at(1000);
    check(sends==1&&stage_is("sessions_seen",1)&&stage_is("session_no",1),"a session number appearing later is a new session (no frame in the tick that notices it)");
    step_at(1500);
    check(sends==2&&stage_is("tx_5200_in_session",1),"... and it is asked afresh in the next tick");
    put(RGI_SESSION,"");step_at(2000);step_at(2500);
    check(stage_is("sessions_seen",1)&&stage_is("session_no",1),"the session file going empty (a torn read) is not a new session");

    /* ---- the permit goes away and comes back ---- */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");
    step_at(500);step_at(2500);
    put(RGI_PERMIT,"0");before=sends;
    step_at(60000);step_at(120000);
    check(sends==before,"the hook withdraws the permit (level went down): no more frames");
    put(RGI_PERMIT,"1");step_at(120500);
    check(sends==before+1,"the permit is back after a long time: one frame at once (the 2 s gap is long over), loc is 1");

    /* the permit arrives late and loc is still 0: the 20 s count from the start of the session is already over, so it goes at once */
    begin();put(RGI_READY,"offered\n");put(RGI_SEEN,"0\n");put(RGI_SESSION,"1\n");put(RGI_LOC,"0\n");
    step_at(500);step_at(30000);
    check(sends==0,"no permit yet: nothing sent, whatever the time");
    put(RGI_PERMIT,"1");step_at(31000);
    check(sends==1&&stage_is("loc_fallback_used",1),"permit arrives after more than 20 s without loc: sent at once by the fallback (counted)");

    /* ---- failures are counted and the cadence goes on ---- */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");
    connect_ok=0;step_at(500);
    check(connects==1&&sends==0&&stage_is("tx_5200_failed",1)&&stage_is("tx_5200_total",0),"connect fails: no send, counted as failed");
    check(has(RGI_LOG,"iap2_connect failed"),"connect failure is logged");
    check(has(DCC_STAGE_EVENTS,"0x5200: iap2_connect failed, attempt 1"),"connect failure is an event");
    step_at(1500);check(connects==1,"connect failure: next try after 2 s, not earlier");
    connect_ok=1;step_at(2500);check(sends==1&&stage_is("tx_5200_total",1)&&stage_is("tx_5200_failed",1),"connect works again: sent, counters add up");
    send_result=-1;step_at(4500);
    check(sends==2&&stage_is("tx_5200_total",1)&&stage_is("tx_5200_failed",2)&&stage_is("tx_5200_in_session",1),"raw send fails: counted as failed, not as sent");
    check(has(RGI_LOG,"raw send failed"),"send failure is logged");

    check(rgi_start_step(0,clk,&ops)==0,"NULL state is handled");
    {RgiStartOps bad={0,fake_send,fake_disconnect};check(rgi_start_step(&st,clk,&bad)==0,"NULL function pointer is handled");}
    {RgiStartOps bad2={fake_connect,0,fake_disconnect};check(rgi_start_step(&st,clk,&bad2)==0,"NULL raw send pointer is handled");}

    /* ---- the first tick writes the counter file, even when nothing may be sent ---- */
    begin();
    step_at(500);
    check(file_named(STAGE)&&stage_is("tx_5200_total",0)&&stage_is("sessions_seen",0),"first tick writes the counter file (zeros): the sender is alive");
    put(STAGE,"sentinel\n");step_at(1000);step_at(1500);
    check(has(STAGE,"sentinel")&&!has(STAGE,"tx_5200_total"),"unchanged counters: the file is not rewritten");

    /* ---- the budget of log lines: many sessions can not fill the shared logs ---- */
    begin();arm();put(RGI_LOC,"1\n");
    for(i=1;i<=60;i++){
        char num[4];num[0]=(char)('0'+(i/10));num[1]=(char)('0'+(i%10));num[2]='\n';num[3]=0;
        put(RGI_SESSION,num);step_at(i*100000ul);step_at(i*100000ul+500);
    }
    check(lines_of(DCC_STAGE_EVENTS)==(int)RGI_EVENT_BUDGET,"event lines of this thread are capped at the budget");
    check(lines_of(RGI_LOG)<=(int)RGI_NOTE_BUDGET,"log lines of this thread are capped at the budget");
    check(stage_is("sessions_seen",60)&&stage_is("tx_5200_total",60),"counters keep counting after the log budget is used up");

    /* ---- the arrow switch (/dev/shmem/mst2-eu-feat-arrows): a first character '0' holds the sender back, everything else is ON ---- */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");
    step_at(500);
    check(sends==1&&arrows_tries==1&&stage_is("switch_off_active",0)&&stage_is("switch_changes",0),"no switch file: ON, sent, the file was looked at once, counters 0 and 0");
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");put(ARROWS,"0\n");
    step_at(500);
    check(sends==0&&connects==0&&stage_is("switch_off_active",1)&&stage_is("switch_changes",1)&&stage_is("tx_5200_total",0)&&stage_is("wait_loc_active",0),"the file says 0 at the first tick: nothing sent, no client opened, switch_off_active 1, one change");
    check(has(DCC_STAGE_EVENTS,"rgisend 0x5200 sender: arrow switch OFF (file mst2-eu-feat-arrows starts with 0), nothing is sent, change no 1"),"event: switch OFF");
    /* it is read once per second, ticks come every 500 ms */
    step_at(1000);step_at(1500);step_at(2000);step_at(2500);step_at(3000);
    check(arrows_tries==4&&sends==0,"ticks every 500 ms: the switch file is read once per second (500 ms, 1000, 2000, 3000: 4 times in all), still nothing sent");
    step_at(60000);step_at(120000);check(sends==0&&connects==0,"OFF for two minutes: nothing is sent, wherever the clock is (the 20 s wait of the location does not matter)");
    /* ON again: the file is read at the next due tick, then the sender asks at once (the session is old, location seen) */
    put(ARROWS,"1\n");step_at(120500);
    check(sends==0&&stage_is("switch_off_active",1),"the file says 1, but it was read 500 ms ago: not yet");
    step_at(121000);
    check(sends==1&&stage_is("switch_off_active",0)&&stage_is("switch_changes",2)&&stage_is("tx_5200_total",1),"one second after the last reading: ON, sent at once, two changes");
    check(has(DCC_STAGE_EVENTS,"rgisend 0x5200 sender: arrow switch ON again, change no 2"),"event: switch ON again");
    step_at(123000);check(sends==2,"and the fast cadence goes on (2 s)");
    /* what counts as OFF and what as ON */
    put(ARROWS,"0");step_at(124000);check(stage_is("switch_off_active",1)&&sends==2,"'0' without a newline: OFF");
    put(ARROWS,"");step_at(125000);check(stage_is("switch_off_active",0)&&sends==3,"an empty file: ON (and the fast cadence goes on: sent)");
    put(ARROWS,"0 off\n");step_at(126000);check(stage_is("switch_off_active",1),"'0 off': OFF");
    drop(ARROWS);step_at(127000);check(stage_is("switch_off_active",0),"the file is deleted: ON");
    put(ARROWS,"x");step_at(128000);check(stage_is("switch_off_active",0)&&stage_is("switch_changes",6),"'x': ON, no change (six changes so far: OFF, ON, OFF, ON, OFF, ON)");
    put(ARROWS," 0");step_at(129000);check(stage_is("switch_off_active",0),"a space in front of the 0: ON (only the first character counts)");
    put(ARROWS,"0\n");step_at(130000);fail_read_of=ARROWS;before=sends;
    step_at(131000);step_at(132000);step_at(140000);
    check(stage_is("switch_off_active",1)&&sends==before,"a read that fails keeps OFF (nothing is sent)");
    fail_read_of=0;put(ARROWS,"1\n");step_at(141000);
    fail_read_of=ARROWS;before=sends;step_at(142000);step_at(143000);
    check(stage_is("switch_off_active",0),"a read that fails keeps ON");
    fail_read_of=0;
    /* the clock of the sender counts 32-bit milliseconds: the wrap does not change the rate */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");
    step_at(0xFFFFFF00ul);step_at(0xFFFFFF00ul+500ul);step_at(0xFFFFFF00ul+1000ul);step_at(0xFFFFFF00ul+1500ul);step_at(0xFFFFFF00ul+2000ul);   /* 0xFFFFFF00 + 1000 wraps in 32 bits (on a 64-bit unsigned long it does not) */
    check(arrows_tries==3,"clock ticks every 500 ms across the 32-bit wrap: read at 0, 1000, 2000 (three times)");
    /* 10 changes: the shared event log gets four lines about it, the counters count them all */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");
    for(i=0;i<10;i++){put(ARROWS,"0\n");step_at(1000ul+4000ul*i);step_at(2000ul+4000ul*i);put(ARROWS,"1\n");step_at(3000ul+4000ul*i);step_at(4000ul+4000ul*i);}
    {unsigned c=0;const struct ffile *f=file_named(DCC_STAGE_EVENTS);long k,n=(long)strlen("arrow switch");
     if(f)for(k=0;k+n<=f->size;k++)if(memcmp(f->data+k,"arrow switch",(size_t)n)==0)c++;
     check(c==4,"ten OFF/ON rounds: four event lines about the switch, not one per change");}
    check(stage_is("switch_changes",20),"and the counter has all twenty changes");
    /* the switch holds the sender back even in the seen/restart logic: a new session while OFF sends nothing, and the counters go on */
    begin();arm();put(RGI_SESSION,"1\n");put(RGI_LOC,"1\n");put(ARROWS,"0\n");
    step_at(500);put(RGI_SESSION,"2\n");step_at(1500);step_at(2500);step_at(3500);
    check(sends==0&&stage_is("sessions_seen",2)&&stage_is("switch_off_active",1),"a new session while OFF: counted, nothing sent");
    put(ARROWS,"1\n");step_at(4500);step_at(5500);
    check(sends>=1&&stage_is("switch_off_active",0),"... and after ON the new session is asked (the first try right away)");
    /* the pure decision */
    {
        RgiStartState s;RgiStartInputs in;unsigned f;
        rgi_start_state_init(&s);
        in=inp(0,1,5);in.arrows_off=1;f=rgi_start_decide(&s,&in,1000);
        check((f&RGI_D_SWITCH)&&!(f&RGI_D_SEND)&&s.switch_off_active==1&&s.switch_changes==1&&s.attempts==0,"decide: OFF at the first tick: switch flag, nothing to send, no try used up");
        in=inp(0,1,5);in.arrows_off=1;f=rgi_start_decide(&s,&in,1500);
        check(!(f&RGI_D_SWITCH)&&!(f&RGI_D_SEND)&&s.switch_changes==1,"decide: still OFF: no flag, no send");
        in=inp(1,1,5);in.arrows_off=1;f=rgi_start_decide(&s,&in,2000);
        check(!(f&RGI_D_SEND)&&s.was_seen==1,"decide: seen=1 while OFF: remembered, nothing sent");
        in=inp(0,1,5);in.arrows_off=0;f=rgi_start_decide(&s,&in,2500);
        check((f&RGI_D_SWITCH)&&(f&RGI_D_RESTART)&&!(f&RGI_D_SEND)&&s.switch_off_active==0&&s.switch_changes==2,"decide: ON and seen back to 0 in one tick: both flags, restart, no send in that tick");
        in=inp(0,1,5);f=rgi_start_decide(&s,&in,3000);
        check((f&RGI_D_SEND)&&s.attempts==1,"decide: the next tick sends");
    }

    /* ---- the pure decision function: no files at all ---- */
    {
        RgiStartState s;RgiStartInputs in;unsigned f;
        rgi_start_state_init(&s);
        in=inp(0,1,5);f=rgi_start_decide(&s,&in,1000);
        check((f&RGI_D_SEND)&&(f&RGI_D_NEW_SESSION)&&(f&RGI_D_LOC)&&!(f&RGI_D_FALLBACK)&&!(f&RGI_D_RESTART),"decide: first tick, loc=1, session 5: send, session, loc flags");
        check(s.sessions_seen==1&&s.session==5&&s.attempts==1&&s.tx_total==0,"decide: state after the first tick (tx counters belong to the I/O part)");
        in=inp(0,1,5);f=rgi_start_decide(&s,&in,1500);
        check(f==0,"decide: 500 ms later: nothing");
        in=inp(0,1,0);f=rgi_start_decide(&s,&in,3000);
        check((f&RGI_D_SEND)&&s.session==5&&s.sessions_seen==1,"decide: session file reads 0 (torn): the session stays 5, cadence goes on");
        in=inp(0,1,6);f=rgi_start_decide(&s,&in,3500);
        check(f==RGI_D_NEW_SESSION&&s.attempts==0&&s.released==0,"decide: new session 6: restart, no send in this tick");
        in=inp(0,1,6);f=rgi_start_decide(&s,&in,4000);
        check((f&RGI_D_SEND)&&(f&RGI_D_LOC)&&s.attempts==1,"decide: the next tick sends");
        in=inp(1,1,6);f=rgi_start_decide(&s,&in,4500);
        check(f==0&&s.was_seen==1,"decide: seen=1: nothing, remembered");
        in=inp(0,1,6);f=rgi_start_decide(&s,&in,5000);
        check(f==RGI_D_RESTART&&s.attempts==0,"decide: seen back to 0: restart flag, no send");
        in=inp(0,1,6);f=rgi_start_decide(&s,&in,5500);
        check((f&RGI_D_SEND)&&s.attempts==1,"decide: next tick sends");
        in=inp(1,1,7);f=rgi_start_decide(&s,&in,6000);
        check(f==RGI_D_NEW_SESSION&&s.session==7&&s.was_seen==1,"decide: new session while seen is still 1 (stale): restart, no send");
        in=inp(0,0,7);f=rgi_start_decide(&s,&in,6500);
        check(f==RGI_D_RESTART&&s.attempts==0,"decide: seen goes to 0 afterwards: restarted again, no send in that tick");
        {RgiStartInputs blocked=inp(0,1,7);blocked.blocked=1;f=rgi_start_decide(&s,&blocked,7000);
         check(!(f&RGI_D_SEND)&&s.wait_loc_active==0,"decide: blocked: no send, not waiting for loc");}
        in=inp(0,0,7);in.permit=1;
        rgi_start_state_init(&s);
        f=rgi_start_decide(&s,&in,0);
        check(f==RGI_D_NEW_SESSION&&s.wait_loc_active==1,"decide: loc=0: waiting");
        f=rgi_start_decide(&s,&in,RGI_LOC_WAIT_MS-1ul);
        check(!(f&RGI_D_SEND),"decide: LOC_WAIT_MS - 1: still waiting");
        f=rgi_start_decide(&s,&in,RGI_LOC_WAIT_MS);
        check((f&RGI_D_SEND)&&(f&RGI_D_FALLBACK)&&s.loc_fallback_used==1&&s.loc_wait_last_ms==RGI_LOC_WAIT_MS&&s.wait_loc_active==0,"decide: LOC_WAIT_MS: fallback, counted");
        f=rgi_start_decide(&s,&in,RGI_LOC_WAIT_MS+1ul);
        check(f==0&&s.loc_fallback_used==1,"decide: the fallback is counted once per session");
    }

    /* ---- the number in the session file ---- */
    begin();
    put(RGI_SESSION,"3\n");check(rgi_file_number(RGI_SESSION)==3ul,"session file '3\\n' reads 3");
    put(RGI_SESSION,"0007");check(rgi_file_number(RGI_SESSION)==7ul,"session file '0007' reads 7");
    put(RGI_SESSION,"12 x");check(rgi_file_number(RGI_SESSION)==12ul,"session file '12 x' reads 12");
    put(RGI_SESSION,"999999999\n");check(rgi_file_number(RGI_SESSION)==999999999ul,"nine digits are fine");
    put(RGI_SESSION,"1234567890\n");check(rgi_file_number(RGI_SESSION)==0ul,"ten digits read as 0");
    put(RGI_SESSION,"x1");check(rgi_file_number(RGI_SESSION)==0ul,"text reads as 0");
    put(RGI_SESSION,"");check(rgi_file_number(RGI_SESSION)==0ul,"an empty file reads as 0");
    drop(RGI_SESSION);check(rgi_file_number(RGI_SESSION)==0ul,"a missing file reads as 0");

    out(failures?"=== FAILED\n":"=== ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}
#ifdef SAN_BUILD
int main(void){test_main();return 0;}
#else
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
#endif
