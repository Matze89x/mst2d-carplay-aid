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
struct ffile{char name[96];char data[4096];long size;int used;};
static struct ffile files[24];
static struct{int file;long pos;int open;}fds[8];
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int starts(const char *s,const char *p){while(*p){if(*s++!=*p++)return 0;}return 1;}
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}

static int persistence_writable=1;   /* 0: the journal directory refuses to create or change anything */
static int fsync_calls,delay_ms,fsync_fails;
static int fake_self=1,fake_has_open=1,fake_has_symbol=1,fake_no_airplay;   /* what dlopen(NULL)/dlsym answer */
static int is_journal(const char *p){return same(p,DCC_BOOT_JOURNAL);}
int open(const char *path,int flags,...){
    int f=-1,i;
    for(i=0;i<24;i++)if(files[i].used&&same(files[i].name,path))f=i;
    if(is_journal(path)&&!persistence_writable&&((flags&O_CREAT)||(flags&O_TRUNC)||(flags&O_WRONLY)))return -1;
    if(f>=0&&(flags&O_CREAT)&&(flags&O_EXCL))return -1;
    if(f<0){
        if(!(flags&O_CREAT))return -1;
        for(i=0;i<24;i++)if(!files[i].used){f=i;files[i].used=1;files[i].size=0;{int k=0;for(;path[k]&&k<95;k++)files[i].name[k]=path[k];files[i].name[k]=0;}break;}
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
    if(left<=0)return 0;if((long)n<left)left=(long)n;memcpy(b,f->data+fds[fd].pos,(size_t)left);fds[fd].pos+=left;return left;}
int fsync(int fd){(void)fd;fsync_calls++;return fsync_fails?-1:0;}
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
    dcc_boot_cached=-1;dcc_boot_confirmed=0;
}
/* another of our processes in the same boot: only its own memory is new */
static void new_process(void){dcc_boot_cached=-1;dcc_boot_confirmed=0;}
static void reset_all(void){for(int i=0;i<24;i++)files[i].used=0;dcc_boot_cached=-1;dcc_boot_confirmed=0;persistence_writable=1;fsync_fails=0;fake_self=fake_has_open=fake_has_symbol=1;fake_no_airplay=0;}

static int journal_is(char phase,unsigned boots,char reason){
    struct dcc_boot_record r,w;char text[DCC_BOOT_RECORD+1];
    w.phase=phase;w.boots=boots;w.reason=reason;dcc_boot_format(text,&w);
    return content_is(DCC_BOOT_JOURNAL,text)&&dcc_boot_read(&r)==1&&r.phase==phase&&r.boots==boots&&r.reason==reason;
}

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

    /* confirmed boot: counter back to 0, then three unconfirmed boots may run and the fourth trips */
    dcc_boot_confirm();
    check(journal_is('O',0,'-')&&dcc_boot_confirmed,"confirm: phase O, 0 boots");
    dcc_boot_confirmed=0;dcc_boot_confirm();
    check(journal_is('O',0,'-')&&dcc_boot_confirmed,"confirm is idempotent");
    for(i=1;i<=3;i++){
        new_boot();
        check(dcc_guard_start("gate")==1&&journal_is('O',(unsigned)i,'-'),"confirmed install: unconfirmed boot runs");
    }
    new_boot();
    check(dcc_guard_start("gate")==0&&journal_is('T',4,'B'),"confirmed install: 4th unconfirmed boot in a row trips");

    /* a confirmation in between resets the count */
    reset_all();
    put_journal("J1 O 03 - B1A0\n");
    check(dcc_guard_start("gate")==0&&journal_is('T',4,'B'),"3 unconfirmed boots before: this one is the 4th and trips");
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

    out(failures?"=== FAILED\n":"=== ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
