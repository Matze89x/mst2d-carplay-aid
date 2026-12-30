/* Host test (freestanding) of the video part that runs inside the factory NavigationServer: src/video_gate.c itself is compiled in, with a fake
 * file system, a fake isoTX, a fake clock and a fake shared slot. The worker thread runs in the test thread; every delay() of the worker advances
 * the fake clock and calls the scenario, which publishes access units like the phone side does, plays the factory's own writes, and checks what
 * reached isoTX and what the diagnosis files say.
 *
 *   gate_host              clock present: profile W (paced), settings file (profile U, other shape, refused), stops, queue overflow, kill switch
 *   gate_host built with -DNO_CLOCK   the radio has no usable clock: the part falls back to profile U by itself */
#include "../src/video_gate.c"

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
static void out_num(unsigned long v){char b[24];int n=0;if(!v)b[n++]='0';while(v){b[n++]=(char)('0'+v%10);v/=10;}while(n){char c=b[--n];sys3(SYS_write,1,(long)&c,1);}}
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}

/* ---- fake file system ---------------------------------------------------------------------------------------------------------------------- */
#define NFILES 48
#define FDATA 9000
struct ffile{char name[96];char data[FDATA];long size;int used;};
static struct ffile files[NFILES];
static struct{int file;long pos;int open;}fds[16];
#define FD_ISO 50
#define FD_SLOT 51
static int eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static const char *find(const char *hay,long n,const char *needle){
    long i,k,m=(long)strlen(needle);
    for(i=0;i+m<=n;i++){for(k=0;k<m;k++)if(hay[i+k]!=needle[k])break;if(k==m)return hay+i;}
    return 0;}

static int fail_journal_open;   /* beta.25: 1 = the boot journal cannot be opened for writing (a full or busy partition) */
static unsigned journal_writes;  /* how often the journal was opened for writing */
static int fk_open(const char *path,int flags,...){
    int f=-1,i;
    if(eq(path,"/dev/transport_server/spawn/isoTX"))return FD_ISO;
    if(eq(path,"/dev/shmem/mst2_eu_alt111"))return FD_SLOT;
    if(eq(path,DCC_BOOT_JOURNAL)&&(flags&(O_WRONLY|O_TRUNC))){journal_writes++;if(fail_journal_open)return -1;}
    for(i=0;i<NFILES;i++)if(files[i].used&&eq(files[i].name,path))f=i;
    if(f>=0&&(flags&O_CREAT)&&(flags&O_EXCL))return -1;
    if(f<0){
        if(!(flags&O_CREAT))return -1;
        for(i=0;i<NFILES;i++)if(!files[i].used){f=i;files[i].used=1;files[i].size=0;{int k=0;for(;path[k]&&k<95;k++)files[i].name[k]=path[k];files[i].name[k]=0;}break;}
    }
    if(f<0)return -1;
    if(flags&O_TRUNC)files[f].size=0;
    for(i=0;i<16;i++)if(!fds[i].open){fds[i].open=1;fds[i].file=f;fds[i].pos=0;return i;}
    return -1;
}
static int fk_close(int fd){if(fd>=0&&fd<16)fds[fd].open=0;return 0;}

/* isoTX: what reaches it */
struct isow{uint32_t ms;unsigned len;uint8_t head[16];};
static struct isow iso_w[4000];
static unsigned iso_count;
static uint8_t iso_first[64*188];
static unsigned iso_first_len;
static int fail_next_write;
static uint32_t fake_ms=10000;

/* What reaches isoTX is checked as a receiver would: the continuity counters of the video PID must be gapless and every PES packet must have the length
 * it declares (only unbounded PES packets, length 0, are exempt). A PAT starts a new session. */
static unsigned vcc_last=0xff,cc_errors,pes_errors;
static long pes_declared=-1,pes_got;
static void ts_check(const uint8_t *b,size_t n){
    size_t i;
    for(i=0;i+188<=n;i+=188){
        const uint8_t *p=b+i;unsigned pid=((unsigned)(p[1]&0x1fu)<<8)|p[2];
        if(pid==0){vcc_last=0xff;pes_declared=-1;pes_got=0;continue;}
        if(pid!=0x11)continue;
        {
            unsigned cc=p[3]&15u,off=(p[3]&0x20u)?5u+p[4]:4u;
            if(vcc_last!=0xff&&cc!=((vcc_last+1u)&15u))++cc_errors;
            vcc_last=cc;
            if(p[1]&0x40u){
                if(pes_declared>0&&pes_got!=pes_declared+6)++pes_errors;
                pes_declared=(long)(((unsigned)p[off+4]<<8)|p[off+5]);pes_got=0;
            }
            pes_got+=(long)(188u-off);
        }
    }
}
static ssize_t fk_write(int fd,const void *b,size_t n){
    if(fd==FD_ISO){
        if(fail_next_write){fail_next_write=0;return -1;}
        if(n%188u==0)ts_check((const uint8_t *)b,n);
        if(iso_count<4000){iso_w[iso_count].ms=fake_ms;iso_w[iso_count].len=(unsigned)n;memcpy(iso_w[iso_count].head,b,n<16?n:16);}
        if(!iso_first_len&&n<=sizeof(iso_first)){memcpy(iso_first,b,n);iso_first_len=(unsigned)n;}
        iso_count++;
        return (ssize_t)n;
    }
    if(fd<0||fd>=16||!fds[fd].open)return -1;
    {struct ffile *f=&files[fds[fd].file];
     if(fds[fd].pos+(long)n>FDATA)return -1;
     memcpy(f->data+fds[fd].pos,b,n);fds[fd].pos+=(long)n;if(fds[fd].pos>f->size)f->size=fds[fd].pos;return (ssize_t)n;}
}
static ssize_t fk_writev(int fd,const struct iovec *v,int c){size_t t=0;int i;(void)fd;for(i=0;i<c;i++)t+=v[i].iov_len;return (ssize_t)t;}
static int fk_clock(int id,void *ts){
    uint32_t *w=(uint32_t *)ts;
    (void)id;
#ifdef NO_CLOCK
    (void)w;return -1;
#else
    w[0]=fake_ms/1000u;w[1]=(fake_ms%1000u)*1000000u;return 0;
#endif
}
ssize_t read(int fd,void *b,size_t n){
    struct ffile *f;long left;
    if(fd<0||fd>=16||!fds[fd].open)return -1;
    f=&files[fds[fd].file];left=f->size-fds[fd].pos;
    if(left<=0)return 0;if((long)n<left)left=(long)n;memcpy(b,f->data+fds[fd].pos,(size_t)left);fds[fd].pos+=left;return (ssize_t)left;}
off_t lseek(int fd,off_t off,int w){
    if(fd==FD_SLOT)return (off_t)sizeof(struct dcc_video_slot);
    if(fd<0||fd>=16)return -1;
    if(w==SEEK_END)fds[fd].pos=files[fds[fd].file].size+off;else fds[fd].pos=off;return fds[fd].pos;}
static struct dcc_video_slot fake_slot;
void *mmap(void *a,size_t l,int p,int f,int fd,off_t o){(void)a;(void)l;(void)p;(void)f;(void)o;return fd==FD_SLOT?(void *)&fake_slot:MAP_FAILED;}
int fsync(int fd){(void)fd;return 0;}
int fstat(int fd,void *p){(void)fd;(void)p;return -1;}   /* no file times here: the boot breaker counts as before beta.43 */
int pthread_detach(pthread_t t){(void)t;return 0;}
static void *(*worker_fn)(void *);
int pthread_create(pthread_t *t,const void *attr,void *(*fn)(void *),void *arg){(void)attr;(void)arg;*t=1;worker_fn=fn;return 0;}
static int self_handle;
void *dlopen(const char *p,int f){(void)f;return p==NULL?(void *)&self_handle:NULL;}
void *dlsym(void *h,const char *s){
    if(h==(void *)&self_handle)return (void *)&self_handle;
    if(h==RTLD_NEXT){
        if(eq(s,"open"))return (void *)fk_open;
        if(eq(s,"close"))return (void *)fk_close;
        if(eq(s,"write"))return (void *)fk_write;
        if(eq(s,"writev"))return (void *)fk_writev;
        if(eq(s,"clock_gettime"))return (void *)fk_clock;
    }
    return NULL;
}

/* ---- helpers of the scenario ----------------------------------------------------------------------------------------------------------------- */
static int failures,checks;
static void check(int ok,const char *what){checks++;out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok)failures++;}
static const struct ffile *file_named(const char *n){int i;for(i=0;i<NFILES;i++)if(files[i].used&&eq(files[i].name,n))return &files[i];return 0;}
static int has_event(const char *text){const struct ffile *f=file_named(DCC_STAGE_EVENTS);return f&&find(f->data,f->size,text)!=0;}
/* value of "key=" in the counter file of the gate (written first, as the part would at its next period); -1 when absent */
static long counter(const char *key){
    const struct ffile *f;
    char pat[64];size_t n=0,i=0;const char *p;long v=0;
    stage_flush_gate(fake_ms);
    f=file_named("/dev/shmem/mst2-eu-stage-gate.txt");
    if(!f)return -1;
    pat[n++]='\n';while(key[i])pat[n++]=key[i++];pat[n++]='=';pat[n]=0;
    p=find(f->data,f->size,pat);if(!p)return -1;
    p+=n;while(*p>='0'&&*p<='9'){v=v*10+(*p-'0');p++;}return v;}
static void put_file(const char *name,const char *text){int fd=fk_open(name,O_WRONLY|O_CREAT|O_TRUNC,0666);if(fd>=0){fk_write(fd,text,strlen(text));fk_close(fd);}}
static void drop_file(const char *n){int i;for(i=0;i<NFILES;i++)if(files[i].used&&eq(files[i].name,n))files[i].used=0;}
#define CONF "/sdc1/mst2d-carplay-aid/mst2-eu-ts.conf"
#define KILL "/dev/shmem/mst2-eu-disable"

static uint64_t pts_clock=9000;
/* the phone side: one access unit into the shared slot (a key frame carries SPS 42 c0 1f, PPS, then the IDR NAL) */
static void publish(size_t n,int key){
    static uint8_t au[DCC_VIDEO_SLOT_CAPACITY];
    size_t i;
    au[0]=0;au[1]=0;au[2]=0;au[3]=1;
    if(key){au[4]=0x67;au[5]=0x42;au[6]=0xc0;au[7]=0x1f;au[8]=0x95;au[9]=0xa0;au[10]=0;au[11]=0;au[12]=0;au[13]=1;au[14]=0x68;au[15]=0xce;au[16]=0x3c;au[17]=0x80;au[18]=0;au[19]=0;au[20]=0;au[21]=1;au[22]=0x65;}
    else au[4]=0x41;
    for(i=key?23:5;i<n;i++)au[i]=(uint8_t)(i*7u+n);
    pts_clock+=3600;
    dcc_video_slot_publish(&fake_slot,au,n,pts_clock,DCC_VIDEO_FLAG_ACTIVE|(key?DCC_VIDEO_FLAG_IDR:0u));
}
static void publish_stop(void){dcc_video_slot_publish(&fake_slot,NULL,0,0,DCC_VIDEO_FLAG_STOP);}
/* the factory's own write into isoTX: 1 when it reached the device, 0 when the part swallowed it */
static int factory_write(void){unsigned before=iso_count;static uint8_t b[34*188];write(FD_ISO,b,sizeof(b));return iso_count!=before;}
static unsigned pid_of(const uint8_t *p){return ((unsigned)(p[1]&0x1fu)<<8)|p[2];}
static uint64_t pcr_of(const uint8_t *p){return ((uint64_t)p[6]<<25)|((uint64_t)p[7]<<17)|((uint64_t)p[8]<<9)|((uint64_t)p[9]<<1)|(uint64_t)(p[10]>>7);}

static int phase,entered;
static uint32_t phase_t0,next_pub;
static unsigned mark,base_iso;
static long au_before,base_a,base_b,base_c,base_sum,base_kb,base_gaps,base_bytes,need_before,lostp_before,wait_before,lost_before,raised_before,ovf_before,fit_before;
static unsigned pes_before;
static int key_pub;
static void go(void){phase++;phase_t0=fake_ms;entered=0;}
static void finish(void){
    out("checks: ");out_num((unsigned long)checks);out(failures?"  === FAILED\n":"  === ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}

#ifndef NO_CLOCK
static void scenario(void){
    uint32_t t=fake_ms-phase_t0;
    (void)entered;
    switch(phase){
    case 0:   /* the first look of the worker (the empty slot was just reset: nothing is counted for it) */
        check(counter("worker_started")==1&&counter("iso_opens")==1&&counter("iso_fd_known")==1,"worker started on the first isoTX open (diagnosis file written)");
        check(counter("clock_ok")==1&&counter("profile_u")==0,"clock present: profile W");
        check(counter("stop_slot_reset")==0&&counter("sessions")==0,"an empty slot before the phone sends anything is not counted as a stop");
        check(!custom_active&&factory_write(),"no phone video: factory writes reach isoTX");
        publish(3000,0);go();break;
    case 1:   /* a P frame without a key frame before it */
        if(t<20)break;
        check(counter("access_units")==1&&counter("access_units_waiting_for_key")==1,"P frame first: counted, waits for a key frame");
        check(counter("sessions")==0&&!custom_active,"no session, the factory keeps the map");
        iso_first_len=0;base_iso=iso_count;mark=iso_count;publish(6000,1);go();break;
    case 2:   /* the key frame: the first block is written at once */
        if(!custom_active&&t<50)break;
        check(custom_active&&iso_count>mark&&counter("map_ownership_on")==1&&counter("access_units_key")==1,"key frame: first block written, map ownership taken");
        check(iso_first_len==34*188&&pid_of(iso_first)==0x1000&&pid_of(iso_first+188)==0&&pid_of(iso_first+376)==0x10,"first block: 34 packets, PCR packet, PAT, PMT");
        check(iso_first[188+1]==0x40&&iso_first[188+3]==0x10,"PAT: payload start, counter 0");
        check(iso_first[376+22]==0x28&&iso_first[376+24]==0x42&&iso_first[376+26]==0x1f,"PMT: AVC descriptor from the SPS of the stream (profile 0x42, level 0x1f)");
        check(has_event("first block written: map ownership taken")&&has_event("own first block, packet 1 (PAT)")&&has_event("profile W (factory-like, paced)"),"events: first block, own PAT, profile");
        check(has_event("map stream: PMT PID")&&has_event("map stream: PCR PID")&&has_event("map stream: packets per block"),"events name the numbers used");
        check(!factory_write(),"factory write is swallowed while the map belongs to us");
        mark=iso_count;next_pub=40;go();break;
    case 3:   /* 400 ms of running: a block every 13 ms, PCR +1170, an access unit every 40 ms */
        if(t>=next_pub&&t<400){publish(1800,0);next_pub+=40;}
        if(t>=400){
            unsigned i,n=iso_count-mark,spacing_ok=1,pcr_ok=1;
            check(n>=29&&n<=32,"400 ms of running: about 31 blocks");
            for(i=mark+1;i<iso_count;i++){
                unsigned d=iso_w[i].ms-iso_w[i-1].ms;
                if(d<11||d>15)spacing_ok=0;
                if(iso_w[i].len!=34*188||pid_of(iso_w[i].head)!=0x1000||pcr_of(iso_w[i].head)-pcr_of(iso_w[i-1].head)!=1170)pcr_ok=0;
            }
            check(spacing_ok,"blocks are 11 to 15 ms apart (13 ms on average)");
            check(pcr_ok,"every block starts with a PCR packet, +1170 ticks (13 ms) per block");
            check(counter("blocks_written_total")==(long)(iso_count-base_iso),"counter of blocks equals what reached isoTX");
            check(counter("video_packets")>=100&&counter("null_packets")>500,"video packets and padding counted");
            check(counter("map_ownership_now")==1&&counter("queue_overflows")==0&&counter("write_failures")==0,"ownership on, no overflow, no write failure");
            go();
        }
        break;
    case 4:   /* the phone sends nothing for 2 s: the map goes back to the factory */
        if(t<2300)break;
        check(!custom_active&&counter("stop_no_frames_2s")==1&&counter("last_stop_reason")==3&&has_event("no new video frame for 2 s"),"no frames for 2 s: map ownership returns to the factory (counter, reason, event)");
        check(factory_write(),"factory writes reach isoTX again");
        iso_first_len=0;mark=iso_count;publish(5000,1);go();break;
    case 5:   /* the next key frame = a new session, PAT and PMT again with counter 0 */
        if(!custom_active&&t<50)break;
        check(custom_active&&counter("sessions")==2&&counter("map_ownership_on")==2,"second session started by the next key frame");
        check(iso_w[mark].len==34*188&&pid_of(iso_first)==0x1000&&pid_of(iso_first+188)==0&&iso_first[188+3]==0x10,"first block of the new session: PCR, PAT with counter 0");
        au_before=counter("access_units");publish_stop();go();break;
    case 6:
        if(t<20)break;
        check(!custom_active&&counter("stop_phone_stopped")==1&&has_event("the phone stopped the video"),"the phone stopped the video: back to the factory (counter, event)");
        check(counter("access_units")==au_before,"the stop marker is not counted as an access unit");
        fail_next_write=1;publish(4000,1);go();break;
    case 7:   /* the write of the first block fails */
        if(t<20)break;
        check(!custom_active&&counter("write_failures")==1&&counter("stop_write_failed")==1&&has_event("writing to isoTX failed"),"write to isoTX failed: back to the factory, counted and logged");
        check(counter("sessions")==3&&counter("map_ownership_on")==2,"the failed session is counted, ownership was never taken for it");
        check(factory_write(),"factory path works after the failure");
        publish(4000,1);go();break;
    case 8:   /* a settings file selects profile U for the next session; the current one ends by itself */
        if(t<20)break;
        check(custom_active&&counter("sessions")==4,"after a failed write the next key frame opens a new session");
        put_file(CONF,"# test\nprofile=u\n");go();break;
    case 9:
        if(t<2300)break;
        check(!custom_active&&counter("stop_no_frames_2s")==2,"stale again");
        mark=iso_count;publish(20000,1);go();break;
    case 10:
        if(!custom_active&&t<50)break;
        check(counter("profile_u")==1&&counter("conf_state")==1&&has_event("applied: profile U"),"settings file profile=u: profile U, event");
        check(custom_active&&counter("u_blocks_written")>=1&&iso_w[mark].len==64*188&&pid_of(iso_w[mark].head)==0,"profile U: blocks of 64 packets as the access unit arrives, PAT first");
        put_file(CONF,"profile=w\nblock_packets=20\nblock_ms=25\npmt_pid=100\npcr_pid=101\nvideo_pid=102\nlead_ms=200\n");go();break;
    case 11:
        if(t<2300)break;
        check(!custom_active,"profile U also ends after 2 s without frames");
        iso_first_len=0;mark=iso_count;publish(6000,1);go();break;
    case 12:
        if(!custom_active&&t<50)break;
        check(counter("profile_u")==0&&counter("conf_state")==1&&counter("conf_keys")==7,"settings file with another shape applied (7 keys)");
        check(iso_w[mark].len==20*188&&pid_of(iso_w[mark].head)==0x101,"first block of the new shape: 20 packets, PCR on PID 0x101");
        check(pid_of(iso_first+188)==0&&pid_of(iso_first+376)==0x100,"PAT on PID 0, PMT on PID 0x100");
        put_file(CONF,"block_ms=10\nblock_packets=banana\n");go();break;
    case 13:
        if(t<2300)break;
        mark=iso_count;publish(6000,1);go();break;
    case 14:
        if(!custom_active&&t<50)break;
        check(counter("conf_state")==101&&counter("conf_error_line")==2&&has_event("REFUSED"),"bad settings file: refused as a whole, status 1, line 2 named");
        check(iso_w[mark].len==34*188&&counter("profile_u")==0,"the defaults of profile W are used after a refused file");
        drop_file(CONF);
        publish(240000,0);go();break;
    case 15:   /* queue overflow: a huge access unit, then another big one before the first has drained */
        if(t<2)break;
        publish(100000,0);go();break;
    case 16:
        if(t<10)break;
        check(counter("queue_overflows")==1&&has_event("queue full"),"queue full: the access unit that does not fit is dropped, counted, event");
        check(custom_active&&counter("queue_max")>1000,"the stream (null packets) keeps running while it waits for the next key frame");
        publish(2000,0);go();break;
    case 17:
        if(t<10)break;
        check(counter("access_units_waiting_for_key")>=2,"frames before the next key frame are dropped, not queued");
        publish(3000,1);go();break;
    case 18:
        if(t<300)break;
        check(counter("sessions")==7&&counter("access_units_key")==8,"sessions and key frames counted");
        put_file(KILL,"1");go();break;
    case 19:   /* kill switch */
        if(t<700)break;
        check(!custom_active&&counter("stop_kill_switch")==1&&has_event("kill switch"),"kill switch file: map ownership returns to the factory");
        check(factory_write(),"factory writes reach isoTX with the kill switch");
        drop_file(KILL);
        publish(3000,1);go();break;
    case 20:
        if(t<1000)break;
        check(custom_active&&counter("sessions")==8,"kill switch removed: the next key frame starts a session again");
        check(counter("slot_has_way_back")==1,"the slot is mapped writable: there is a way back to the phone side");
        check(cc_errors==0,"so far every counter of the video PID that reached isoTX was gapless");
        publish_stop();go();break;
    case 21:   /* beta.17: a clean start for the numbers that describe the shape of the stream */
        if(t<20)break;
        check(!custom_active,"the stop marker gives the map back (a fresh start for the measurement)");
        base_a=counter("au_gaps_over_100ms");base_b=counter("windows_1s");base_c=counter("access_units_key");
        base_sum=counter("window_au_sum");base_kb=counter("window_kb_sum");base_gaps=counter("idr_count_gaps");base_bytes=counter("bytes_in_kb");
        next_pub=0;key_pub=0;go();break;
    case 22:   /* 25 access units a second for 2.2 s, a key frame at the start and one a second later */
        if(t>=next_pub&&t<2200){publish(1800,(next_pub==0||(t>=1000&&!key_pub))?1:0);if(t>=1000)key_pub=1;next_pub+=40;}
        if(t>=2300){
            long wn=counter("windows_1s")-base_b,asum=counter("window_au_sum")-base_sum,kbsum=counter("window_kb_sum")-base_kb,gaps=counter("idr_count_gaps")-base_gaps;
            long last=counter("idr_gap_last_ms"),kb=counter("bytes_in_kb")-base_bytes;
            check(wn>=2,"windows of one second are closed (two of them in 2.3 s)");
            check(counter("au_gaps_over_100ms")==base_a,"no gap over 100 ms between the access units of the steady stream");
            check(wn>=2&&asum>=23*wn&&asum<=27*wn,"about 25 access units in every window");
            check(wn>=2&&kbsum>=40*wn&&kbsum<=46*wn,"about 44 KB in every window (25 x 1800 bytes)");
            check(counter("access_units_key")==base_c+2&&gaps==1&&last>=900&&last<=1100,"the gap between two key frames is measured (about 1000 ms), the first key frame of the session included");
            check(counter("au_gap_max_ms")>=40,"the largest gap between access units is recorded");
            check(kb>=90&&kb<=100,"the bytes that came in are counted (kilobytes)");
            /* a frame lost between the phone side and the gate: two publishes before the gate looks again */
            wait_before=counter("access_units_waiting_for_key");lost_before=counter("slot_loss_events");lostp_before=counter("slot_publishes_lost");
            raised_before=counter("key_requests_raised");need_before=(long)fake_slot.need_events;
            publish(1800,0);publish(1800,0);go();
        }
        break;
    case 23:
        if(t<10)break;
        check(counter("slot_loss_events")==lost_before+1&&counter("slot_publishes_lost")==lostp_before+1,"the jump of the slot sequence is seen: one loss event, one publish lost");
        check(counter("access_units_waiting_for_key")==wait_before+1,"the delta frame behind the lost one is not passed on");
        check(counter("key_requests_raised")==raised_before+1&&(long)fake_slot.need_events==need_before+1&&(fake_slot.need_reasons&DCC_VIDEO_NEED_JUMP),"a key frame is asked for through the slot, once");
        check(counter("key_request_open_now")==1&&custom_active,"the request is open and the stream keeps running (the picture stays)");
        publish(1800,0);go();break;
    case 24:
        if(t<10)break;
        check(counter("access_units_waiting_for_key")==wait_before+2&&(long)fake_slot.need_events==need_before+1,"more delta frames are dropped, still one request for the episode");
        publish(6000,1);go();break;
    case 25:
        if(t<20)break;
        check(counter("key_request_open_now")==0&&counter("key_wait_max_ms")>0&&counter("key_wait_max_ms")<5000,"the key frame ends the episode (the wait is recorded)");
        publish(1800,0);go();break;
    case 26:
        if(t<10)break;
        check(counter("access_units_waiting_for_key")==wait_before+2,"delta frames are passed on again after the key frame");
        publish(1800,0);publish(1800,0);next_pub=40;go();break;
    case 27:   /* the key frame never comes: the picture is not held for ever */
        if(t>=next_pub&&t<5600){publish(1800,0);next_pub+=40;}
        if(t>=5700){
            check(!custom_active&&counter("stop_no_key_frame")==1&&counter("last_stop_reason")==8&&has_event("no key frame came after the request"),"no key frame within 5 s of the request: the factory has the map again (counter, reason, event)");
            check(counter("key_requests_raised")>=raised_before+3,"the delta frames that went on arriving asked again after the stop (a new episode)");
            publish(6000,1);go();
        }
        break;
    case 28:
        if(!custom_active&&t<50)break;
        check(custom_active&&counter("key_request_open_now")==0,"the next key frame starts the map stream again");
        publish(1800,0);go();break;
    case 29:   /* queue overflow while a key frame arrives: the waiting access units are dropped, the key frame goes in, nothing is cut in half */
        if(t<400)break;   /* let the queue run empty */
        ovf_before=counter("queue_overflows");fit_before=counter("overflow_key_fitted");pes_before=pes_errors;
        publish(20000,0);go();break;                       /* A: 109 packets */
    case 30:
        if(t<26)break;                                      /* two blocks of A have left: A is in flight */
        publish(250000,0);go();break;                       /* B: 1359 packets, waiting */
    case 31:
        if(t<6)break;
        publish(100000,1);go();break;                       /* K: a key frame of 544 packets: 1359 + 544 does not fit */
    case 32:
        if(t<10)break;
        check(counter("queue_overflows")==ovf_before+1&&counter("overflow_key_fitted")==fit_before+1,"the queue was full when a key frame arrived: counted, and the key frame went in");
        check(counter("key_request_open_now")==0&&custom_active,"no request and no gap in the stream: the key frame itself restarts the chain");
        go();break;
    case 33:
        if(t<1500)break;   /* everything has left */
        check(cc_errors==0,"the continuity counters of all video packets that reached isoTX stayed gapless, also over the overflow");
        check(pes_errors==pes_before,"the access unit in flight was finished: no PES packet was cut in half");
        go();break;
    /* ---- beta.25: the worker confirms the boot in the journal, and repeats it when the write fails (src/video_gate.c boot_service, dcc_boot.h) ---- */
    case 34:   /* the journal as the start of this boot left it: a trial boot, not confirmed; nothing is tried in the first 120 s */
        check(fake_ms<110000u&&counter("boot_confirm_tries")==0&&counter("boot_confirm_state")==0&&boot_retry.tries==0,"boot confirmation: not tried in the first 120 s");
        check(file_named(DCC_BOOT_JOURNAL)&&find(file_named(DCC_BOOT_JOURNAL)->data,file_named(DCC_BOOT_JOURNAL)->size,"J1 P 01 - ")!=0,"boot confirmation: the journal says trial boot 1, unconfirmed");
        fail_journal_open=1;journal_writes=0;go();break;
    case 35:
        if(fake_ms<119900u)break;
        check(boot_retry.tries==0&&journal_writes==0,"boot confirmation: still nothing just before 120 s");
        go();break;
    case 36:
        if(fake_ms<120600u)break;
        check(boot_retry.tries==1&&boot_retry.state==DCC_BOOT_RETRY_ACTIVE&&journal_writes==1&&counter("boot_confirm_tries")==1,"boot confirmation: the first attempt at 120 s fails (journal cannot be written), it stays active");
        check(file_named(DCC_BOOT_JOURNAL)&&find(file_named(DCC_BOOT_JOURNAL)->data,file_named(DCC_BOOT_JOURNAL)->size,"J1 P 01 - ")!=0,"boot confirmation: the journal is untouched (unconfirmed)");
        go();break;
    case 37:
        if(fake_ms<129500u)break;
        check(boot_retry.tries==1&&journal_writes==1,"boot confirmation: no second attempt in the 10 s after the first");
        go();break;
    case 38:
        if(fake_ms<130600u)break;
        check(boot_retry.tries==2&&journal_writes==2&&boot_retry.state==DCC_BOOT_RETRY_ACTIVE,"boot confirmation: the second attempt 10 s after the first, fails again");
        fail_journal_open=0;go();break;   /* the partition works again */
    case 39:
        if(fake_ms<140600u)break;
        check(boot_retry.tries==3&&boot_retry.state==DCC_BOOT_RETRY_CONFIRMED&&dcc_boot_confirmed&&counter("boot_confirm_state")==1,"boot confirmation: the third attempt works: confirmed");
        check(file_named(DCC_BOOT_JOURNAL)&&find(file_named(DCC_BOOT_JOURNAL)->data,file_named(DCC_BOOT_JOURNAL)->size,"J1 O 00 - 5483\n")!=0,"boot confirmation: the journal says O/00 (the vector 'J1 O 00 - 5483')");
        check(file_named("/dev/shmem/mst2-eu-rgi.log")&&find(file_named("/dev/shmem/mst2-eu-rgi.log")->data,file_named("/dev/shmem/mst2-eu-rgi.log")->size,"boot confirmed (stayed up)")!=0,"boot confirmation: the guard log says 'boot confirmed'");
        base_iso=journal_writes;go();break;
    case 40:
        if(fake_ms<260000u)break;
        check(boot_retry.tries==3&&journal_writes==base_iso,"boot confirmation: once confirmed, the worker never touches the journal again");
        /* a process that cannot confirm: 12 attempts, one line, then nothing */
        dcc_boot_retry_init(&boot_retry);dcc_boot_confirmed=0;dcc_boot_dirty=0;
        put_file(DCC_BOOT_JOURNAL,"J1 P 01 - 0423\n");
        fail_journal_open=1;journal_writes=0;go();break;
    case 41:
        if(fake_ms<400000u)break;
        check(boot_retry.tries==12&&boot_retry.state==DCC_BOOT_RETRY_GAVE_UP&&journal_writes==12&&counter("boot_confirm_tries")==12&&counter("boot_confirm_state")==3,"boot confirmation: 12 attempts, then it gives up (counted in the diagnosis file)");
        check(file_named("/dev/shmem/mst2-eu-rgi.log")&&find(file_named("/dev/shmem/mst2-eu-rgi.log")->data,file_named("/dev/shmem/mst2-eu-rgi.log")->size,"boot confirm gave up after 12 attempts (journal not written)")!=0,"boot confirmation: the line 'boot confirm gave up' is in the guard log");
        fail_journal_open=0;go();break;
    case 42:
        if(fake_ms<500000u)break;
        check(journal_writes==12&&boot_retry.tries==12,"boot confirmation: no further attempt, also not when the partition works again");
        finish();break;
    default: finish();
    }
}
#else
static void scenario(void){
    uint32_t t=fake_ms-phase_t0;
    (void)pcr_of;(void)factory_write;(void)pid_of;(void)au_before;(void)base_iso;(void)next_pub;(void)mark;(void)publish_stop;(void)put_file;(void)drop_file;
    (void)base_a;(void)base_b;(void)base_c;(void)base_sum;(void)base_kb;(void)base_gaps;(void)base_bytes;(void)need_before;(void)lostp_before;(void)wait_before;(void)lost_before;(void)raised_before;(void)ovf_before;(void)fit_before;(void)pes_before;(void)key_pub;(void)cc_errors;(void)pes_errors;
    switch(phase){
    case 0:
        check(counter("clock_ok")==0,"radio without a clock");
        publish(20000,1);go();break;
    case 1:
        if(t<20)break;
        check(custom_active&&counter("profile_u")==1,"no clock: profile U by itself, map ownership taken");
        check(has_event("no clock on this radio: profile U"),"event names the reason");
        check(counter("u_blocks_written")>=1&&iso_w[0].len==64*188,"profile U blocks written without pacing");
        go();break;
    case 2:
        if(t<2600)break;
        check(!custom_active&&counter("stop_no_frames_2s")==1,"without a clock the stale count still hands the map back");
        check(boot_retry.tries==0&&boot_retry.state==DCC_BOOT_RETRY_ACTIVE&&counter("boot_confirm_tries")==0,"no clock: the worker tries no confirmation of the boot (the HMI bundle is the way)");
        finish();break;
    default: finish();
    }
}
#endif

int delay(unsigned ms){
    fake_ms+=ms;
    scenario();
    return 0;
}

void test_main(void){
    int fd;
    out("video gate (host test with a fake file system, isoTX, clock and slot)\n");
    put_file("/dev/shmem/mst2-eu-carrier.off","1");   /* these scenarios are the own stream (profiles W/U); the carrier has gate_carrier_host */
    dcc_video_gate_init();
    check(guarded==1,"the guard lets the part start");
    dcc_video_slot_init(&fake_slot);
    phase_t0=fake_ms;
    fd=open("/dev/transport_server/spawn/isoTX",O_WRONLY);
    check(fd==FD_ISO&&worker_fn!=0,"first isoTX open starts the worker");
    if(!worker_fn)finish();
    worker_fn(0);
    finish();
}
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
