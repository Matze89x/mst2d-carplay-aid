/* Host test (freestanding) of the carrier inside the video part: src/video_gate.c itself is compiled in, with a fake file system, a fake isoTX that
 * records every byte, a fake clock and a fake shared slot. The "factory" writes a constant-rate transport stream into isoTX in the pieces it really
 * uses (4 + 184 bytes per video packet, 4 + 19 + 165 for the first packet of a picture, whole packets for PAT/PMT/PCR; some of them through writev),
 * the phone side publishes access units into the slot. The worker runs in the test thread; every delay() of the worker advances the fake clock and
 * calls the scenario. What reaches isoTX is compared packet by packet with what the factory wrote.
 *
 * Scenarios: pass-through while nothing runs, start at a factory picture, the phone's pictures unchanged and in order, a static map (nothing is
 * aborted), the phone stops (hold, return at a factory key frame), a second start, the RAM switch, a failing device, the kill switch. */
#include "../src/video_gate.c"
#ifdef DCC_FEED
/* AID2 build: the way through the factory encoder with a stand-in decoder and encoder hook; what is tested is when work is done and when not (feed_scenario) */
#define phase test_phase
static struct dcc_vefeed_stats fk_ve;static unsigned fk_decodes,fk_on;
int dcc_vefeed_install(uint32_t (*clock_ms)(void)){(void)clock_ms;return 0;}
void dcc_vefeed_enable(int on){fk_on=(unsigned)on;}
void dcc_vefeed_alive(uint32_t now){(void)now;}
void dcc_vefeed_test(int on){(void)on;}
void dcc_vefeed_options(int prescale,uint32_t limit){(void)prescale;(void)limit;}
void dcc_vefeed_share(struct dcc_decshare *b){(void)b;}
void dcc_vefeed_window(uint32_t kind){(void)kind;}
void dcc_vefeed_publish(const struct dcc_i420_source *s,uint32_t now){(void)s;(void)now;}
const struct dcc_vefeed_stats *dcc_vefeed_get_stats(void){return &fk_ve;}
/* beta.44, the measurement over time: stand-ins for the largest values of an interval and for the processor clocks of the radio */
static unsigned fk_peaks_taken,fk_cpu_asked;
uint32_t dcc_vefeed_take_gap_peak(void){++fk_peaks_taken;return 77u;}
uint32_t dcc_vefeed_take_delay_peak(void){++fk_peaks_taken;return 55u;}
void dcc_vefeed_ask_luma(void){}
uint32_t dcc_vefeed_take_luma(void){return 0u;}
uint32_t dcc_vefeed_peek_luma(void){return 0u;}
static uint32_t fake_ms_now(void);
/* the NavigationServer uses 30 % of one core, each of the two cores is idle half of the time; the decoder program does not run in this test */
static int fk_clock_id(int pid,int tid){++fk_cpu_asked;if(pid==0&&tid==0)return 100;if(pid==1&&(tid==1||tid==2))return 100+tid;return -1;}
static int fk_clock_time(int id,const uint64_t *set,uint64_t *old){(void)set;if(id<100||id>102)return -1;*old=(uint64_t)fake_ms_now()*(id==100?300000u:500000u);return 0;}
int dcc_dec_open(void){return 0;}
void dcc_dec_flush(void){}
void dcc_dec_close(void){}
void dcc_dec_set_neon(int on){(void)on;}
int dcc_dec_neon(void){return 0;}
void dcc_dec_abandon(void){}
int dcc_dec_guard(int on){(void)on;return 0;}
int dcc_dec_last_fault(void){return 0;}
int dcc_dec_decode_guarded(const uint8_t *au,size_t n,struct dcc_i420_source *o){(void)au;(void)n;(void)o;++fk_decodes;return 0;}
int ftruncate(int fd,off_t n){(void)fd;(void)n;return -1;}
int spawnle(int m,const char *p,const char *a,...){(void)m;(void)p;(void)a;return -1;}
char *getenv(const char *n){(void)n;return 0;}
int getprio(int p){(void)p;return 10;}
int setprio(int p,int v){(void)p;(void)v;return 0;}
int *__get_errno_ptr(void){static int e;return &e;}
#endif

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
#define FD_GOP 52
static int eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static const char *find(const char *hay,long n,const char *needle){
    long i,k,m=(long)strlen(needle);
    for(i=0;i+m<=n;i++){for(k=0;k<m;k++)if(hay[i+k]!=needle[k])break;if(k==m)return hay+i;}
    return 0;}

static int fk_open(const char *path,int flags,...){
    int f=-1,i;
    if(eq(path,"/dev/transport_server/spawn/isoTX"))return FD_ISO;
    if(eq(path,"/dev/shmem/mst2_eu_alt111"))return FD_SLOT;
    if(eq(path,"/dev/shmem/mst2_eu_alt111_gop"))return FD_GOP;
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

/* isoTX: every byte that reaches it is kept; a write can be made to fail once, or to take only a part */
#define DEVMAX (48u*1024u*1024u)
static uint8_t dev[DEVMAX],inb[DEVMAX];
static size_t dev_n,in_n;
static int fail_next_write;
static long take_max=-1;
static uint32_t fake_ms=10000;
static unsigned iso_calls,iso_biggest;
static ssize_t fk_write(int fd,const void *b,size_t n){
    if(fd==FD_ISO){
        size_t take=n;
        iso_calls++;if(n>iso_biggest)iso_biggest=(unsigned)n;
        if(fail_next_write){fail_next_write=0;return -1;}
        if(take_max>=0&&take>(size_t)take_max)take=(size_t)take_max;
        if(dev_n+take>DEVMAX)return -1;
        memcpy(dev+dev_n,b,take);dev_n+=take;
        return (ssize_t)take;
    }
    if(fd<0||fd>=16||!fds[fd].open)return -1;
    {struct ffile *f=&files[fds[fd].file];
     if(fds[fd].pos+(long)n>FDATA)return -1;
     memcpy(f->data+fds[fd].pos,b,n);fds[fd].pos+=(long)n;if(fds[fd].pos>f->size)f->size=fds[fd].pos;return (ssize_t)n;}
}
static ssize_t fk_writev(int fd,const struct iovec *v,int c){
    size_t t=0;int i;
    if(fd==FD_ISO){
        for(i=0;i<c;i++){ssize_t r=fk_write(fd,v[i].iov_base,v[i].iov_len);if(r<0)return t?(ssize_t)t:-1;t+=(size_t)r;if((size_t)r<v[i].iov_len)break;}
        return (ssize_t)t;
    }
    for(i=0;i<c;i++)t+=v[i].iov_len;return (ssize_t)t;
}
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
    if(fd==FD_GOP)return (off_t)sizeof(struct dcc_gop);
    if(fd<0||fd>=16)return -1;
    if(w==SEEK_END)fds[fd].pos=files[fds[fd].file].size+off;else fds[fd].pos=off;return fds[fd].pos;}
static struct dcc_video_slot fake_slot;
static struct dcc_gop fake_gop;       /* the history file of the phone side */
void *mmap(void *a,size_t l,int p,int f,int fd,off_t o){(void)a;(void)l;(void)p;(void)f;(void)o;return fd==FD_SLOT?(void *)&fake_slot:fd==FD_GOP?(void *)&fake_gop:MAP_FAILED;}
int fsync(int fd){(void)fd;return 0;}
int fstat(int fd,void *p){(void)fd;(void)p;return -1;}   /* no file times here: the boot breaker counts as before beta.43 */
int pthread_detach(pthread_t t){(void)t;return 0;}
static void *(*worker_fn)(void *);
int pthread_create(pthread_t *t,const void *attr,void *(*fn)(void *),void *arg){(void)attr;(void)arg;*t=1;worker_fn=fn;return 0;}
static int self_handle;
void *dlopen(const char *p,int f){(void)f;return p==NULL?(void *)&self_handle:NULL;}
void *dlsym(void *h,const char *s){
    if(h==(void *)&self_handle)return (void *)&self_handle;
#ifdef DCC_FEED
    if(h==RTLD_DEFAULT){
        if(eq(s,"ClockId"))return (void *)fk_clock_id;
        if(eq(s,"ClockTime"))return (void *)fk_clock_time;
    }
#endif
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
#ifdef DBG
static void dump_state(void);
#endif
static void check(int ok,const char *what){checks++;out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok){failures++;
#ifdef DBG
    dump_state();
#endif
}}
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
#define SYNC_FILE "/dev/shmem/mst2-eu-sync.req"

static uint64_t pts_clock=9000;
static uint32_t ka_count;           /* the keepalive counter of the phone side (what its receiver keeps and ORs into every publish) */
static void publish_stop(void){dcc_video_slot_publish(&fake_slot,NULL,0,0,DCC_VIDEO_FLAG_STOP|(ka_count<<DCC_VIDEO_KEEPALIVE_SHIFT));dcc_gop_reset(&fake_gop);}   /* like the receiver: the current counter goes with every publish */
static unsigned pid_of(const uint8_t *p){return ((unsigned)(p[1]&0x1fu)<<8)|p[2];}

/* ---- the factory: a constant-rate transport stream written in the factory's own pieces ---------------------------------------------------- */
#define VPID 0x11u
#define PMTPID 0x10u
#define PCRPID 0x1000u
#define MASK33 0x1ffffffffull
static uint32_t crc32_bits(const uint8_t *d,size_t n){uint32_t c=0xffffffffu;size_t i;int k;for(i=0;i<n;i++){c^=(uint32_t)d[i]<<24;for(k=0;k<8;k++)c=(c&0x80000000u)?(c<<1)^0x04c11db7u:(c<<1);}return c;}

static struct{
    unsigned n,vcc,pat_cc,pmt_cc,frame,left,nulls_left,wcount;
    uint64_t pts,pcr;
    int first,idr;
}fg={0,0,0,0,0,0,0,0,900000,800000,0,0};
static uint32_t gen_ms,gen_credit;
static uint32_t gen_rate=58u;       /* factory packets per 100 ms * 10 (58 = 580 packets a second); the long phases of a standing picture turn it down */
static unsigned packets_written;

static void hdr(uint8_t *p,unsigned pid,int pusi,unsigned afc,unsigned cc){
    memset(p,0xff,188);p[0]=0x47;p[1]=(uint8_t)((pusi?0x40:0)|((pid>>8)&0x1f));p[2]=(uint8_t)pid;p[3]=(uint8_t)((afc<<4)|(cc&15));}
static void put_crc(uint8_t *s,size_t n){uint32_t c=crc32_bits(s,n);s[n]=(uint8_t)(c>>24);s[n+1]=(uint8_t)(c>>16);s[n+2]=(uint8_t)(c>>8);s[n+3]=(uint8_t)c;}
static void make_pmt(uint8_t *p){
    static const uint8_t body[]={0x00,0x02,0xb0,0x21,0x00,0x01,0xc1,0x00,0x00,0xf0,0x00,0xf0,0x00,0x1b,0xe0,0x11,0xf0,0x0f,0x2a,0x07,0x7f,0xff,0x00,0x00,0x05,0xdd,0xdf,0x28,0x04,0x42,0x80,0x32,0x3f,0,0,0,0};
    hdr(p,PMTPID,1,1,fg.pmt_cc++);memcpy(p+4,body,sizeof(body));p[4+9]=0xf0;p[4+10]=0x00;p[4+9]=(uint8_t)(0xe0|((PCRPID>>8)&0x1f));p[4+10]=(uint8_t)PCRPID;
    put_crc(p+5,3u+0x21u-4u);}
static void make_pat(uint8_t *p){
    static const uint8_t body[]={0x00,0x00,0xb0,0x0d,0x00,0x01,0xc1,0x00,0x00,0x00,0x01,0xe0,0x10,0,0,0,0};
    hdr(p,0,1,1,fg.pat_cc++);memcpy(p+4,body,sizeof(body));put_crc(p+5,12);}
static void make_pcr(uint8_t *p){
    uint64_t b=fg.pcr&MASK33;hdr(p,PCRPID,0,2,0);p[4]=183;p[5]=0x10;
    p[6]=(uint8_t)(b>>25);p[7]=(uint8_t)(b>>17);p[8]=(uint8_t)(b>>9);p[9]=(uint8_t)(b>>1);p[10]=(uint8_t)(((b&1)<<7)|0x7e);p[11]=0;}
static void put_ts(uint8_t *q,unsigned prefix,uint64_t v){
    v&=MASK33;q[0]=(uint8_t)((prefix<<4)|(((v>>30)&7u)<<1)|1u);q[1]=(uint8_t)(v>>22);q[2]=(uint8_t)((((v>>15)&0x7fu)<<1)|1u);q[3]=(uint8_t)(v>>7);q[4]=(uint8_t)(((v&0x7fu)<<1)|1u);}

static void factory_packet(uint8_t *p){
    unsigned phase=fg.n%40u;fg.first=0;fg.pcr+=155;++fg.n;
    if(phase==0){make_pat(p);return;}
    if(phase==1){make_pmt(p);return;}
    if(phase==2||phase==21){make_pcr(p);return;}
    if(fg.left==0&&fg.nulls_left==0){fg.idr=(fg.frame%5u)==0;fg.left=fg.idr?19u:7u;fg.nulls_left=9;fg.first=1;}
    if(fg.left){
        uint8_t *q;unsigned i;
        hdr(p,VPID,fg.first,1,fg.vcc++);q=p+4;
        for(i=0;i<184;i++)q[i]=(uint8_t)(0x80u|((i*5u+fg.n)&0x7fu));
        if(fg.first){
            static const uint8_t idr[]={0,0,0,1,0x09,0xf0,0,0,0,1,0x67,0x42,0x80,0x32,0xaa,0,0,0,1,0x68,0xce,0x3c,0x80,0,0,0,1,0x65};
            static const uint8_t pn[]={0,0,0,1,0x09,0xf0,0,0,0,1,0x41};
            q[0]=0;q[1]=0;q[2]=1;q[3]=0xe0;q[4]=0x12;q[5]=0x34;q[6]=0x80;q[7]=0xc0;q[8]=10;put_ts(q+9,3,fg.pts);put_ts(q+14,1,fg.pts-2);
            if(fg.idr)memcpy(q+19,idr,sizeof(idr));else memcpy(q+19,pn,sizeof(pn));
            fg.pts+=3600;++fg.frame;
        }
        --fg.left;return;
    }
    hdr(p,0x1fff,0,1,0);--fg.nulls_left;
}

/* one packet into isoTX through the hooked write / writev, in the pieces the factory uses; returns the result of the last call */
static void finish(void);
static ssize_t factory_send(void){
    uint8_t p[188];ssize_t r=0;
    unsigned pid;
    if(in_n+188u>DEVMAX){check(0,"the test's own buffers are big enough for the whole run");finish();}
    factory_packet(p);
    memcpy(inb+in_n,p,188);in_n+=188;++packets_written;
    pid=pid_of(p);
    if(pid==0||pid==PMTPID||pid==PCRPID)return write(FD_ISO,p,188);
    if((packets_written%3u)==0){   /* some of the writes come as writev */
        struct iovec v[2];
        v[0].iov_base=p;v[0].iov_len=4;v[1].iov_base=p+4;v[1].iov_len=184;
        return writev(FD_ISO,v,2);
    }
    r=write(FD_ISO,p,4);
    if(r<0)return r;
    if(fg.first){r=write(FD_ISO,p+4,19);if(r<0)return r;return write(FD_ISO,p+23,165);}
    return write(FD_ISO,p+4,184);
}
static int factory_failed;
static void factory_run(void){
    uint32_t dt=fake_ms-gen_ms;gen_ms=fake_ms;gen_credit+=dt*gen_rate;
    while(gen_credit>=100u){gen_credit-=100u;if(factory_send()<0)factory_failed++;}
}

/* ---- the phone: access units with a number, so that every one can be found again in the stream -------------------------------------------- */
#define AUS 4096
static unsigned au_size[AUS],au_key[AUS],au_n;
static uint8_t au_buf[DCC_VIDEO_SLOT_CAPACITY];
static void fill_au(uint8_t *au,size_t n,int key,unsigned seq){
    size_t i;
    au[0]=0;au[1]=0;au[2]=0;au[3]=1;
    if(key){static const uint8_t k[]={0x67,0x64,0x00,0x1f,0xac,0xb6,0x05,0xa1,0xed,0x80,0x88,0x00,0x00,0x03,0x00,0x08,0x00,0x00,0x03,0x00,0xf0,0x78,0xc1,0x97,0,0,0,1,0x68,0xce,0x3c,0x80,0,0,0,1,0x65};   /* a real SPS: High, level 3.1, 720 x 480 */memcpy(au+4,k,sizeof(k));i=4+sizeof(k);}else{au[4]=0x41;i=5;}
    for(;i<n;i++)au[i]=(uint8_t)(0x80u|((i*7u+seq*13u)&0x7fu));
}
static int gop_on=0;            /* the phone side keeps a history (0 = the file is there but nobody writes it: the old way) */
static unsigned au_first;       /* the number of the first unit that is expected to reach the stream (the newest key frame) */
static void phone_publish(size_t n,int key){
    if(au_n<AUS){au_size[au_n]=(unsigned)n;au_key[au_n]=(unsigned)key;}
    fill_au(au_buf,n,key,au_n);
    pts_clock+=3600;
    dcc_video_slot_publish(&fake_slot,au_buf,n,pts_clock,DCC_VIDEO_FLAG_ACTIVE|(key?DCC_VIDEO_FLAG_IDR:0u)|(ka_count<<DCC_VIDEO_KEEPALIVE_SHIFT));
    if(gop_on)(void)dcc_gop_append(&fake_gop,au_buf,n,pts_clock,DCC_VIDEO_FLAG_ACTIVE|(key?DCC_VIDEO_FLAG_IDR:0u),fake_slot.sequence);   /* the tap of the phone side */
    if(key)au_first=au_n;
    au_n++;
}

/* ---- the check of the stream that reached isoTX ------------------------------------------------------------------------------------------- */
struct rep{unsigned packets,same,swapped,nulled,pmt_patched,bad_other,bad_pmt,cc_errors,ours_starts;int length_ok;};
static size_t ep_in,ep_dev;static uint32_t ep_extra;     /* the epoch: both streams are compared from here */
static int is_ours(const uint8_t *p){unsigned off=(p[3]&0x20)?5u+p[4]:4u;return pid_of(p)==VPID&&(p[1]&0x40)&&off+19u<=188u&&p[off]==0&&p[off+1]==0&&p[off+2]==1&&p[off+4]==0&&p[off+5]==0&&p[off+6]==0x80;}
static void stream_report(struct rep *r){
    size_t i,j,n,m,extra=car.stats.extra_made-ep_extra;int have_cc=0;unsigned last_cc=0;
    memset(r,0,sizeof(*r));
    /* AID2 build: the carrier adds packets of the video PID while its ring is behind; it counts every one, and nothing else may be longer */
    r->length_ok=(dev_n-ep_dev)==(in_n-ep_in)+extra*188u&&((dev_n-ep_dev)%188u)==0;
    n=(in_n-ep_in)/188u;m=(dev_n-ep_dev)/188u;
    r->packets=(unsigned)n;
    for(i=j=0;i<n&&j<m;j++){
        const uint8_t *a=inb+ep_in+i*188u,*b=dev+ep_dev+j*188u;unsigned pa=pid_of(a),pb=pid_of(b);
        int added=pb==VPID&&pa!=VPID&&pa!=0x1fff&&extra>0;   /* a factory packet of another PID keeps its place behind the added ones */
        if(added)extra--;else i++;
        if(added)r->swapped++;
        else if(memcmp(a,b,188)==0)r->same++;
        else if(pa==PMTPID){
            const uint8_t *sec=b+5;unsigned total=3u+((((unsigned)sec[1]&15u)<<8)|sec[2]),k,diff=0;
            if(pb!=PMTPID||crc32_bits(sec,total)!=0)r->bad_pmt++;else r->pmt_patched++;
            for(k=5;k<188;k++)if(a[k]!=b[k]&&!(k==10||(k>=33&&k<=35)||(k>=5+total-4&&k<5+total)))diff++;
            if(diff)r->bad_pmt++;
        }else if(pa==VPID||pa==0x1fff){
            if(pb==VPID&&is_ours(b))r->ours_starts++;
            if(pb==VPID)r->swapped++;else if(pb==0x1fff&&pa==VPID)r->nulled++;else r->bad_other++;
        }else r->bad_other++;
        if(pb==VPID&&((b[3]>>4)&1u)){unsigned cc=b[3]&15u;if(have_cc&&cc!=((last_cc+1u)&15u))r->cc_errors++;last_cc=cc;have_cc=1;}
    }
}
/* the units of the ring that reached isoTX since packet index `from`: how many equal the published units number `first`, `first+1`, ... */
static unsigned units_equal(size_t from_pk,unsigned first,unsigned *mismatch){
    static uint8_t unit[DCC_VIDEO_SLOT_CAPACITY],want[DCC_VIDEO_SLOT_CAPACITY];
    size_t i,total=dev_n/188u,un=0;int in_unit=0;unsigned idx=first,equal=0;
    *mismatch=0;
    for(i=from_pk;i<=total;i++){
        const uint8_t *p=dev+i*188u;int end=(i==total);
        int pusi=!end&&pid_of(p)==VPID&&(p[1]&0x40);
        if((end||pusi)&&in_unit){
            if(idx<au_n&&idx<AUS&&un==au_size[idx]){fill_au(want,un,(int)au_key[idx],idx);if(memcmp(unit,want,un)==0)equal++;else(*mismatch)++;}else(*mismatch)++;
            idx++;in_unit=0;un=0;
        }
        if(end||pid_of(p)!=VPID)continue;
        {unsigned off=(p[3]&0x20)?5u+p[4]:4u;
         if(pusi&&is_ours(p)){in_unit=1;un=0;memcpy(unit,p+off+19,188-off-19);un=188-off-19;}
         else if(!pusi&&in_unit){memcpy(unit+un,p+off,188-off);un+=188-off;}}
    }
    return equal;
}
#ifdef TESTPIC
/* how many units on the stream are exactly the test picture's units 0, 1, 2, ... */
static unsigned testpic_equal(unsigned *mismatch){
    static uint8_t unit[DCC_VIDEO_SLOT_CAPACITY],want[DCC_TESTPIC_MAX];
    size_t i,total=dev_n/188u,un=0;int in_unit=0,key=0;unsigned idx=0,equal=0;
    *mismatch=0;
    for(i=0;i<total;i++){
        const uint8_t *p=dev+i*188u;unsigned off;
        int pusi=pid_of(p)==VPID&&(p[1]&0x40);
        if(pusi&&in_unit){
            size_t n=dcc_testpic_unit(want,sizeof(want),idx,&key);
            if(un==n&&memcmp(unit,want,n)==0)equal++;else(*mismatch)++;
            idx++;in_unit=0;un=0;
        }
        if(pid_of(p)!=VPID)continue;
        off=(p[3]&0x20)?5u+p[4]:4u;
        if(pusi&&is_ours(p)){in_unit=1;un=188-off-19;memcpy(unit,p+off+19,un);}
        else if(!pusi&&in_unit){memcpy(unit+un,p+off,188-off);un+=188-off;}
    }
    return equal;
}
#endif
#ifdef DBG
static void dump_state(void){
    const struct ffile *f;long i,start=0;
    car_state_flush(fake_ms);
    f=file_named(CAR_STATE_FILE);if(!f)return;
    out("    [state] t=");out_num(fake_ms);out(" have_idr=");out_num((unsigned long)have_idr);out(" want_key=");out_num(car.want_key);out(" session=");out_num((unsigned long)session_open);out("\n");
    for(i=0;i<=f->size;i++){
        if(i==f->size||f->data[i]=='\n'){
            long n=i-start;const char *l=f->data+start;
            if(n>4&&((l[0]=='g'&&l[1]=='o'&&l[2]=='p')||(l[0]=='s'&&l[1]=='y'&&l[2]=='n')||(l[0]=='h'&&l[1]=='e'&&l[2]=='a'))){out("    ");sys3(SYS_write,1,(long)l,n);out("\n");}
            start=i+1;
        }
    }
}
#endif
static long cstate(const char *key){
    const struct ffile *f;char pat[64];size_t n=0,i=0;const char *p;long v=0;
    car_state_flush(fake_ms);
    f=file_named(CAR_STATE_FILE);if(!f)return -1;
    pat[n++]='\n';while(key[i])pat[n++]=key[i++];pat[n++]='=';pat[n]=0;
    p=find(f->data,f->size,pat);if(!p)return -1;
    p+=n;while(*p>='0'&&*p<='9'){v=v*10+(*p-'0');p++;}return v;}

static int phase,entered,sub;
#ifndef NO_CLOCK
static int saw_sat;
static long edges_base;
static uint32_t need_base,keys_base,fills_base,losses_base,rearm_base,fail_base,opens_base,sync_base;
static size_t lost_from_pk;static unsigned lost_first;
static uint32_t idle_base,alive_base,kabits_base,leaves_base,sess_base,stop_base,ka_next,ka_period,ov_seen,ov_flo;
static unsigned ov_steps,ov_zero;static int ov_on;
#endif
static uint32_t phase_t0;
static size_t mark_dev;
static uint32_t next_pub;
/* From phase 12 on the phone's own timer goes on across a phase change (next_pub counts from the start of the phase). */
#ifdef DCC_FEED
#define GO_CARRIES 0
#else
#define GO_CARRIES 12
#endif
static void go(void){if(phase>=GO_CARRIES){uint32_t el=fake_ms-phase_t0;next_pub=next_pub>el?next_pub-el:0u;}phase++;phase_t0=fake_ms;entered=0;sub=0;
#ifdef DBG
    out("  -- phase ");out_num((unsigned long)phase);out(" at ");out_num(fake_ms);out("\n");
#endif
}
static void finish(void){
    out("checks: ");out_num((unsigned long)checks);out(failures?"  === FAILED\n":"  === ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}

#ifndef NO_CLOCK
/* a published picture every 40 ms while `running` */
static int running;
static uint32_t need_seen,need_answer_at;
static unsigned keys_answered;
/* the phone side answers a request for a key frame (the reader raised need_events) with a key frame about 60 ms later */
static void phone_tick(uint32_t t){
    if(fake_slot.need_events!=need_seen){need_seen=fake_slot.need_events;need_answer_at=fake_ms+60u;}
    if(need_answer_at&&(int32_t)(fake_ms-need_answer_at)>=0){need_answer_at=0;if(running){phone_publish(6000,1);++keys_answered;}}
    else if(running&&t>=next_pub){phone_publish(1500u+(au_n%7u)*200u,0);next_pub=t+40u;}
}

#ifdef DCC_FEED
#define REPLUGS 24u
static uint32_t fake_ms_now(void){return fake_ms;}
/* beta.44: the lines of the measurement over time. A line of a kind, counted from 0 (NULL = there is none), and a number in it (ok = 0: "-" or missing). */
static const char *measure_line(const char *kind,unsigned nth){
    const struct ffile *f=file_named(DCC_MEASURE_FILE);const char *p,*end;
    if(!f)return 0;
    p=f->data;end=f->data+f->size;
    while(p<end){
        const char *e=p,*k;unsigned i;
        while(e<end&&*e!='\n')e++;
        k=p;while(k<e&&*k!=' ')k++;
        if(k<e){k++;for(i=0;kind[i]&&k+i<e&&k[i]==kind[i];i++){}if(!kind[i]&&k+i<e&&k[i]==' '){if(!nth)return p;nth--;}}
        p=e+1;
    }
    return 0;
}
static uint32_t measure_num(const char *line,const char *key,int *ok){
    const char *p=line;uint32_t v=0;unsigned i;
    *ok=0;
    if(!line)return 0;
    for(;*p!='\n';p++){
        if(p!=line&&p[-1]!=' ')continue;
        for(i=0;key[i]&&p[i]==key[i];i++){}
        if(key[i]||p[i]!='=')continue;
        p+=i+1;
        if(*p<'0'||*p>'9')return 0;
        while(*p>='0'&&*p<='9')v=v*10u+(uint32_t)(*p++-'0');
        *ok=1;return v;
    }
    return 0;
}
static int near(uint32_t a,uint32_t b,uint32_t by){return a>b?a-b<=by:b-a<=by;}
static void measure_checks(void){
#ifdef MEASURE_OFF
    check(!file_named(DCC_MEASURE_FILE)&&fk_cpu_asked==0&&fk_peaks_taken==0,"measurement without the debug file: no file, no processor clock read, no largest value taken");
#else
    const char *c=measure_line("cpu",0),*p=measure_line("pictures",0),*d=measure_line("delay",0);
    int o1,o2,o3,o4;uint32_t tc,tp,td,ms,nav,idle,n,sum;
    check(c&&p&&d,"measurement: a cpu line, a pictures line and a delay line were written");
    tc=measure_num(c,"t",&o1);tp=measure_num(p,"t",&o2);td=measure_num(d,"t",&o3);
    check(o1&&o2&&o3&&near(tp-tc,40000u,300u)&&near(td-tp,40000u,300u),"measurement: the three kinds are taken 40 s apart, never together");
    ms=measure_num(c,"ms",&o1);nav=measure_num(c,"nav",&o2);idle=measure_num(c,"idle",&o3);(void)measure_num(c,"dec",&o4);
    check(o1&&near(ms,120000u,300u),"measurement: a cpu line covers two minutes");
    check(o2&&o3&&near(nav,ms*3u/10u,3u)&&near(idle,ms,3u),"measurement: processor time of the NavigationServer (30 %) and idle time of both cores (2 x 50 %) of exactly that time");
    check(!o4,"measurement: the decoder program does not run here: its value is \"-\", not a number");
    (void)measure_num(c,"why",&o4);check(!o4,"measurement: every clock asked for was read: the cpu line carries no reason (a decoder that does not run is none)");
    ms=measure_num(p,"ms",&o1);n=measure_num(p,"in",&o2);sum=measure_num(p,"gap_max",&o3);
    check(o1&&near(ms,120000u,300u)&&o2&&n>0u&&n<=ms/20u&&o3&&sum==77u,"measurement: the pictures line counts the units of the phone in its two minutes and carries the largest gap");
    n=measure_num(d,"n",&o1);sum=measure_num(d,"sum",&o2);ms=measure_num(d,"max",&o3);
    check(o1&&o2&&o3&&n>0u&&sum==30u*n&&ms==55u,"measurement: the delay line carries count, sum and largest value of its two minutes");
    {const char *c2=measure_line("cpu",1);uint32_t t2=measure_num(c2,"t",&o1);check(!c2||(o1&&near(t2-tc,120000u,300u)),"measurement: the next cpu line comes two minutes later");}
#endif
}
static void feed_scenario(uint32_t t){
    static unsigned was,need,cyc,conn_want,replug_bad;static uint32_t gap;static int visible=1;static size_t from;
    if(visible)fk_ve.calls++;      /* the cluster shows the map: the factory encoder is called */
    fk_ve.delay_count+=1u;fk_ve.delay_sum+=30u;      /* beta.44: every picture 30 ms late (stand-in) */
#if defined(MEASURE_MARK)
    if(phase==0)put_file("/sdc1/mst2-eu-debug","");      /* the real rule of the debug switch, with the marker file on the card */
#endif
    switch(phase){
    case 0:phone_publish(6000,1);running=1;next_pub=40;go();break;
    case 1:if(t<9000)break;      /* two tries of the decoder program (none here), then the decoder inside */
        check(fk_decodes>20&&fk_on&&!car_mode&&rest_now==0,"through the factory encoder: the phone's pictures are decoded");
        put_file(CLUSTER_FILE,"off\n");go();break;
    case 2:if(t<800)break;
        was=fk_decodes;need=fake_slot.need_events;check(rest_now==1&&!fk_on,"cluster switched off: rest within a second");go();break;
    case 3:if(t<6000)break;
        check(fk_decodes==was&&fake_slot.need_events==need,"off: the phone goes on sending for 6 s, nothing is decoded, no key frame is asked for");
        drop_file(CLUSTER_FILE);go();break;
    case 4:if(t<2500)break;
        check(rest_now==0&&fake_slot.need_events>need&&fk_decodes>was+20&&fk_on,"on again: a key frame is asked for and the pictures are decoded");
        visible=0;go();break;
    case 5:if(t<6000)break;
        was=fk_decodes;check(rest_now==2,"the cluster shows something else (the encoder is not called): rest");go();break;
    case 6:if(t<4000)break;
        check(fk_decodes==was,"nothing is decoded meanwhile");visible=1;go();break;
    case 7:if(t<2500)break;
        check(rest_now==0&&fk_decodes>was+20,"the map is on show again: the pictures are decoded");
        put_file(DIRECT_FILE,"1");go();break;
    case 8:if(t<5000)break;
        was=fk_decodes;check(car_mode&&car.state==DCC_CAR_TAKEOVER,"direct way: the carrier has the picture");go();break;
    case 9:if(t<1000)break;
        check(fk_decodes==was,"direct way: nothing is decoded");put_file(CLUSTER_FILE,"off\n");go();break;
    case 10:if(t<2000)break;
        check(rest_now==1&&!car_mode,"direct way, switched off: the carrier gives the map back");from=dev_n;need=fake_slot.need_events;go();break;
    case 11:if(t<14000)break;
        check(car.state==DCC_CAR_PASS&&dev_n>from&&fake_slot.need_events==need,"the factory map is back");
        put_file(CLUSTER_FILE,"on\n");go();break;
    case 12:if(t<4000)break;
        check(rest_now==0&&car_mode&&car.state==DCC_CAR_TAKEOVER,"on again: the picture is back on the direct way");
        check(st_direct_misfit==0&&direct_sps_w==720u&&direct_sps_h==480u,"cluster not known yet: the size of the stream is kept, the direct way stays");
        was=fk_decodes;fk_ve.window_kind=2;go();break;      /* beta.38: the encoder hook recognises the 10.25 inch cluster, the stream is 720 x 480 */
    case 13:if(t<9000)break;
        check(!car_mode&&fk_on&&fk_decodes>was+20&&st_direct_misfit==1&&direct_misfit==1,"direct way, stream of another size than the window: the decoder takes this connection");
        running=0;go();break;
    case 14:if(t<7000)break;      /* the phone is away for more than DCC_PHASE_GAP_MS: the next picture is a new connection */
        fk_ve.window_kind=0;phone_publish(6000,1);running=1;next_pub=40;go();break;
    case 15:if(t<6000)break;
        check(direct_misfit==0&&st_direct_misfit==1&&car_mode&&car.state==DCC_CAR_TAKEOVER,"a new connection is tried on the direct way again");
        put_file(DIRECT_FILE,"0");go();break;
    case 16:if(t<9000)break;
        check(!car_mode&&fk_on,"through the decoder again");
        cyc=0;conn_want=feed_conn_seen;go();break;
    /* beta.41, endurance: the phone is unplugged and plugged in again REPLUGS times, with pauses from 0.3 s (too fast) to 8 s, every fourth
     * time it is pulled again 0.3 s after plugging in, every third time the phone says "stop" first. After every cycle the picture has to run
     * again, and a connection is counted exactly when the pause was DCC_PHASE_GAP_MS or longer. */
    case 17:{static const uint32_t gaps[5]={300u,1200u,2500u,5500u,8000u};
        gap=gaps[cyc%5u];running=0;if(cyc%3u==2u)publish_stop();was=fk_decodes;go();break;}
    case 18:if(t<gap)break;
        if(fk_decodes>was+3u)++replug_bad;      /* nothing is decoded while the phone is away */
        if(gap>=DCC_PHASE_GAP_MS)++conn_want;
        was=fk_decodes;phone_publish(6000,1);running=1;next_pub=40;go();break;
    case 19:if(t<(cyc%4u==3u?300u:3000u))break;
        if(cyc%4u!=3u&&!(fk_decodes>was+20u&&fk_on&&!car_mode&&rest_now==0&&!feed_dead&&feed_conn_seen==conn_want)){
            ++replug_bad;out("  replug cycle ");out_num((unsigned long)cyc);out(": the picture did not come back as expected\n");
        }
        if(++cyc<REPLUGS){test_phase=16;go();break;}
        go();break;
    case 20:if(t<4000)break;
        check(replug_bad==0,"endurance: 24 times unplugged and plugged in again (0.3 s to 8 s away, also pulled 0.3 s after plugging in): the picture came back every time");
        check(feed_conn_seen==conn_want&&conn_want>=9u,"endurance: a connection was counted exactly for every pause of 5 s or longer");
        check(fk_on&&!car_mode&&rest_now==0&&!feed_dead&&!custom_active&&!session_open,"endurance: afterwards the part is in the same state as at the first connection");
        measure_checks();
        finish();break;
    default:finish();
    }
}
#endif
static void scenario(void){
    uint32_t t=fake_ms-phase_t0;
    struct rep r;unsigned mism=0;
    factory_run();
    phone_tick(t);
#ifdef DCC_FEED
    (void)r;(void)mism;(void)units_equal;(void)stream_report;(void)publish_stop;(void)has_event;feed_scenario(t);return;
#endif
    switch(phase){
    case 0:   /* nothing is published: the factory stream passes untouched, the carrier only looks */
        if(t<400)break;
        stream_report(&r);
        check(counter("carrier_enabled")==1&&car.enabled==1,"carrier mode is on by default (clock present, no switch file)");
        check(dev_n==in_n&&memcmp(dev,inb,in_n)==0,"no phone video: every factory byte reaches isoTX unchanged, in the same pieces");
        check(car.vpid_known&&car.video_pid==VPID&&car.pcr_pid==PCRPID&&car.stats.pat_seen>2&&car.stats.pmt_seen>2,"the carrier read PAT and PMT (video PID 0x11, PCR PID 0x1000)");
        check(!car.engaged&&car.state==DCC_CAR_PASS&&car.synced&&car.stats.sync_losses==0,"not engaged, in sync");
        check(cstate("write_calls")>0&&cstate("writev_calls")>0,"the state file counts write and writev calls");
        check(!custom_active&&counter("map_ownership_now")==0,"no own stream");
#ifdef TESTPIC
        put_file("/dev/shmem/mst2-eu-testbild","1");
#endif
        phone_publish(6000,1);running=1;next_pub=40;go();break;
    case 1:   /* key frame + pictures: the carrier starts on a factory picture */
#ifdef TESTPIC
        if(t<6000)break;
        stream_report(&r);
        check(counter("sessions")==1&&car.state==DCC_CAR_TAKEOVER&&car.stats.takeovers==1,"test picture: TAKEOVER reached and held");
        check(r.length_ok&&r.bad_other==0&&r.bad_pmt==0&&r.cc_errors==0,"test picture: stream sane");
        check(car.stats.sps_width==800&&car.stats.sps_height==480&&car.stats.sps_num_ref==1,"test picture: the carrier sees 800x480, one reference picture");
        {unsigned eq=testpic_equal(&mism);check(eq>=20&&mism==0,"test picture: the units on the stream are the test units, none of the phone's");}
        finish();
#endif
        if(t<900)break;
        stream_report(&r);
        check(car_mode&&counter("sessions")==1&&cstate("sessions")==1&&has_event("map stream session: carrier"),"a carrier session started with the first key frame (not the own stream)");
        check(car.state==DCC_CAR_TAKEOVER&&car.stats.takeovers==1&&car.engaged,"TAKEOVER reached");
        check(has_event("carrier: ARMED to TAKEOVER")||has_event("carrier: PASS to TAKEOVER"),"event: state change to TAKEOVER");
        check(!custom_active&&counter("map_ownership_now")==0&&counter("blocks_written_total")==0,"the own stream was not built: no blocks, no ownership");
        check(r.length_ok&&r.bad_other==0&&r.bad_pmt==0,"what reached isoTX: same length as the factory wrote, PAT/PCR and other PIDs identical, PMT identical or patched with a valid CRC");
        check(r.cc_errors==0&&car.stats.cc_errors_out==0,"counters of the video PID gapless over the start");
        check(r.swapped>30&&r.pmt_patched>=1&&r.ours_starts>=5,"video and null packets exchanged, PMT patched, pictures of the phone on the stream");
        {unsigned eq=units_equal(0,au_first,&mism);check(eq>=5&&mism==0,"the phone's pictures reach isoTX unchanged and in order");}
        check(iso_biggest<=512u*188u,"no write above 512 packets");
        go();break;
    case 2:   /* a static map: nothing published for 12 s, nothing is given up */
        if(!entered){entered=1;running=0;}
        if(t<12000)break;
        check(car.state==DCC_CAR_TAKEOVER&&counter("stop_no_frames_2s")==0&&car_mode&&counter("sessions")==1,"a static map for 12 s: TAKEOVER stays, no stop, no new session");
        stream_report(&r);
        check(r.length_ok&&r.bad_other==0&&r.bad_pmt==0&&r.cc_errors==0,"the stream stays sane while the picture stands (null packets run)");
        mark_dev=dev_n;phone_publish(3000,0);phone_publish(2500,0);go();break;
    case 3:   /* the phone stops: finish the picture, hold, return at a factory key frame */
        if(!entered){entered=1;publish_stop();}
        if(t<300)break;
        check(!car_mode&&counter("stop_phone_stopped")==1&&has_event("the phone stopped the video"),"the phone stopped the video: session ended (counter, event)");
        check(car.state==DCC_CAR_HOLD_PHONE&&car.last_reason==DCC_CAR_R_STOP,"TAKEOVER left on a picture boundary: HOLD_PHONE, reason STOP");
        check(has_event("carrier: TAKEOVER to HOLD_PHONE, reason: source stopped"),"event names the states and the reason");
        go();break;
    case 4:
        if(t<11500)break;   /* beta.26: HOLD_PHONE 8 s, then RETURN_HOLD: a factory key frame counts after 1.5 s of it */
        check(car.state==DCC_CAR_PASS&&car.stats.returns==1,"after 8 s of HOLD_PHONE and 1.5 s of RETURN_HOLD: back to PASS at a factory key frame");
        stream_report(&r);
        check(r.length_ok&&r.bad_other==0&&r.bad_pmt==0&&r.cc_errors==0,"everything but video/null identical, counters gapless over hold and return");
        {unsigned i,ok=1;for(i=(unsigned)((dev_n-ep_dev)/188u)-60u;i<(unsigned)((dev_n-ep_dev)/188u);i++){const uint8_t *a=inb+ep_in+(size_t)i*188u,*b=dev+ep_dev+(size_t)i*188u;if(memcmp(a,b,188)!=0&&!(pid_of(a)==VPID&&pid_of(b)==VPID&&memcmp(a,b,3)==0&&memcmp(a+4,b+4,184)==0))ok=0;}
         check(ok,"after the return the factory's packets are untouched (counter nibble only)");}
        phone_publish(6000,1);running=1;next_pub=40;go();break;
    case 5:   /* the next key frame: a second session and a second TAKEOVER */
        if(t<1200)break;
        check(car_mode&&counter("sessions")==2&&car.state==DCC_CAR_TAKEOVER&&car.stats.takeovers==2,"the next key frame starts a second session and TAKEOVER");
        stream_report(&r);
        check(r.length_ok&&r.bad_other==0&&r.bad_pmt==0&&r.cc_errors==0,"stream sane after the second start");
        {unsigned eq=units_equal((mark_dev-ep_dev)/188u,au_first,&mism);check(eq>=5&&mism==0,"the second session's pictures arrive unchanged");}
        go();break;
    case 6:   /* the RAM switch while a picture runs */
        if(!entered){entered=1;running=0;put_file("/dev/shmem/mst2-eu-carrier.off","1");}   /* the phone is quiet from here: with the switch off a new key frame would start the own stream */
        if(t<1500)break;
        check(car.enabled==0&&!car_mode&&counter("stop_carrier_off")==1&&has_event("carrier mode off"),"switch file: carrier off, session ended (counter, event)");
        check(!car.engaged&&car.state==DCC_CAR_PASS,"released: observing only, PASS");
        stream_report(&r);
        check(r.length_ok&&r.bad_other==0&&r.cc_errors<=1,"the stream is still complete; at most one counter discontinuity where the carrier let go");
        go();break;
    case 7:   /* a factory byte stream with the carrier off passes untouched; then the switch is removed */
        if(!entered){entered=1;mark_dev=dev_n;drop_file("/dev/shmem/mst2-eu-carrier.off");}
        if(t<1500)break;
        check(car.enabled==1&&counter("carrier_enabled")==1,"switch file removed: carrier on again");
        check(car.synced&&car.stats.sync_losses<=1,"position in the stream found again (hunt) after it was off");
        phone_publish(6000,1);running=1;next_pub=40;go();break;
    case 8:   /* start again (after the 5 s block of the release and a fresh key frame), then the device fails once */
        if(t<9000)break;
        check(car_mode&&car.state==DCC_CAR_TAKEOVER&&car.stats.takeovers==3,"third TAKEOVER after the carrier was switched on again");
        fail_next_write=1;factory_failed=0;
        go();break;
    case 9:
        if(t<300)break;
        check(factory_failed>=1&&car.stats.sink_errors>=1&&car.stats.leave_reason[DCC_CAR_R_WRITE]>=1&&car.stats.hard_exits>=1,"the device failed: -1 to the factory, PASS, counted");
        ep_in=in_n;ep_dev=dev_n;ep_extra=car.stats.extra_made;   /* a write was lost: compare again from here */
        go();break;
    case 10:
        if(t<2500)break;
        stream_report(&r);
        check(r.length_ok&&r.bad_other==0&&r.cc_errors==0,"after the failure the stream is sane: the factory packets carry the joined counters (beta.26: no block time, the next key frame may start the picture again)");
        go();break;
    case 11:
        if(t<6000)break;
        check(car.state==DCC_CAR_TAKEOVER||car.stats.takeovers>=4,"after the error the picture comes back (key frame requested again)");
        {unsigned eq=0,k;for(k=0;k<1;k++)eq+=1;(void)eq;}
        check(counter("key_requests_raised")>=1,"a key frame was requested after the errors");
        stream_report(&r);
        check(r.bad_other==0&&r.bad_pmt==0&&r.cc_errors==0,"stream sane");
        go();break;
    case 12:   /* the output health file: "ok" while a picture runs; the sync request of the HMI: the first number is a request */
        if(!entered){
            const struct ffile *hf=file_named(DCC_HEALTH_FILE);
            next_pub=0;running=1;   /* the phone's pictures run on from here (the 40 ms timer) */
            entered=1;sync_base=fake_slot.need_events;opens_base=cstate("sync_req_acted");
            check(hf&&hf->size==16&&hf->data[0]=='o'&&hf->data[1]=='k'&&hf->data[15]=='\n',"output health: the gate wrote 16 bytes, starting with ok (while a picture runs)");
            check(car.state==DCC_CAR_TAKEOVER&&cstate("health_sat_now")==0&&cstate("health_writes")>=1,"the carrier carries and is not saturated; the writes are counted");
            put_file(SYNC_FILE,"1\n");
        }
        if(t<300)break;
        check(fake_slot.need_events==sync_base+1u&&(fake_slot.need_reasons&DCC_VIDEO_NEED_SYNC),"sync request: the first number read is a request, one key frame request with its own reason (16)");
        check(cstate("sync_req_seen")==1&&cstate("sync_req_value")==1&&cstate("sync_req_acted")==opens_base+1u&&cstate("sync_req_sent")==1,"sync counters: seen 1, value 1, acted, sent");
        check(!need_open&&counter("stop_no_key_frame")==0,"a sync request is not a loss: it opens no wait for a key frame");
        put_file(SYNC_FILE,"1\n");go();break;
    case 13:   /* the same number again, then a changed one */
        if(t<400)break;
        check(fake_slot.need_events==sync_base+1u&&cstate("sync_req_seen")==1,"the same number again: no request");
        put_file(SYNC_FILE,"2\n");go();break;
    case 14:   /* a changed number is a request; a third one right behind it waits for the minimum distance of 500 ms */
        if(sub==0){if(t>=250){put_file(SYNC_FILE,"3\n");sub=1;}break;}
        if(sub==1){
            if(t<340)break;
            check(fake_slot.need_events==sync_base+2u&&cstate("sync_req_seen")==3u,"the changed number is a request (and the third has been noticed)");
            check(cstate("sync_req_held")>=1u,"the next one comes less than 500 ms after the last: kept, not sent yet");
            sub=2;
        }
        if(t<900)break;
        check(fake_slot.need_events==sync_base+3u&&cstate("sync_req_acted")==3u,"... and sent when the 500 ms are over, one request for it");
        put_file(SYNC_FILE,"junk\n");go();break;
    case 15:   /* no number: counted, nothing sent; the number that was known stays */
        if(t<400)break;
        check(fake_slot.need_events==sync_base+3u&&cstate("sync_req_bad")>=1u&&cstate("sync_req_value")==3u,"a file without a number: counted as bad, no request, the known number stays");
        drop_file(SYNC_FILE);go();break;
    case 16:   /* a unit that never reached this part is fetched from the history of the phone side: no key frame is asked for */
        if(!entered){
            entered=1;gop_on=1;need_base=fake_slot.need_events;
            phone_publish(6000,1);   /* a key frame that starts the history (the worker takes it like any other) */
        }
        if(t<400)break;
        if(!sub){
            sub=1;need_base=fake_slot.need_events;lost_from_pk=dev_n/188u;lost_first=au_n;
            keys_base=counter("key_requests_raised");fills_base=cstate("gop_fill_events");losses_base=counter("slot_loss_events");
            check(cstate("gop_mapped")==0||cstate("gop_mapped")==1,"(the history is looked at lazily)");
            phone_publish(1800,0);phone_publish(1900,0);   /* two units between two looks of the worker: the first one is never seen */
        }
        if(t<700)break;
        check(counter("slot_loss_events")==losses_base+1u,"the slot sequence jumped once");
        check(cstate("gop_mapped")==1&&cstate("gop_fill_events")==fills_base+1u&&cstate("gop_fill_aus")>=1u,"the lost unit was fetched from the history");
        check(counter("key_requests_raised")==keys_base&&fake_slot.need_events==need_base,"no key frame was asked for");
        check(car.state==DCC_CAR_TAKEOVER&&have_idr,"TAKEOVER stays, the chain is whole");
        {unsigned g,found=0;for(g=lost_first>8?lost_first-8:0;g<=lost_first;g++){unsigned m=0,eq=units_equal(lost_from_pk,g,&m);
#ifdef DBG
out("    g=");out_num(g);out(" lost_first=");out_num(lost_first);out(" m=");out_num(m);out(" eq=");out_num(eq);out("\n");
#endif
if(m<=1u&&eq>=lost_first+2u-g+2u)found=1;}
         check(found,"the lost unit is in the stream, in its place: the units are numbered without a hole, and units behind it follow");}
        go();break;
    case 17:   /* the history is switched off by its RAM file: a lost unit is handled as before (the chain is cut, a key frame is asked for) */
        if(!entered){
            entered=1;put_file(DCC_GOP_OFF_FILE,"1");
        }
        if(t<800)break;
        if(!sub){
            sub=1;need_base=fake_slot.need_events;keys_base=counter("key_requests_raised");fills_base=cstate("gop_fill_events");
            check(cstate("gop_off")==1,"the switch file is seen");
            phone_publish(1800,0);phone_publish(1900,0);
        }
        if(t<1500)break;
        check(cstate("gop_fill_events")==fills_base&&cstate("gop_fill_fail_unavailable")>=1u,"switched off: nothing fetched, counted");
        check(counter("key_requests_raised")==keys_base+1u&&fake_slot.need_events>need_base,"a key frame was asked for, as before");
        check(car.state==DCC_CAR_TAKEOVER&&have_idr,"the phone answered with a key frame, the picture goes on");
        drop_file(DCC_GOP_OFF_FILE);go();break;
    case 18:   /* the carrier threw its ring away (it wants a key unit): the chain is started again from the history */
        if(t<700)break;   /* the removal of the switch file is seen within 500 ms */
        if(sub==0){
            sub=1;
            check(cstate("gop_off")==0,"the history switch file is gone and was seen");
            phone_publish(6000,1);   /* a young key frame in the history: the replay is short */
        }
        if(sub==1){
            if(t<1000)break;
            sub=2;
            rearm_base=cstate("gop_rearm_ok");keys_base=counter("key_requests_raised");mark_dev=dev_n;
            have_idr=0;car.want_key=1;   /* what car_poll does after a ring was discarded */
        }
        if(t<1500)break;
        check(cstate("gop_rearm_ok")==rearm_base+1u&&cstate("gop_rearm_aus")>=1u,"started again from the history (key frame and the units behind it)");
        check(have_idr&&!car.want_key&&!need_open,"the chain is whole again, no wait for a key frame is open");
        check(counter("key_requests_raised")==keys_base,"no key frame was asked for");
        stream_report(&r);
        check(r.bad_other==0&&r.cc_errors==0,"the stream stays sane (counters gapless)");
        go();break;
    case 19:   /* the same with a history that nobody writes (an old phone side): the old way */
        if(!entered){
            entered=1;gop_on=0;publish_stop();phone_publish(6000,1);rearm_base=cstate("gop_rearm_ok");keys_base=counter("key_requests_raised");
            fail_base=cstate("gop_rearm_fail_empty")+cstate("gop_rearm_fail_sequence")+cstate("gop_rearm_fail_unavailable");
        }
        if(t<300)break;
        if(!sub){sub=1;have_idr=0;car.want_key=1;}
        if(t<1000)break;
        check(cstate("gop_rearm_ok")==rearm_base,"an empty history: nothing started from it");
        check(cstate("gop_rearm_fail_empty")+cstate("gop_rearm_fail_sequence")+cstate("gop_rearm_fail_unavailable")>fail_base,"the refusal is counted");
        check(counter("key_requests_raised")>keys_base&&have_idr,"a key frame was asked for and came: the picture goes on as before");
        gop_on=1;go();break;
    case 20:   /* a device that takes only a part of every write: the backlog stands, the verdict is saturated; when the device is well again, it is not */
        if(!entered){entered=1;take_max=20;saw_sat=0;edges_base=cstate("health_sat_edges");}
        {const struct ffile *hf=file_named(DCC_HEALTH_FILE);if(hf&&hf->size>=3&&hf->data[0]=='s'&&hf->data[1]=='a'&&hf->data[2]=='t')saw_sat=1;}
        if(t<14000)break;
        take_max=-1;
        check(saw_sat&&cstate("health_sat_edges")>edges_base,"output health: the file said sat while the output was behind");
        check(cstate("health_writes")>=2u&&cstate("health_write_errors")==0u,"written on the changes, no write error");
        go();break;
    case 21:   /* the device is well again: ok again, the next picture is carried and the file says ok */
        if(!entered){entered=1;ep_in=in_n;ep_dev=dev_n;ep_extra=car.stats.extra_made;}
        if(t<9000)break;
        {const struct ffile *hf=file_named(DCC_HEALTH_FILE);
         check(hf&&hf->size==16&&hf->data[0]=='o'&&hf->data[1]=='k',"output health: ok again once the output is not behind");}
        check(cstate("health_sat_now")==0,"the verdict is not saturated");
        go();break;
    case 22:   /* beta.25: a standing picture. The phone sends no new picture while the map does not change, only keepalive packets: the counter in the upper half of the slot's flag word moves.
                * Up to beta.24 the takeover was given up after 100 s without a ring packet (the factory map came back although the phone was fine). Now the counter is a sign of life. */
        if(!entered){
            entered=1;running=0;gen_rate=2u;     /* the factory writes slowly: 20 packets a second are enough for this long phase and keep the test's buffers small */
            idle_base=cstate("leave_idle");alive_base=cstate("alive_notes");kabits_base=cstate("keepalive_bits_seen");leaves_base=cstate("leaves");sess_base=counter("sessions");
            stop_base=counter("stop_phone_stopped");ka_next=500u;ka_period=1000u;ov_on=0;ov_steps=0;ov_zero=0;
            check(car.state==DCC_CAR_TAKEOVER&&car_mode,"(start) TAKEOVER with a session");
            check(cstate("patch_profile_idc")==100&&cstate("patch_compat")==0&&cstate("patch_level")==31,"the state file names what the PMT was patched to: profile 100 (High), constraint flags 0, level 31 (3.1)");
            check(cstate("sps_width")==720&&cstate("sps_height")==480&&cstate("sps_unreadable")==0,"the state file names the picture size from the SPS of the key frame: 720 x 480");
            check(cstate("pts_bumps")==0,"the first takeover raised nothing");
        }
        if(ka_period&&t>=ka_next){   /* one keepalive packet a second: the receiver of the phone side counts it and stores the counter with ONE 32-bit store */
            ka_count=dcc_video_keepalive_next(ka_count);dcc_video_slot_set_keepalive(&fake_slot,ka_count);ka_next+=ka_period;
            if(ov_on){++ov_steps;if(!ka_count)++ov_zero;if(ov_steps>=20u)ka_period=0;}
        }
        if(t>=5000u&&!sub){   /* a picture arrives early in the run: the publish keeps the counter, the picture is carried (this is the last ring packet of the phase) */
            sub=1;phone_publish(2000,0);
            check((fake_slot.flags>>DCC_VIDEO_KEEPALIVE_SHIFT)==ka_count&&ka_count>=3u&&(fake_slot.flags&DCC_VIDEO_FLAG_MASK)==DCC_VIDEO_FLAG_ACTIVE,"a picture published between keepalives keeps the counter bits and has its own flags");
        }
        if(sub==1&&t>=125000u){   /* 125 s: the last ring packet is 120 s old, the last sign of life is 1 s old */
            sub=2;
            check(car.state==DCC_CAR_TAKEOVER&&cstate("leave_idle")==idle_base&&cstate("leaves")==leaves_base,"125 s, the last ring packet 120 s ago, keepalives every second: TAKEOVER stays, no IDLE, nothing left");
            check(counter("sessions")==sess_base&&counter("stop_phone_stopped")==stop_base&&car_mode,"no new session, no stop: the session goes on");
            check(cstate("keepalive_bits_seen")>=kabits_base+120u&&cstate("alive_notes")>=alive_base+120u,"the gate saw the counter move at least 120 times and told the carrier each time");
            check(dcc_video_slot_keepalive(&fake_slot)==ka_count&&ka_count>=120u,"the counter in the slot is the phone side's counter");
            /* the overflow: 65533, then 20 steps 20 ms apart: 65534, 65535, 1, 2 ... 18 */
            ov_flo=fake_slot.flags&DCC_VIDEO_FLAG_MASK;ov_seen=(uint32_t)cstate("keepalive_bits_seen");
            ka_count=65533u;dcc_video_slot_set_keepalive(&fake_slot,ka_count);ov_on=1;ka_period=20u;ka_next=t+20u;
        }
        if(sub==2&&ov_steps>=20u&&t>=125000u+20u*21u+50u){
            check(ka_count==18u&&ov_zero==0,"the counter ran over: 65534, 65535, 1, 2 ... 18 and was never 0");
            check((fake_slot.flags&DCC_VIDEO_FLAG_MASK)==ov_flo&&dcc_video_slot_keepalive(&fake_slot)==18u,"the lower half of the flag word was untouched by all the stores");
            check((uint32_t)cstate("keepalive_bits_seen")==ov_seen+21u,"the gate saw every change: the jump to 65533 and each of the 20 steps, including the 1 after 65535");
            go();
        }
        break;
    case 23:   /* the phone side is gone but the stop marker never comes (a crashed phone side): 100 s after the last sign of life the takeover ends as before. Then a stop marker WITH counter bits is a stop. */
        if(t>=95000u&&!sub){
            sub=1;
            check(car.state==DCC_CAR_TAKEOVER&&cstate("leave_idle")==idle_base,"95 s after the last sign of life: still TAKEOVER");
        }
        if(t>=104000u&&sub==1){
            sub=2;
#if GATE_TICK_IS_ALIVE
            check(cstate("leave_idle")==idle_base&&car.state==DCC_CAR_TAKEOVER,"beta.26: more than 100 s after the last sign of life of the phone side the turns of the worker still count as the source being there: no IDLE (GATE_TICK_IS_ALIVE 0 brings the old 100 s limit back)");
#else
            check(cstate("leave_idle")==idle_base+1u&&car.state!=DCC_CAR_TAKEOVER,"more than 100 s after the last sign of life: IDLE, as before");
#endif
            stop_base=counter("stop_phone_stopped");publish_stop();   /* STOP | counter bits: the lower half is exactly STOP, the gate must read it as a stop marker */
        }
        if(t>=104600u&&sub==2){
            check(counter("stop_phone_stopped")==stop_base+1u&&!car_mode,"a stop marker with counter bits in the upper half is a stop marker: the session ended");
            gen_rate=58u;put_file(KILL,"1");go();
        }
        break;
    case 24:   /* the kill switch */
        if(t<1500)break;
        check(car.enabled==0&&counter("stop_kill_switch")==1&&!car_mode,"kill switch: carrier off, session ended");
        {size_t before=dev_n;unsigned i;for(i=0;i<20;i++)(void)factory_send();check(dev_n-before==20u*188u,"stream passes untouched with the kill switch");}
        check(cstate("takeovers")>=3&&cstate("calls_fed")>0&&cstate("leave_stop")>=1,"the state file carries the counters");
        check(cstate("patch_profile_idc")>=0&&cstate("patch_compat")>=0&&cstate("patch_level")>=0&&cstate("sps_width")>=0&&cstate("sps_height")>=0&&cstate("sps_unreadable")>=0,"the state file carries the beta.25 figures of the PMT patch and the SPS (profile, constraint flags, level, width, height, unreadable)");
        check(cstate("keepalive_bits_seen")>=100&&cstate("alive_notes")>=100&&cstate("pts_bumps")>=0&&cstate("pts_bumps")<=cstate("takeovers"),"the state file carries the keepalive and time stamp counters");
        check(cstate("ring_jumps")>=0&&cstate("pmt_unchanged")>=0&&cstate("profile_switches")>=0&&cstate("profile_same_values")>=0&&cstate("sps_num_ref_frames")>=0&&cstate("sps_crop_left")>=0&&cstate("sps_crop_right")>=0&&cstate("sps_crop_top")>=0&&cstate("sps_crop_bottom")>=0&&cstate("pts_minus_factory_valid")==1&&cstate("pts_minus_factory_min_abs")>=0&&cstate("pts_minus_factory_max_abs")>=0,"the state file carries the beta.26 counters (ring jumps, unchanged PMTs, profile switches, reference pictures, cropping, time stamp minus the factory's)");
        check(cstate("take_count")>=3&&cstate("take_profile_idc")==100&&cstate("take_compat")==0&&cstate("take_level")==31&&cstate("take_width")==720&&cstate("take_height")==480&&cstate("take_pcr_known")==1&&cstate("take_behind_packets")>=0&&cstate("take_pts_bump_90k")>=0&&cstate("take_num_ref_frames")>=0&&cstate("take_crop_right")>=0,"the state file names the phone picture at the last start of TAKEOVER: profile 100, constraints 0, level 31, 720 x 480");
        check(has_event("carrier: phone picture starts, profile 100 constraints 0 level 31, size 720x480, reference pictures ")&&has_event(", crop l/r/t/b ")&&has_event(", PTS minus PCR ms ")&&has_event(", packets behind the key unit "),"the event log says what the phone picture looks like at the start of TAKEOVER (profile, constraints, level, size, reference pictures, cropping, PTS minus PCR, backlog)");
        finish();break;
    default: finish();
    }
}
#else
static void scenario(void){
    uint32_t t=fake_ms-phase_t0;
    (void)t;(void)phone_publish;(void)stream_report;(void)units_equal;(void)cstate;(void)mark_dev;(void)next_pub;(void)drop_file;(void)put_file;(void)publish_stop;(void)has_event;(void)go;(void)ep_in;(void)ep_dev;(void)ep_extra;(void)au_first;
    factory_run();
    switch(phase){
    case 0:
        if(t<500)break;
        check(counter("clock_ok")==0&&car.enabled==0,"radio without a clock: the carrier stays off");
        check(dev_n==in_n&&memcmp(dev,inb,in_n)==0,"the factory stream passes untouched");
        check(car.stats.calls_observed==0&&car.stats.calls_fed==0,"nothing was looked at");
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
    out("carrier in the video gate (host test with a fake file system, isoTX, clock and slot)\n");
    dcc_video_gate_init();
    check(guarded==1,"the guard lets the part start");
    dcc_video_slot_init(&fake_slot);
    dcc_gop_init(&fake_gop);
    phase_t0=fake_ms;gen_ms=fake_ms;
    fd=open("/dev/transport_server/spawn/isoTX",O_WRONLY);
    check(fd==FD_ISO&&worker_fn!=0,"first isoTX open starts the worker");
    if(!worker_fn)finish();
    worker_fn(0);
    finish();
}
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
