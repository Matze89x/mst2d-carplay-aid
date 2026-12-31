/* Host test (freestanding) for include/dcc_boot.h and the own-process check of include/dcc_guard.h with a fake file system:
 * journal format, trial run, confirmation, tripping, damaged/missing/unwritable journal, several processes in one boot, kill switch. */
#include "dcc_guard.h"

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
struct ffile{char name[96];char data[4096];long size;int used;uint32_t changed;};
static struct ffile files[24];
static struct{int file;long pos;int open;}fds[8];
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int starts(const char *s,const char *p){while(*p){if(*s++!=*p++)return 0;}return 1;}
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}

static uint32_t fake_time;   /* the radio's clock in seconds as the file system stamps it; 0 = fstat fails (no file times: the rule of before beta.43) */
static int persistence_writable=1;   /* 0: the journal directory refuses to create or change anything */
static int fsync_calls,delay_ms,fsync_fails,fsync_fail_count;   /* fsync_fails: always fails; fsync_fail_count: the next N calls fail */
static int fake_self=1,fake_has_open=1,fake_has_symbol=1,fake_no_airplay;   /* what dlopen(NULL)/dlsym answer */
static int is_journal(const char *p){return same(p,DCC_BOOT_JOURNAL);}
int open(const char *path,int flags,...){
    int f=-1,i;
    for(i=0;i<24;i++)if(files[i].used&&same(files[i].name,path))f=i;
    if(is_journal(path)&&!persistence_writable&&((flags&O_CREAT)||(flags&O_TRUNC)||(flags&O_WRONLY)))return -1;
    if(f>=0&&(flags&O_CREAT)&&(flags&O_EXCL))return -1;
    if(f<0){
        if(!(flags&O_CREAT))return -1;
        for(i=0;i<24;i++)if(!files[i].used){f=i;files[i].used=1;files[i].size=0;files[i].changed=fake_time;{int k=0;for(;path[k]&&k<95;k++)files[i].name[k]=path[k];files[i].name[k]=0;}break;}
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
    memcpy(f->data+fds[fd].pos,b,n);f->changed=fake_time;fds[fd].pos+=(long)n;if(fds[fd].pos>f->size)f->size=fds[fd].pos;return (ssize_t)n;}
ssize_t read(int fd,void *b,size_t n){struct ffile *f=&files[fds[fd].file];long left=f->size-fds[fd].pos;
    if(left<=0)return 0;if((long)n<left)left=(long)n;memcpy(b,f->data+fds[fd].pos,(size_t)left);fds[fd].pos+=left;return left;}
int fstat(int fd,void *p){uint32_t *w=p;if(!fake_time||fd<0||fd>=8||!fds[fd].open)return -1;w[2]=(uint32_t)files[fds[fd].file].size;w[8]=files[fds[fd].file].changed;w[10]=files[fds[fd].file].changed;return 0;}
int fsync(int fd){(void)fd;fsync_calls++;if(fsync_fail_count>0){fsync_fail_count--;return -1;}return fsync_fails?-1:0;}
int delay(unsigned ms){delay_ms+=(int)ms;return 0;}
void *dlopen(const char *p,int f){(void)f;return (p==NULL&&fake_self)?(void *)&fake_self:NULL;}
void *dlsym(void *h,const char *s){
    if(h!=(void *)&fake_self)return NULL;
    if(same(s,"open"))return fake_has_open?(void *)&fake_has_open:NULL;
    if(fake_has_symbol&&starts(s,"_Z22Callback_SessionFailed")&&fake_no_airplay)return NULL;
    if(fake_has_symbol)return (void *)&fake_has_symbol;   /* every identifying symbol of the four programs */
    return NULL;
}

static int failures;
static void check(int ok,const char *what){out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok)failures++;}
static int has_file(const char *n){for(int i=0;i<24;i++)if(files[i].used&&same(files[i].name,n))return 1;return 0;}
static char first_of(const char *n){for(int i=0;i<24;i++)if(files[i].used&&same(files[i].name,n))return files[i].size?files[i].data[0]:0;return 0;}
static int content_is(const char *n,const char *text){for(int i=0;i<24;i++)if(files[i].used&&same(files[i].name,n)){long k=0;while(text[k]){if(k>=files[i].size||files[i].data[k]!=text[k])return 0;k++;}return files[i].size==k;}return 0;}
static void put_journal(const char *text){int fd=open(DCC_BOOT_JOURNAL,O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd>=0){write(fd,text,strlen(text));close(fd);}}
static void drop(const char *n){for(int i=0;i<24;i++)if(files[i].used&&same(files[i].name,n))files[i].used=0;}

/* the next boot: all RAM is gone, the journal stays; and every part is a new process */
static void new_boot(void){
    for(int i=0;i<24;i++)if(files[i].used&&starts(files[i].name,"/dev/shmem/"))files[i].used=0;
    dcc_boot_cached=-1;dcc_boot_confirmed=0;dcc_boot_dirty=0;dcc_boot_trip_said=0;
}
/* another of our processes in the same boot: only its own memory is new */
static void new_process(void){dcc_boot_cached=-1;dcc_boot_confirmed=0;dcc_boot_dirty=0;dcc_boot_trip_said=0;}
static void reset_all(void){for(int i=0;i<24;i++)files[i].used=0;dcc_boot_cached=-1;dcc_boot_confirmed=0;dcc_boot_dirty=0;dcc_boot_trip_said=0;persistence_writable=1;fake_time=0;fsync_fails=0;fsync_fail_count=0;fake_self=fake_has_open=fake_has_symbol=1;fake_no_airplay=0;}

static int journal_is(char phase,unsigned boots,char reason){
    struct dcc_boot_record r,w;char text[DCC_BOOT_RECORD+1];
    w.phase=phase;w.boots=boots;w.reason=reason;dcc_boot_format(text,&w);
    return content_is(DCC_BOOT_JOURNAL,text)&&dcc_boot_read(&r)==1&&r.phase==phase&&r.boots==boots&&r.reason==reason;
}

/* how often a text occurs in a fake file (0 if there is no such file) */
static int count_in(const char *n,const char *text){
    long tl=(long)strlen(text);int c=0;
    for(int i=0;i<24;i++)if(files[i].used&&same(files[i].name,n)){
        for(long k=0;k+tl<=files[i].size;k++){long q=0;while(q<tl&&files[i].data[k+q]==text[q])q++;if(q==tl)c++;}
    }
    return c;
}
#define GUARD_LOG "/dev/shmem/mst2-eu-rgi.log"
/* every line of the guard log is whole: ends in a newline, is below the 160 bytes of dcc_guard_note() */
static int guard_lines_whole(void){
    for(int i=0;i<24;i++)if(files[i].used&&same(files[i].name,GUARD_LOG)){
        long start=0;
        if(files[i].size&&files[i].data[files[i].size-1]!='\n')return 0;
        for(long k=0;k<files[i].size;k++)if(files[i].data[k]=='\n'){if(k-start>=159)return 0;start=k+1;}
    }
    return 1;
}

/* the fake clock of the tick: the worker's own clock in ms */
static uint32_t fake_now;
static uint32_t fake_clock(void){return fake_now;}
static uint32_t clock_calls;
static uint32_t counting_clock(void){clock_calls++;return fake_now;}
/* one tick per second from from_ms to to_ms (inclusive), as the worker's loop would call dcc_boot_retry_step; returns the attempts made */
static unsigned run_ticks(struct dcc_boot_retry *rt,uint32_t from_ms,uint32_t to_ms,uint32_t step){
    unsigned made=0;uint32_t t;
    for(t=from_ms;t<=to_ms;t+=step){fake_now=t;if(dcc_boot_retry_step(rt,t,fake_clock))made++;}
    return made;
}
/* an allowed trial boot with its journal: the state after the first part of the boot has decided */
static void trial_boot(void){reset_all();(void)dcc_guard_start("gate");}

void test_main(void){
    struct dcc_boot_record r;char text[DCC_BOOT_RECORD+1];
    int i;
    out("boot breaker (host test with a fake file system)\n");

    /* format: fixed test vectors (the HMI bundle computes the same check value) */
    r.phase='O';r.boots=0;r.reason='-';dcc_boot_format(text,&r);
    check(same(text,"J1 O 00 - 5483\n"),"format vector: confirmed, 0 boots");
    r.phase='T';r.boots=4;r.reason='B';dcc_boot_format(text,&r);
    check(same(text,"J1 T 04 B 50CF\n"),"format vector: tripped, 4 boots");
    check(dcc_boot_parse("J1 P 01 - 0423\n",15,&r)==1&&r.phase=='P'&&r.boots==1&&r.reason=='-',"parse: valid record");
    check(dcc_boot_parse("J1 P 01 - 0424\n",15,&r)==0,"parse: wrong check value rejected");
    check(dcc_boot_parse("J1 X 01 - 0423\n",15,&r)==0,"parse: unknown phase rejected");
    check(dcc_boot_parse("J1 P 0x - 0423\n",15,&r)==0,"parse: not a number rejected");
    check(dcc_boot_parse("J1 P 01 - 0423",14,&r)==0,"parse: too short rejected");
    check(dcc_boot_parse("J1 P 01 - 0423\n\n",16,&r)==0,"parse: too long rejected");
    r.phase='P';r.boots=250;r.reason='-';dcc_boot_format(text,&r);
    check(dcc_boot_parse(text,15,&r)==1&&r.boots==99,"boots are capped at 99");

    /* first boot after an install: no journal yet -> trial boot 1 runs, journal is created */
    reset_all();
    check(dcc_guard_start("gate")==1,"fresh: first part starts");
    check(journal_is('P',1,'-'),"fresh: journal P/01 written");
    check(first_of(DCC_BOOT_STATE)=='1',"fresh: state file says run");
    check(fsync_calls>=1,"journal was flushed (fsync)");
    check(dcc_guard_start("ipod")==1&&journal_is('P',1,'-'),"same boot, same process: no second count");
    new_process();
    check(dcc_guard_start("airplay")==1&&journal_is('P',1,'-'),"same boot, another process: reads the decision, no second count");

    /* trial run that does not stay up: boot 2 still runs, boot 3 trips */
    new_boot();
    check(dcc_guard_start("gate")==1&&journal_is('P',2,'-'),"trial boot 2 (not confirmed): runs");
    new_boot();
    check(dcc_guard_start("gate")==0,"trial boot 3: breaker trips, part off");
    check(journal_is('T',3,'B'),"journal says tripped, reason B");
    check(has_file(DCC_BOOT_KILL),"tripped: RAM kill file created for the other parts and the HMI bundle");
    check(first_of(DCC_BOOT_STATE)=='0',"tripped: state file says off");
    new_process();
    check(dcc_guard_start("airplay")==0&&dcc_guard_start("launch")==0,"tripped: other processes of this boot stay off");
    new_boot();
    check(dcc_guard_start("gate")==0&&journal_is('T',3,'B'),"tripped is sticky across boots, journal unchanged");
    check(has_file(DCC_BOOT_KILL),"tripped: kill file again after the next boot");

    /* renewing the install = the journal is removed */
    drop(DCC_BOOT_JOURNAL);new_boot();
    check(dcc_guard_start("gate")==1&&journal_is('P',1,'-'),"journal removed (reinstall / rearm): trial run again");

    /* confirmed boot: counter back to 0, then DCC_BOOT_RUNS_OK unconfirmed boots may run and the next one trips */
    dcc_boot_confirm();
    check(journal_is('O',0,'-')&&dcc_boot_confirmed,"confirm: phase O, 0 boots");
    dcc_boot_confirmed=0;dcc_boot_confirm();
    check(journal_is('O',0,'-')&&dcc_boot_confirmed,"confirm is idempotent");
    check(DCC_BOOT_RUNS_OK==12u&&DCC_BOOT_RUNS_PROBE==2u,"limits: 12 unconfirmed boots after a confirmed install, 2 in the trial phase");
    for(i=1;i<=(int)DCC_BOOT_RUNS_OK;i++){
        new_boot();
        check(dcc_guard_start("gate")==1&&journal_is('O',(unsigned)i,'-'),"confirmed install: unconfirmed boot runs");
    }
    new_boot();
    check(dcc_guard_start("gate")==0&&journal_is('T',DCC_BOOT_RUNS_OK+1u,'B'),"confirmed install: the 13th unconfirmed boot in a row trips");

    /* a confirmation in between resets the count */
    reset_all();
    r.phase='O';r.boots=DCC_BOOT_RUNS_OK;r.reason='-';dcc_boot_format(text,&r);put_journal(text);
    check(dcc_guard_start("gate")==0&&journal_is('T',DCC_BOOT_RUNS_OK+1u,'B'),"12 unconfirmed boots before: this one is the 13th and trips");
    reset_all();
    put_journal("J1 O 03 - B1A0\n");
    check(dcc_guard_start("gate")==1&&journal_is('O',4,'-'),"3 unconfirmed boots before (the old limit): this one runs");
    reset_all();
    put_journal("J1 O 02 - ");   /* placeholder, replaced below */
    drop(DCC_BOOT_JOURNAL);
    r.phase='O';r.boots=2;r.reason='-';dcc_boot_format(text,&r);put_journal(text);
    check(dcc_guard_start("gate")==1&&journal_is('O',3,'-'),"2 unconfirmed boots before: this one runs");
    dcc_boot_confirm();
    check(journal_is('O',0,'-'),"stayed up: back to 0");

    /* confirm never creates a journal, never touches a tripped one, and only after an allowed boot */
    reset_all();
    dcc_boot_cached=1;dcc_boot_confirm();
    check(!has_file(DCC_BOOT_JOURNAL),"confirm without a journal creates nothing");
    reset_all();
    put_journal("J1 T 04 B 50CF\n");dcc_boot_cached=1;dcc_boot_confirm();
    check(journal_is('T',4,'B'),"confirm does not touch a tripped journal");
    reset_all();
    r.phase='P';r.boots=1;r.reason='-';dcc_boot_format(text,&r);put_journal(text);
    dcc_boot_cached=0;dcc_boot_confirm();
    check(journal_is('P',1,'-'),"confirm after a refused boot does nothing");

    /* damaged journal: trial phase again (counted as boot 1) */
    reset_all();
    put_journal("J1 O 00 - 0000\n");
    check(dcc_guard_start("gate")==1&&journal_is('P',1,'-'),"damaged journal (check value): trial boot 1");
    check(has_file("/dev/shmem/mst2-eu-rgi.log"),"damage is logged");
    reset_all();
    put_journal("garbage");
    check(dcc_guard_start("gate")==1&&journal_is('P',1,'-'),"garbage in the journal: trial boot 1");

    /* no usable journal: parts run as before, and it is said */
    reset_all();persistence_writable=0;
    check(dcc_guard_start("gate")==1,"partition not writable: parts still run (RAM marks and kill switch only)");
    check(has_file(DCC_BOOT_NOJOURNAL)&&!has_file(DCC_BOOT_JOURNAL),"partition not writable: no-journal marker, no journal");
    dcc_boot_confirm();
    check(!has_file(DCC_BOOT_JOURNAL),"partition not writable: confirm does nothing");
    reset_all();fsync_fails=1;
    check(dcc_guard_start("gate")==1&&has_file(DCC_BOOT_NOJOURNAL),"flush fails: treated as no usable journal");

    /* the deciding process died: the others must not run */
    reset_all();
    { int fd=open(DCC_BOOT_LOCK,O_WRONLY|O_CREAT,0666);if(fd>=0)close(fd); }
    delay_ms=0;
    check(dcc_guard_start("gate")==0,"lock without a decision: part stays off");
    check(delay_ms>=DCC_BOOT_WAIT_MS-10&&delay_ms<=DCC_BOOT_WAIT_MS+10,"it waited about 1.5 s for the decision");

    /* kill switch: nothing is counted */
    reset_all();
    { int fd=open("/sdc1/mst2-eu-disable",O_WRONLY|O_CREAT,0666);if(fd>=0)close(fd); }
    check(dcc_guard_start("gate")==0&&!has_file(DCC_BOOT_JOURNAL)&&!has_file(DCC_BOOT_LOCK),"SD kill switch: part off, journal and lock untouched");

    /* own process */
    reset_all();
    fake_has_symbol=0;
    check(dcc_guard_start("gate")==0,"other program (symbol missing): part off");
    check(!has_file(DCC_BOOT_JOURNAL)&&!has_file(DCC_BOOT_LOCK)&&!has_file("/dev/shmem/mst2-eu-busy-gate"),"other program: no journal, no lock, no busy mark");
    fake_has_symbol=1;
    check(dcc_guard_start("gate")==1,"own program (symbol present): part starts");
    fake_no_airplay=1;
    check(dcc_guard_start("airplay")==0&&dcc_guard_start("ipod")==1,"one program's symbol missing: only that part is off");
    reset_all();fake_self=0;
    check(dcc_guard_start("gate")==1,"dlopen(NULL) fails: no verdict, part behaves as before");
    reset_all();fake_has_open=0;fake_has_symbol=0;
    check(dcc_guard_start("gate")==1,"lookup through the handle does not work at all: no verdict, part starts");
    reset_all();fake_has_symbol=0;
    { int fd=open("/sdc0/mst2-eu-any-process",O_WRONLY|O_CREAT,0666);if(fd>=0)close(fd); }
    check(dcc_guard_start("gate")==1,"SD file mst2-eu-any-process: the check is skipped");
    reset_all();fake_has_symbol=0;
    check(dcc_guard_start("unknown-part")==1,"a part without a symbol is not restricted");

    /* ======================= beta.25: the confirmation is repeated until it works, bounded ======================= */
    out("-- confirmation: repeated until it works (bounded)\n");
    {
        struct dcc_boot_retry rt;
        unsigned made;
        uint32_t t;
        int gave;

        /* the plain decision "may I try now": time, counter, state */
        dcc_boot_retry_init(&rt);
        check(rt.tries==0&&rt.state==DCC_BOOT_RETRY_ACTIVE&&rt.failure==0,"retry: a zeroed record is 'still to confirm, nothing tried'");
        check(!dcc_boot_retry_due(&rt,0)&&!dcc_boot_retry_due(&rt,DCC_BOOT_STABLE_MS-1),"retry: not due before the radio has been up 120 s");
        check(dcc_boot_retry_due(&rt,DCC_BOOT_STABLE_MS)&&dcc_boot_retry_due(&rt,DCC_BOOT_STABLE_MS+1000000u),"retry: the first attempt is due at once from 120 s on, however late the tick comes");
        check(!dcc_boot_retry_note(&rt,DCC_BOOT_CONFIRM_NOWRITE,130000u)&&rt.tries==1&&rt.state==DCC_BOOT_RETRY_ACTIVE&&rt.failure==DCC_BOOT_CONFIRM_NOWRITE&&rt.last_ms==130000u,"retry: a failed attempt is counted and stays active");
        check(!dcc_boot_retry_due(&rt,130000u)&&!dcc_boot_retry_due(&rt,139999u),"retry: a repeat is not due before 10 s after the end of the failed attempt");
        check(dcc_boot_retry_due(&rt,140000u)&&dcc_boot_retry_due(&rt,150000u),"retry: due exactly 10 s after, and later");
        /* the clock of the radio wraps after 49 days: the pause is a difference of 32-bit times */
        dcc_boot_retry_init(&rt);(void)dcc_boot_retry_note(&rt,DCC_BOOT_CONFIRM_NOREAD,0xFFFFFF00u);
        check(!dcc_boot_retry_due(&rt,0xFFFFFF00u+5000u)&&!dcc_boot_retry_due(&rt,0x0000260Fu)&&dcc_boot_retry_due(&rt,0x00002610u),"retry: the pause is right across the wrap of the 32-bit clock (10 s after 0xFFFFFF00 is 0x2610)");
        /* the end of the line: 12 attempts, once 'gave up', then nothing is due ever again */
        dcc_boot_retry_init(&rt);gave=0;
        for(i=1;i<=(int)DCC_BOOT_RETRY_MAX;i++)gave+=dcc_boot_retry_note(&rt,DCC_BOOT_CONFIRM_NOWRITE,200000u+(uint32_t)i*10000u);
        check(gave==1&&rt.tries==DCC_BOOT_RETRY_MAX&&rt.state==DCC_BOOT_RETRY_GAVE_UP,"retry: the 12th failed attempt gives up, reported exactly once");
        check(!dcc_boot_retry_due(&rt,4000000000u)&&dcc_boot_retry_note(&rt,DCC_BOOT_CONFIRM_NOWRITE,5u)==0&&rt.tries==DCC_BOOT_RETRY_MAX,"retry: after giving up nothing is due and nothing is counted any more");
        check(DCC_BOOT_RETRY_MAX==12u&&DCC_BOOT_RETRY_MS==10000u&&DCC_BOOT_STABLE_MS==120000u,"retry: the numbers are 12 attempts, 10 s, and the 120 s of the owner's decision");
        dcc_boot_retry_init(&rt);
        for(i=1;i<(int)DCC_BOOT_RETRY_MAX;i++)(void)dcc_boot_retry_note(&rt,DCC_BOOT_CONFIRM_NOWRITE,(uint32_t)i*10000u);
        check(rt.state==DCC_BOOT_RETRY_ACTIVE&&dcc_boot_retry_note(&rt,DCC_BOOT_CONFIRM_DONE,500000u)==0&&rt.state==DCC_BOOT_RETRY_CONFIRMED,"retry: success at the 12th attempt is a success, not 'gave up'");
        dcc_boot_retry_init(&rt);
        check(dcc_boot_retry_note(&rt,DCC_BOOT_CONFIRM_NOTHING,200000u)==0&&rt.state==DCC_BOOT_RETRY_NOTHING&&!dcc_boot_retry_due(&rt,900000u),"retry: 'nothing to confirm' ends it after one look, no second attempt");

        /* 1) everything works: nothing before 120 s, one attempt at 120 s, confirmed, and nothing after that */
        trial_boot();
        check(journal_is('P',1,'-'),"scenario 1: a trial boot, journal P/01");
        dcc_boot_retry_init(&rt);
        made=run_ticks(&rt,0,119000u,1000u);
        check(made==0&&journal_is('P',1,'-'),"scenario 1: no attempt in the first 120 s, the journal is untouched");
        made=run_ticks(&rt,120000u,300000u,1000u);
        check(made==1&&journal_is('O',0,'-')&&rt.state==DCC_BOOT_RETRY_CONFIRMED&&rt.tries==1&&dcc_boot_confirmed,"scenario 1: one attempt at 120 s confirms the boot (journal O/00), then nothing more is tried");
        check(count_in(GUARD_LOG,"boot confirmed (stayed up)")==1&&count_in(GUARD_LOG,"gave up")==0&&count_in(GUARD_LOG,"failed")==0,"scenario 1: one 'boot confirmed' line, no failure line");

        /* 2) the write fails three times, then it works: three failed attempts 10 s apart, the fourth confirms */
        trial_boot();dcc_boot_retry_init(&rt);
        fsync_fail_count=3;{int base=fsync_calls;
        made=run_ticks(&rt,119000u,125000u,1000u);
        check(made==1&&rt.tries==1&&rt.state==DCC_BOOT_RETRY_ACTIVE&&rt.failure==DCC_BOOT_CONFIRM_NOWRITE&&dcc_boot_confirmed==0,"scenario 2: attempt 1 at 120 s fails (fsync), the boot is NOT counted as confirmed");
        check(fsync_calls==base+1,"scenario 2: ... and it cost exactly one flush");
        made=run_ticks(&rt,126000u,129999u,1000u);
        check(made==0&&rt.tries==1,"scenario 2: nothing between 126 s and 130 s (the pause counts from the end of the failed attempt)");
        made=run_ticks(&rt,130000u,130000u,1000u);
        check(made==1&&rt.tries==2&&dcc_boot_confirmed==0,"scenario 2: attempt 2 at 130 s fails");
        made=run_ticks(&rt,131000u,139999u,1000u);
        check(made==0,"scenario 2: nothing in the 10 s after it");
        made=run_ticks(&rt,140000u,140000u,1000u);
        check(made==1&&rt.tries==3&&dcc_boot_confirmed==0&&rt.state==DCC_BOOT_RETRY_ACTIVE,"scenario 2: attempt 3 at 140 s fails");
        check(fsync_calls==base+3&&fsync_fail_count==0,"scenario 2: three failed flushes in all");
        made=run_ticks(&rt,141000u,149999u,1000u);
        check(made==0,"scenario 2: nothing before 150 s");
        made=run_ticks(&rt,150000u,400000u,1000u);
        check(made==1&&rt.tries==4&&rt.state==DCC_BOOT_RETRY_CONFIRMED&&dcc_boot_confirmed&&journal_is('O',0,'-'),"scenario 2: attempt 4 at 150 s works: confirmed, journal O/00");
        check(fsync_calls==base+4,"scenario 2: after the confirmation nothing writes any more (4 flushes in all)");}
        check(count_in(GUARD_LOG,"boot confirm failed, trying again")==1,"scenario 2: the first failure is said once, not three times");
        check(count_in(GUARD_LOG,"boot confirm worked after an earlier failed attempt")==1&&count_in(GUARD_LOG,"boot confirmed (stayed up)")==1&&count_in(GUARD_LOG,"gave up")==0,"scenario 2: the success after failures is said once, no 'gave up'");

        /* 3) a failed flush leaves the record readable from the cache: it must not count as confirmed without a successful write */
        trial_boot();dcc_boot_retry_init(&rt);
        fsync_fail_count=1;{int base=fsync_calls;
        made=run_ticks(&rt,120000u,120000u,1000u);
        check(made==1&&journal_is('O',0,'-')&&dcc_boot_confirmed==0&&dcc_boot_dirty==1,"scenario 3: the failed flush left O/00 readable, and it is still not 'confirmed'");
        made=run_ticks(&rt,130000u,130000u,1000u);
        check(made==1&&fsync_calls==base+2&&dcc_boot_confirmed&&dcc_boot_dirty==0&&rt.state==DCC_BOOT_RETRY_CONFIRMED,"scenario 3: the next attempt writes and flushes again, then it counts");}

        /* 3b) after a failed write of this process the journal is looked at all the same: one that is gone (reinstall, uninstall) is not created, a tripped one is not touched */
        trial_boot();dcc_boot_retry_init(&rt);
        fsync_fail_count=1;
        made=run_ticks(&rt,120000u,120000u,1000u);
        check(made==1&&dcc_boot_dirty==1&&!dcc_boot_confirmed,"scenario 3b: first attempt fails, the process is 'dirty'");
        drop(DCC_BOOT_JOURNAL);
        {int base=fsync_calls;
        made=run_ticks(&rt,130000u,130000u,1000u);
        check(made==1&&rt.tries==2&&rt.state==DCC_BOOT_RETRY_ACTIVE&&rt.failure==DCC_BOOT_CONFIRM_NOREAD&&!has_file(DCC_BOOT_JOURNAL)&&fsync_calls==base&&!dcc_boot_confirmed,"scenario 3b: a dirty process does not create a journal that is gone (no write, no flush, tried again later)");}
        trial_boot();dcc_boot_retry_init(&rt);
        fsync_fail_count=1;
        made=run_ticks(&rt,120000u,120000u,1000u);
        put_journal("J1 T 04 B 50CF\n");
        {int base=fsync_calls;
        made=run_ticks(&rt,130000u,130000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_NOTHING&&journal_is('T',4,'B')&&fsync_calls==base&&!dcc_boot_confirmed,"scenario 3b: a dirty process does not touch a tripped journal (phase T), and does not try again");}

        /* 4) the write never works: 12 attempts 10 s apart, one 'gave up' line, then no more writes at all */
        trial_boot();dcc_boot_retry_init(&rt);
        persistence_writable=0;{int base=fsync_calls;uint32_t first=0,last=0;unsigned k;
        for(t=119000u,made=0,k=0;t<=400000u;t+=1000u){
            fake_now=t;
            if(dcc_boot_retry_step(&rt,t,fake_clock)){made++;if(!first)first=t;last=t;}
            (void)k;
        }
        check(made==12&&rt.tries==12&&rt.state==DCC_BOOT_RETRY_GAVE_UP&&first==120000u&&last==230000u,"scenario 4: 12 attempts from 120 s to 230 s (10 s apart), then it stops");
        check(journal_is('P',1,'-')&&!dcc_boot_confirmed&&fsync_calls==base,"scenario 4: the journal is left as it was (unconfirmed), no flush was possible");
        check(count_in(GUARD_LOG,"boot confirm gave up after 12 attempts (journal not written)")==1,"scenario 4: ONE 'boot confirm gave up after 12 attempts' line in the guard log");
        check(count_in(GUARD_LOG,"boot confirm failed, trying again")==1,"scenario 4: and the first failure was said once");
        check(count_in(DCC_STAGE_EVENTS,"boot boot confirm gave up after 12 attempts")==1&&count_in(DCC_STAGE_EVENTS,"t=230000 boot boot confirm gave up")==1,"scenario 4: the same line is in the event log, with the time of the last attempt");
        check(guard_lines_whole(),"scenario 4: every line of the guard log is whole (not cut at 160 bytes)");
        persistence_writable=1;
        made=run_ticks(&rt,231000u,2000000u,1000u);
        check(made==0&&fsync_calls==base&&journal_is('P',1,'-'),"scenario 4: even when the partition is writable again, a process that gave up writes nothing more");}

        /* 5) a tripped journal is never confirmed, and not tried again either */
        reset_all();put_journal("J1 T 04 B 50CF\n");dcc_boot_cached=1;dcc_boot_retry_init(&rt);
        {int base=fsync_calls;
        made=run_ticks(&rt,120000u,600000u,1000u);
        check(made==1&&rt.tries==1&&rt.state==DCC_BOOT_RETRY_NOTHING&&journal_is('T',4,'B')&&fsync_calls==base&&!dcc_boot_confirmed,"scenario 5: phase T: one look, nothing written, never confirmed, no second attempt, no 'gave up'");}
        check(count_in(GUARD_LOG,"gave up")==0&&count_in(GUARD_LOG,"boot confirmed")==0,"scenario 5: no confirmation line either");
        /* ... also when the whole boot started with the breaker tripping */
        reset_all();put_journal("J1 O 12 - 54C2\n");
        check(dcc_guard_start("gate")==0&&journal_is('T',DCC_BOOT_RUNS_OK+1u,'B'),"scenario 5b: the 13th unconfirmed boot trips");
        dcc_boot_retry_init(&rt);
        made=run_ticks(&rt,120000u,300000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_NOTHING&&journal_is('T',DCC_BOOT_RUNS_OK+1u,'B'),"scenario 5b: a part of a tripped boot never confirms it");

        /* 6) a boot that was not allowed, a boot without a usable journal, nothing asked yet: nothing to confirm, ends after one look */
        reset_all();put_journal("J1 P 01 - 0423\n");dcc_boot_cached=0;dcc_boot_retry_init(&rt);
        made=run_ticks(&rt,120000u,300000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_NOTHING&&journal_is('P',1,'-'),"scenario 6: a boot that this process did not take part in (not allowed): nothing to confirm");
        reset_all();persistence_writable=0;(void)dcc_guard_start("gate");dcc_boot_retry_init(&rt);persistence_writable=1;
        made=run_ticks(&rt,120000u,300000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_NOTHING&&!has_file(DCC_BOOT_JOURNAL),"scenario 6: no usable journal at the start (marker): nothing to confirm, no journal created later");
        reset_all();dcc_boot_retry_init(&rt);
        made=run_ticks(&rt,120000u,300000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_NOTHING&&!has_file(DCC_BOOT_JOURNAL),"scenario 6: no decision asked in this process: nothing to confirm");

        /* 7) the other confirmer (the HMI bundle) was first: the journal says O/00 already, no write is needed */
        trial_boot();dcc_boot_retry_init(&rt);
        r.phase='O';r.boots=0;r.reason='-';dcc_boot_format(text,&r);put_journal(text);
        {int base=fsync_calls;
        made=run_ticks(&rt,120000u,300000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_CONFIRMED&&fsync_calls==base&&journal_is('O',0,'-'),"scenario 7: the HMI bundle confirmed first: confirmed without a second write");}

        /* 8) the journal cannot be read for a while (the other confirmer is writing it), then it can: repeated, and it works */
        trial_boot();dcc_boot_retry_init(&rt);
        put_journal("J1 O 00 - ");   /* cut in the middle: not a valid record */
        made=run_ticks(&rt,120000u,125000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_ACTIVE&&rt.failure==DCC_BOOT_CONFIRM_NOREAD&&!dcc_boot_confirmed,"scenario 8: a record that is cut in the middle: not read, tried again later");
        r.phase='P';r.boots=1;r.reason='-';dcc_boot_format(text,&r);put_journal(text);
        made=run_ticks(&rt,126000u,140000u,1000u);
        check(made==1&&rt.state==DCC_BOOT_RETRY_CONFIRMED&&journal_is('O',0,'-'),"scenario 8: at the next attempt the record is whole: confirmed");
        /* ... and a journal that stays unreadable: 12 reads, 'gave up' (journal not readable), nothing created */
        trial_boot();dcc_boot_retry_init(&rt);
        drop(DCC_BOOT_JOURNAL);
        made=run_ticks(&rt,120000u,500000u,1000u);
        check(made==12&&rt.state==DCC_BOOT_RETRY_GAVE_UP&&rt.failure==DCC_BOOT_CONFIRM_NOREAD&&!has_file(DCC_BOOT_JOURNAL),"scenario 8: a journal that stays missing: 12 reads, then it gives up, and it creates nothing");
        check(count_in(GUARD_LOG,"gave up after 12 attempts (journal not readable)")==1,"scenario 8: the line says 'not readable'");

        /* 9) the clock that comes back as 0 (a failing clock) must not make the next attempt due at once */
        trial_boot();dcc_boot_retry_init(&rt);
        persistence_writable=0;
        fake_now=0;
        (void)dcc_boot_retry_step(&rt,120000u,fake_clock);
        check(rt.tries==1&&rt.last_ms==120000u&&!dcc_boot_retry_due(&rt,120001u),"scenario 9: a clock that fails after the attempt: the pause counts from the time before it");
        fake_now=125000u;clock_calls=0;
        (void)dcc_boot_retry_step(&rt,125000u,counting_clock);
        check(clock_calls==0&&rt.tries==1,"scenario 9: not due: the clock is not even asked again");
        fake_now=130400u;   /* the attempt itself took 0.4 s */
        (void)dcc_boot_retry_step(&rt,130000u,counting_clock);
        check(clock_calls==1&&rt.tries==2&&rt.last_ms==130400u&&!dcc_boot_retry_due(&rt,140399u)&&dcc_boot_retry_due(&rt,140400u),"scenario 9: a due attempt asks the clock once, and the pause counts from the END of the attempt");
        persistence_writable=1;
        /* a missing clock function: the time before the attempt is used */
        trial_boot();dcc_boot_retry_init(&rt);persistence_writable=0;
        (void)dcc_boot_retry_step(&rt,120000u,NULL);
        check(rt.tries==1&&rt.last_ms==120000u,"scenario 9: no clock function: the time of the tick is used");
        persistence_writable=1;
    }

    /* ======================= beta.25: a tripped protection is ONE visible line ======================= */
    out("-- protection tripped: one line per process\n");
    {
        /* the 3rd unconfirmed trial boot trips: the deciding process writes ONE line, with the number of the boot and the way out */
        reset_all();(void)dcc_guard_start("gate");new_boot();(void)dcc_guard_start("gate");new_boot();
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==0&&count_in(DCC_STAGE_EVENTS,"PROTECTION TRIPPED")==0,"trip line: none in the boots that run");
        check(dcc_guard_start("gate")==0&&journal_is('T',3,'B'),"trip line: the 3rd trial boot trips");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==1,"trip line: ONE line in the guard log (the deciding process)");
        check(count_in(GUARD_LOG,"guard boot: PROTECTION TRIPPED: boot 3 in a row did not stay up: every part off now, journal phase T (reinstall or rearm file ends it)\n")==1,"trip line: the text names the boot, the state and the way out, whole");
        check(count_in(DCC_STAGE_EVENTS,"t=0 boot PROTECTION TRIPPED: boot 3 in a row did not stay up: every part off now, journal phase T (reinstall or rearm file ends it)\n")==1,"trip line: the same line in the event log (part boot)");
        check(guard_lines_whole(),"trip line: not cut");
        /* the other processes of the same boot read the decision: one line each, however many parts they have */
        new_process();
        check(dcc_guard_start("airplay")==0&&dcc_guard_start("launch")==0&&dcc_guard_start("ipod")==0,"trip line: the other process: all its parts stay off");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==2&&count_in(GUARD_LOG,"PROTECTION TRIPPED: the boot-loop breaker holds every part off in this boot (decided by the first process, journal phase T)\n")==1,"trip line: that process added exactly one line, not one per part");
        check(count_in(DCC_STAGE_EVENTS,"PROTECTION TRIPPED")==2,"trip line: and one in the event log");
        new_process();
        (void)dcc_guard_start("gate");(void)dcc_guard_start("airplay");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==3,"trip line: a third process of the boot: one more line, each process says it once");
        /* the next boot: the journal is T: the first process says it once, with the number it finds */
        new_boot();
        check(dcc_guard_start("gate")==0&&dcc_guard_start("ipod")==0,"trip line: the next boot is off too");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==1&&count_in(GUARD_LOG,"guard boot: PROTECTION TRIPPED: journal phase T (earlier boot, boots counted: 3): every part stays off, reinstall or rearm file ends it\n")==1,"trip line: a boot that finds phase T says so once, with the journal's number");
        check(count_in(DCC_STAGE_EVENTS,"PROTECTION TRIPPED: journal phase T (earlier boot, boots counted: 3)")==1&&guard_lines_whole(),"trip line: also in the event log, whole");
        check(has_file(DCC_BOOT_KILL)&&first_of(DCC_BOOT_STATE)=='0',"trip line: the kill file and the state file are as before");

        /* the journal cannot be written when it trips: the line says the trip holds for this boot only */
        reset_all();put_journal("J1 O 12 - 54C2\n");
        fsync_fails=1;
        check(dcc_guard_start("gate")==0,"trip line: tripping with a journal that cannot be flushed: still off");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED: boot 13 in a row did not stay up: every part off for THIS boot (journal not written)\n")==1,"trip line: ... and the line says: this boot only, journal not written");
        fsync_fails=0;

        /* a process that arrives before the kill file exists but after the decision "0": it reads the state file and says it once, whatever its part */
        reset_all();
        { int fd=open(DCC_BOOT_LOCK,O_WRONLY|O_CREAT,0666);if(fd>=0)close(fd); }
        dcc_guard_put(DCC_BOOT_STATE,"0");
        check(dcc_guard_start("gate")==0&&dcc_guard_start("ipod")==0,"trip line: lock and state '0' but no kill file yet: the parts stay off");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==1&&count_in(DCC_STAGE_EVENTS,"PROTECTION TRIPPED")==1&&!has_file(DCC_BOOT_JOURNAL),"trip line: exactly one line for that process (guard log and event log), the journal is not touched");

        /* a boot that runs, a kill switch, another program, a lock without a decision: NO trip line (nothing tripped) */
        reset_all();
        (void)dcc_guard_start("gate");(void)dcc_guard_start("ipod");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==0&&count_in(DCC_STAGE_EVENTS,"PROTECTION TRIPPED")==0,"no trip line in a boot that runs");
        reset_all();
        { int fd=open("/sdc1/mst2-eu-disable",O_WRONLY|O_CREAT,0666);if(fd>=0)close(fd); }
        (void)dcc_guard_start("gate");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==0,"no trip line for the SD kill switch (that is the owner's switch, not a trip)");
        reset_all();
        { int fd=open("/persistence/mst2-eu-off",O_WRONLY|O_CREAT,0666);if(fd>=0)close(fd); }
        check(dcc_guard_start("gate")==0&&count_in(GUARD_LOG,"PROTECTION TRIPPED")==0&&!has_file(DCC_BOOT_JOURNAL),"no trip line for /persistence/mst2-eu-off either, and nothing is counted");
        reset_all();fake_has_symbol=0;
        (void)dcc_guard_start("gate");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==0,"no trip line in a child process (another program)");
        reset_all();
        { int fd=open(DCC_BOOT_LOCK,O_WRONLY|O_CREAT,0666);if(fd>=0)close(fd); }
        check(dcc_guard_start("gate")==0&&count_in(GUARD_LOG,"PROTECTION TRIPPED")==0&&count_in(GUARD_LOG,"part off for this boot")==1,"no trip line when the deciding process did not finish (that is a missing decision, not a trip)");
    }

    /* beta.43: a start that did not stay up counts only with a crash file from that boot */
    {
        #define CORE_NAV DCC_BOOT_CORE_DIR "NavigationServer.core"
        #define CORE_OTHER DCC_BOOT_CORE_DIR "SpeechManager.core"
        unsigned n;
        out("beta.43: quiet ends are taken back, crashes count\n");
        /* 30 short starts in a row, nothing crashed: the first 9 are taken back, then they count; the breaker trips at start 9+12+1 */
        reset_all();fake_time=1000u;put_journal("J1 O 00 - 5483\n");
        for(n=1;n<=40u;n++){new_boot();fake_time+=600u;if(!dcc_guard_start("gate"))break;}
        check(n==DCC_BOOT_TAKE_BACKS+DCC_BOOT_RUNS_OK+1u,"quiet short starts: 9 are taken back, 12 more count, start 22 trips (before: start 13)");
        check(count_in(GUARD_LOG,"PROTECTION TRIPPED")==1,"... and the trip is said once");
        /* the same with an old crash file on the radio (from long before): still quiet */
        reset_all();fake_time=500u;{int fd=open(CORE_NAV,O_WRONLY|O_CREAT|O_TRUNC,0600);write(fd,"x",1);close(fd);}
        fake_time=1000u;put_journal("J1 O 00 - 5483\n");
        new_boot();fake_time+=600u;check(dcc_guard_start("gate")==1&&journal_is('O',1u,'-'),"first start after a confirmed one: counted as open (1)");
        new_boot();fake_time+=600u;check(dcc_guard_start("gate")==1&&journal_is('O',1u,'1'),"old crash file, the start before just ended: taken back, still 1, take-back digit 1");
        check(count_in(GUARD_LOG,"the boot before ended without a crash file: not counted")==1,"... and the log says so");
        /* a crash in that boot: the crash writer leaves a new file; the next start counts it */
        fake_time+=30u;{int fd=open(CORE_NAV,O_WRONLY|O_CREAT|O_TRUNC,0600);write(fd,"y",1);close(fd);}
        new_boot();fake_time+=60u;check(dcc_guard_start("gate")==1&&journal_is('O',2u,'1'),"crash file from the boot before: counted (2), digit unchanged");
        /* a crash in the same second as the journal was written counts too */
        {int fd=open(CORE_NAV,O_WRONLY|O_CREAT|O_TRUNC,0600);write(fd,"z",1);close(fd);}
        new_boot();fake_time+=60u;check(dcc_guard_start("gate")==1&&journal_is('O',3u,'1'),"crash file with the journal's own time stamp: counted (3)");
        /* a crash loop: every boot leaves a new file; 12 run, the 13th trips, nothing is taken back */
        reset_all();fake_time=1000u;put_journal("J1 O 00 - 5483\n");
        for(n=1;n<=40u;n++){new_boot();fake_time+=90u;if(!dcc_guard_start("gate"))break;fake_time+=20u;{int fd=open(DCC_BOOT_CORE_DIR "MediaHandler.core",O_WRONLY|O_CREAT|O_TRUNC,0600);write(fd,"c",1);close(fd);}}
        check(n==DCC_BOOT_RUNS_OK+1u&&journal_is('T',DCC_BOOT_RUNS_OK+1u,'B'),"crash loop with crash files: start 13 trips as before, no take-back");
        /* a crash file of a program that is not one of ours does not count */
        reset_all();fake_time=1000u;put_journal("J1 O 00 - 5483\n");
        new_boot();fake_time+=60u;(void)dcc_guard_start("gate");
        fake_time+=20u;{int fd=open(CORE_OTHER,O_WRONLY|O_CREAT|O_TRUNC,0600);write(fd,"s",1);close(fd);}
        new_boot();fake_time+=60u;check(dcc_guard_start("gate")==1&&journal_is('O',1u,'1'),"crash file of another program: the start before is taken back");
        /* the trial run after an install is unchanged: two starts may run, the third trips, with or without crash files */
        reset_all();fake_time=1000u;
        new_boot();fake_time+=60u;check(dcc_guard_start("gate")==1&&journal_is('P',1u,'-'),"trial: start 1 runs");
        new_boot();fake_time+=60u;check(dcc_guard_start("gate")==1&&journal_is('P',2u,'-'),"trial: start 2 runs, nothing taken back");
        new_boot();fake_time+=60u;check(dcc_guard_start("gate")==0&&journal_is('T',3u,'B'),"trial: start 3 trips as before");
        /* a confirmed boot ends the row: the digit is gone and nine take-backs are free again */
        reset_all();fake_time=1000u;put_journal("J1 O 00 - 5483\n");
        for(n=0;n<5u;n++){new_boot();fake_time+=600u;(void)dcc_guard_start("gate");}
        check(journal_is('O',1u,'4'),"five quiet short starts: 1 open, four taken back");
        fake_now=130000u;check(dcc_boot_confirm()==DCC_BOOT_CONFIRM_DONE&&journal_is('O',0u,'-'),"a boot that stays up: confirmed, digit gone");
        /* the HMI bundle already took the boot back at power-off: nothing is taken back twice */
        reset_all();fake_time=1000u;put_journal("J1 O 00 1 54A1\n");
        { struct dcc_boot_record w;char t[DCC_BOOT_RECORD+1];w.phase='O';w.boots=0;w.reason='1';dcc_boot_format(t,&w);put_journal(t); }
        new_boot();fake_time+=600u;check(dcc_guard_start("gate")==1&&journal_is('O',1u,'1'),"taken back by the HMI bundle before: this start is 1, the digit stays 1");
        /* a tripped journal stays tripped whatever the files say */
        reset_all();fake_time=1000u;{ struct dcc_boot_record w;char t[DCC_BOOT_RECORD+1];w.phase='T';w.boots=13;w.reason='B';dcc_boot_format(t,&w);put_journal(t); }
        new_boot();fake_time+=600u;check(dcc_guard_start("gate")==0&&journal_is('T',13u,'B'),"tripped stays tripped");
        /* no file times (fstat fails): every unconfirmed start counts, as before */
        reset_all();put_journal("J1 O 00 - 5483\n");
        for(n=1;n<=40u;n++){new_boot();if(!dcc_guard_start("gate"))break;}
        check(n==DCC_BOOT_RUNS_OK+1u,"no file times: the rule of before (start 13 trips)");
    }

    /* beta.51: a confirmed boot clears the take-back digit */
    {
        #define T0 1800000000u
        unsigned n;
        struct dcc_boot_record w;char t[DCC_BOOT_RECORD+1];
        out("beta.51: the digit after a confirmed boot\n");
        /* the digit after a confirmed boot: the HMI bundle took this boot back (O 00 1), then it stayed up: the confirmation clears the digit */
        reset_all();fake_time=T0;put_journal("J1 O 00 - 5483\n");
        new_boot();fake_time+=60u;(void)dcc_guard_start("gate");
        w.phase='O';w.boots=0;w.reason='1';dcc_boot_format(t,&w);put_journal(t);
        fake_now=130000u;check(dcc_boot_confirm()==DCC_BOOT_CONFIRM_DONE&&journal_is('O',0u,'-'),"taken back and then stayed up: the confirmation writes O 00 - (digit gone)");
        check(dcc_boot_confirm()==DCC_BOOT_CONFIRM_DONE&&journal_is('O',0u,'-'),"... and a second confirmation changes nothing");
        /* nine drives, each taken back at 15 s by the HMI bundle and then confirmed: the digit never grows (before beta.51 it reached 9 and stayed) */
        reset_all();fake_time=T0;put_journal("J1 O 00 - 5483\n");
        for(n=0;n<9u;n++){
            struct dcc_boot_record have;
            new_boot();fake_time+=40u;(void)dcc_guard_start("gate");
            (void)dcc_boot_read(&have);have.boots--;have.reason=(char)(have.reason>='1'&&have.reason<='9'?have.reason+1:'1');dcc_boot_format(t,&have);put_journal(t);
            (void)dcc_boot_confirm();
        }
        check(journal_is('O',0u,'-'),"nine drives taken back and confirmed: the journal is clean, no digit left");
        /* and the nine take-backs are whole again after it: 22 quiet short starts are needed to trip, as written for beta.43 */
        for(n=1;n<=40u;n++){new_boot();fake_time+=60u;if(!dcc_guard_start("gate"))break;}
        check(n==DCC_BOOT_TAKE_BACKS+DCC_BOOT_RUNS_OK+1u,"after those nine drives: start 22 of a quiet row trips (with the old digit 9 it was start 13)");
        /* long pauses between the starts change nothing (no rule about rests): start 22 trips */
        reset_all();fake_time=T0;put_journal("J1 O 00 - 5483\n");
        for(n=1;n<=40u;n++){new_boot();fake_time+=630u;if(!dcc_guard_start("gate"))break;}
        check(n==DCC_BOOT_TAKE_BACKS+DCC_BOOT_RUNS_OK+1u,"wake-ups 10.5 minutes apart: start 22 trips, as with beta.43");
    }

    out(failures?"=== FAILED\n":"=== ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
