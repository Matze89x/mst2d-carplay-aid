/* Host test (freestanding) for include/dcc_ap.h with a fake file system: journal format and check value, the level rules (start level, promotion,
 * strikes, drop, cap, off), the judgement of a connection, a restart that finds an open attempt, a damaged or unwritable journal, the persistent
 * log (line format, flush, rotation, hard limit). */
#include "dcc_ap.h"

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
#if defined(__aarch64__)
/* __sync_lock_test_and_set of dcc_ap.h becomes a call of this compiler-runtime helper on aarch64 (the radio's ARMv7 code has it inline); the test has no runtime library */
unsigned __aarch64_swp4_acq_rel(unsigned value,volatile unsigned *address){
    unsigned old,failed;
    do{__asm__ volatile("ldaxr %w0, [%2]\n stlxr %w1, %w3, [%2]":"=&r"(old),"=&r"(failed):"r"(address),"r"(value):"memory");}while(failed);
    return old;
}
#endif
static void out(const char *s){size_t n=0;while(s[n])n++;sys3(SYS_write,1,(long)s,(long)n);}
static void out_num(long v){char b[24];int n=0;if(v<0){out("-");v=-v;}if(!v)b[n++]='0';while(v){b[n++]=(char)('0'+v%10);v/=10;}{char r[24];int i;for(i=0;i<n;i++)r[i]=b[n-1-i];r[n]=0;out(r);}}
struct ffile{char name[96];char data[16384];long size;int used;};
static struct ffile files[8];
static struct{int file;long pos;int open;}fds[8];
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
void *dlsym(void *h,const char *s){(void)h;(void)s;return NULL;}   /* dcc_stage_ms() is never called here */

static int persistence_writable=1,rename_works=1;
static int fsync_calls,fsync_fails;
static unsigned delay_total;
int delay(unsigned ms){delay_total+=ms;return 0;}
static int is_ours(const char *p){return same(p,DCC_AP_JOURNAL)||same(p,DCC_AP_LOG)||same(p,DCC_AP_LOG_OLD);}
int open(const char *path,int flags,...){
    int f=-1,i;
    for(i=0;i<8;i++)if(files[i].used&&same(files[i].name,path))f=i;
    if(is_ours(path)&&!persistence_writable&&((flags&O_CREAT)||(flags&O_TRUNC)||(flags&O_WRONLY)))return -1;
    if(f<0){
        if(!(flags&O_CREAT))return -1;
        for(i=0;i<8;i++)if(!files[i].used){f=i;files[i].used=1;files[i].size=0;{int k=0;for(;path[k]&&k<95;k++)files[i].name[k]=path[k];files[i].name[k]=0;}break;}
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
int fstat(int fd,void *p){(void)fd;(void)p;return -1;}   /* no file times here: the boot breaker counts as before beta.43 */
int rename(const char *from,const char *to){
    int i,a=-1,b=-1;
    if(!rename_works)return -1;
    for(i=0;i<8;i++){if(files[i].used&&same(files[i].name,from))a=i;if(files[i].used&&same(files[i].name,to))b=i;}
    if(a<0)return -1;
    if(b>=0)files[b].used=0;
    {int k=0;for(;to[k]&&k<95;k++)files[a].name[k]=to[k];files[a].name[k]=0;}
    return 0;
}

static int failures;
static void check(int ok,const char *what){out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok)failures++;}
static struct ffile *file_of(const char *n){for(int i=0;i<8;i++)if(files[i].used&&same(files[i].name,n))return &files[i];return NULL;}
static void put_journal(const char *text){int fd=open(DCC_AP_JOURNAL,O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd>=0){write(fd,text,strlen(text));close(fd);}}
static void reset_all(void){for(int i=0;i<8;i++)files[i].used=0;persistence_writable=1;rename_works=1;fsync_calls=0;fsync_fails=0;}
static int count_lines(const char *n){struct ffile *f=file_of(n);int c=0;if(f)for(long i=0;i<f->size;i++)if(f->data[i]=='\n')c++;return c;}
static int log_has(const char *n,const char *text){
    struct ffile *f=file_of(n);long tl=(long)strlen(text);
    if(!f)return 0;
    for(long i=0;i+tl<=f->size;i++){long k=0;while(k<tl&&f->data[i+k]==text[k])k++;if(k==tl)return 1;}
    return 0;
}
static int is_text(const char *a,const char *b){return a&&same(a,b);}
static int st(const struct dcc_ap_state *s,char level,char cap,unsigned strikes,unsigned open,unsigned starts){
    return s->level==level&&s->cap==cap&&s->strikes==strikes&&s->open==open&&s->starts==starts;
}

/* a whole attempt as the hook runs it: the process starts, a connection begins (journal says "open"), then it ends with a verdict */
static void process_start(struct dcc_ap_state *s){
    int rc=dcc_ap_load(s);
    if(rc!=1)dcc_ap_fresh(s);
    (void)dcc_ap_start(s);
    (void)dcc_ap_store(s);
}
static void connection(struct dcc_ap_state *s,uint32_t seconds){
    dcc_ap_begin(s);(void)dcc_ap_store(s);
    if(dcc_ap_judge(1000u,1000u+seconds*1000u,1)==1)(void)dcc_ap_good(s);else (void)dcc_ap_bad(s);
    (void)dcc_ap_store(s);
}

void test_main(void){
    struct dcc_ap_state s,t;
    char rec[DCC_AP_RECORD+1];
    unsigned i;

    /* format: 19 bytes, round trip, every position matters */
    dcc_ap_fresh(&s);
    check(dcc_ap_format(rec,&s)==DCC_AP_RECORD&&strlen(rec)==DCC_AP_RECORD&&rec[18]=='\n',"record: 19 bytes ending in a newline");
    check(rec[0]=='A'&&rec[1]=='1'&&rec[3]=='0'&&rec[5]=='3'&&rec[7]=='0'&&rec[9]=='0',"fresh state: format tag A1, level 0 (only watching), cap 3, no strikes, nothing open");
    check(dcc_ap_parse(rec,DCC_AP_RECORD,&t)&&st(&t,'0','3',0,0,0),"record: parse gives the same state back");
    /* four fixed records: the same literals are parsed by tools/diagnose.cjs (test/diagnose.test.cjs), so the two check value rules cannot drift apart */
    {static const char *const vec[4]={"A1 0 3 0 0 00 BC38\n","A1 1 3 0 0 07 6FD2\n","A1 X 0 9 1 99 AD07\n","A1 2 2 1 0 12 F1F9\n"};
     static const struct dcc_ap_state want[4]={{'0','3',0,0,0},{'1','3',0,0,7},{'X','0',9,1,99},{'2','2',1,0,12}};
     int k,okv=1;char r2[DCC_AP_RECORD+1];
     for(k=0;k<4;k++){
         dcc_ap_format(r2,&want[k]);
         if(!same(r2,vec[k]))okv=0;
         if(!dcc_ap_parse(vec[k],DCC_AP_RECORD,&t)||!st(&t,want[k].level,want[k].cap,want[k].strikes,want[k].open,want[k].starts))okv=0;
     }
     check(okv,"record: four fixed test vectors are formatted and parsed as written");}
    s.level='X';s.cap='0';s.strikes=9;s.open=1;s.starts=99;
    dcc_ap_format(rec,&s);
    check(dcc_ap_parse(rec,DCC_AP_RECORD,&t)&&st(&t,'X','0',9,1,99),"record: extreme values (off, 9 strikes, open, 99 starts)");
    s.strikes=15;s.starts=250;dcc_ap_format(rec,&s);
    check(dcc_ap_parse(rec,DCC_AP_RECORD,&t)&&t.strikes==9&&t.starts==99,"record: values above the field are limited, not wrapped");
    dcc_ap_fresh(&s);dcc_ap_format(rec,&s);
    for(i=0;i<DCC_AP_RECORD;i++){char keep=rec[i];rec[i]=(char)(keep=='x'?'y':'x');if(dcc_ap_parse(rec,DCC_AP_RECORD,&t))break;rec[i]=keep;}
    check(i==DCC_AP_RECORD,"record: every single changed byte is refused");
    /* every other value at every position, and every length: never accepted, never read out of bounds (the file is read into a 23-byte buffer) */
    {unsigned pos,val,len,k;int accepted=0,lens=0;char good[DCC_AP_RECORD+4],mut[DCC_AP_RECORD+4];
     dcc_ap_fresh(&s);dcc_ap_format(good,&s);
     for(pos=0;pos<DCC_AP_RECORD;pos++)for(val=0;val<256;val++){
         if((char)val==good[pos])continue;
         for(k=0;k<DCC_AP_RECORD;k++)mut[k]=good[k];
         mut[pos]=(char)val;
         if(dcc_ap_parse(mut,DCC_AP_RECORD,&t))accepted++;
     }
     check(accepted==0,"record: all 255 other values at each of the 19 positions are refused");
     for(len=0;len<DCC_AP_RECORD+4;len++)if(dcc_ap_parse(good,len,&t))lens++;
     check(lens==1,"record: of the lengths 0 to 22 only 19 is accepted");}
    dcc_ap_format(rec,&s);
    check(!dcc_ap_parse(rec,DCC_AP_RECORD-1,&t)&&!dcc_ap_parse(rec,DCC_AP_RECORD+1,&t),"record: wrong length refused");
    s.level='3';s.cap='3';dcc_ap_format(rec,&s);
    check(dcc_ap_parse(rec,DCC_AP_RECORD,&t)&&st(&t,'3','3',0,0,0),"record: level 3 is valid");
    s.level='4';dcc_ap_format(rec,&s);
    check(!dcc_ap_parse(rec,DCC_AP_RECORD,&t),"record: level 4 (a valid check value, no such level) is refused");
    dcc_ap_fresh(&s);
    {char bad[DCC_AP_RECORD+1];int k;
     dcc_ap_format(bad,&s);bad[3]='5';k=(int)dcc_ap_check(bad,14u);bad[14]="0123456789ABCDEF"[(k>>12)&15];bad[15]="0123456789ABCDEF"[(k>>8)&15];bad[16]="0123456789ABCDEF"[(k>>4)&15];bad[17]="0123456789ABCDEF"[k&15];
     check(!dcc_ap_parse(bad,DCC_AP_RECORD,&t),"record: an unknown level with a matching check value is refused");}

    /* the journal file: missing, damaged, stored and read back, unwritable */
    reset_all();
    check(dcc_ap_load(&t)==-1,"journal: no file = -1");
    put_journal("garbage\n");
    check(dcc_ap_load(&t)==0,"journal: a damaged file = 0");
    reset_all();
    dcc_ap_fresh(&s);
    check(dcc_ap_store(&s)==1&&dcc_ap_load(&t)==1&&st(&t,'0','3',0,0,0),"journal: stored and read back");
    check(fsync_calls>=1,"journal: flushed with fsync");
    fsync_fails=1;
    check(dcc_ap_store(&s)==0,"journal: a failing fsync is reported");
    fsync_fails=0;persistence_writable=0;
    check(dcc_ap_store(&s)==0,"journal: an unwritable partition is reported");
    persistence_writable=1;

    /* the first start of an install: level 0 (the hooks only watch), nothing open */
    reset_all();
    process_start(&s);
    check(st(&s,'0','3',0,0,1),"first start: level 0, cap 3, starts 1");

    /* a good connection: strikes cleared, one level up for the next connection */
    connection(&s,60);
    check(st(&s,'1','3',0,0,1),"good connection at level 0: promoted to level 1");
    connection(&s,60);
    check(st(&s,'2','3',0,0,1),"good connection at level 1: promoted to level 2");
    connection(&s,60);
    check(st(&s,'3','3',0,0,1),"good connection at level 2: promoted to level 3");
    connection(&s,60);
    check(st(&s,'3','3',0,0,1),"good connection at level 3: stays at 3");
    connection(&s,5);
    check(st(&s,'3','3',1,0,1),"short connection at level 3: one strike");
    connection(&s,5);
    check(st(&s,'2','2',0,0,1),"second short connection at level 3: level 2 and the cap 2 (level 3 is not tried again)");
    connection(&s,60);
    check(st(&s,'2','2',5,0,1),"good connection at level 2 with cap 2: stays at 2, counted");
    for(i=0;i<4;i++)connection(&s,60);
    check(st(&s,'2','2',9,0,1),"five good ones at the lowered cap: still 2");
    connection(&s,60);
    check(st(&s,'3','3',1,0,1),"the sixth: level 3 is tried again, on probation");
    connection(&s,5);
    check(st(&s,'2','2',0,0,1),"one short connection there: straight back to 2");
    for(i=0;i<3;i++)connection(&s,60);
    connection(&s,5);
    check(st(&s,'2','2',1,0,1),"a short one ends the count of the good ones and is one strike");
    connection(&s,60);
    check(st(&s,'2','2',5,0,1),"and the count begins again");
    connection(&s,5);connection(&s,5);
    check(st(&s,'1','1',0,0,1),"two short ones in a row: down again");
    for(i=0;i<6;i++)connection(&s,60);
    check(st(&s,'2','2',1,0,1),"six good ones: one level up");
    for(i=0;i<6;i++)connection(&s,60);
    check(st(&s,'3','3',1,0,1),"six more: the top");
    connection(&s,60);
    check(st(&s,'3','3',0,0,1),"a good one at the top: no strike left, as after an installation");
    for(i=0;i<2;i++)connection(&s,5);
    for(i=0;i<3;i++)connection(&s,60);
    dcc_ap_begin(&s);(void)dcc_ap_store(&s);process_start(&s);
    check(st(&s,'2','2',1,0,2),"power gone in the first seconds of a connection: one strike, the count is over");

    /* a connection that the phone ended after 5 seconds: one strike, level unchanged; the second one takes the level down */
    reset_all();process_start(&s);
    connection(&s,60);   /* level 0 -> 1 */
    connection(&s,5);
    check(st(&s,'1','3',1,0,1),"short connection at level 1: one strike, still level 1");
    connection(&s,5);
    check(st(&s,'0','0',0,0,1),"second short connection in a row: level 0, cap 0, strikes start again");
    connection(&s,300);
    check(st(&s,'0','0',5,0,1),"good connection at level 0 with cap 0: stays at 0 (counted)");
    connection(&s,5);connection(&s,5);
    check(st(&s,'X','0',0,0,1),"two short connections at level 0: off");
    connection(&s,300);
    check(s.level=='X',"off stays off, even after a long connection");

    /* the very first connections of an install: level 0 is the first level, two short ones in a row switch the hooks off */
    reset_all();process_start(&s);
    connection(&s,5);
    check(st(&s,'0','3',1,0,1),"first connection of an install ends after 5 s: one strike, still level 0");
    connection(&s,5);
    check(st(&s,'X','0',0,0,1),"second short one at level 0: off");

    /* a good connection between two short ones clears the strike */
    reset_all();process_start(&s);
    connection(&s,5);connection(&s,60);connection(&s,5);
    check(st(&s,'1','3',1,0,1),"short, good, short: the good one cleared the strike (and went up), one strike now");

    /* the verdict itself */
    check(dcc_ap_judge(0,DCC_AP_STABLE_MS,0)==1&&dcc_ap_judge(0,DCC_AP_STABLE_MS,1)==1,"verdict: exactly the stable time is good, ended or not");
    check(dcc_ap_judge(0,DCC_AP_STABLE_MS-1,1)==0,"verdict: one millisecond less, ended = bad");
    check(dcc_ap_judge(0,DCC_AP_STABLE_MS-1,0)==-1,"verdict: still running and not long enough = not decidable yet");
    check(dcc_ap_judge(4000000000u,4000000000u+20000u,1)==1&&dcc_ap_judge(4294960000u,10000u,1)==1,"verdict: times near the wrap of 32 bits");

    /* a process that finds an open attempt: crash / reset / power off in the first seconds */
    reset_all();process_start(&s);
    dcc_ap_begin(&s);(void)dcc_ap_store(&s);   /* ... and the process is gone */
    process_start(&s);
    check(st(&s,'0','3',1,0,2),"open attempt found at the next start: one strike, starts 2");
    dcc_ap_begin(&s);(void)dcc_ap_store(&s);
    process_start(&s);
    check(st(&s,'X','0',0,0,3),"two unfinished attempts in a row at level 0: off");
    process_start(&s);
    check(st(&s,'X','0',0,0,4),"off: later starts only count");
    reset_all();process_start(&s);connection(&s,60);   /* level 1 */
    dcc_ap_begin(&s);(void)dcc_ap_store(&s);process_start(&s);dcc_ap_begin(&s);(void)dcc_ap_store(&s);process_start(&s);
    check(st(&s,'0','0',0,0,3),"two unfinished attempts in a row at level 1: level 0");
    dcc_ap_begin(&s);(void)dcc_ap_store(&s);process_start(&s);dcc_ap_begin(&s);(void)dcc_ap_store(&s);process_start(&s);
    check(st(&s,'X','0',0,0,5),"two more unfinished attempts at level 0: off");
    {unsigned r;
     reset_all();process_start(&s);dcc_ap_begin(&s);(void)dcc_ap_store(&s);dcc_ap_load(&s);r=dcc_ap_start(&s);
     check(r==1,"start result: bit 0 = an open attempt was found, bit 1 not set for the first strike");
     dcc_ap_begin(&s);r=dcc_ap_start(&s);
     check(r==3,"start result: bits 0 and 1 for the strike that takes the level down");
     r=dcc_ap_start(&s);
     check(r==0,"start result: nothing open, nothing to report");}

    /* a start counter wraps at 100 */
    reset_all();dcc_ap_fresh(&s);s.starts=99;(void)dcc_ap_start(&s);
    check(s.starts==0,"starts: 99 -> 0");

    /* a damaged or missing journal begins afresh (level 0, only watching), never at a higher level by accident */
    reset_all();put_journal("A1 X 0 0 0 05 0000\n");
    process_start(&s);
    check(st(&s,'0','3',0,0,1),"damaged journal (check value wrong): fresh state, level 0");
    reset_all();
    process_start(&s);
    check(st(&s,'0','3',0,0,1)&&file_of(DCC_AP_JOURNAL),"missing journal: fresh state, written at once");

    /* an unwritable partition: the store says no (the hook then stays at level 0 and records nothing) */
    reset_all();persistence_writable=0;
    dcc_ap_fresh(&s);(void)dcc_ap_start(&s);
    check(dcc_ap_store(&s)==0,"unwritable partition: the start cannot be stored");
    persistence_writable=1;

    /* the persistent log */
    reset_all();
    dcc_ap_fresh(&s);s.starts=7;
    dcc_ap_log(&s,123456,"phone asked /info",1,42,1);
    check(log_has(DCC_AP_LOG,"s7 t=123456 L0 phone asked /info 42\n"),"log: line format  s<starts> t=<ms> L<level> <text> <number>");
    dcc_ap_log(&s,0,"start",0,0,0);
    check(log_has(DCC_AP_LOG,"s7 t=0 L0 start\n")&&count_lines(DCC_AP_LOG)==2,"log: a line without a number, appended");
    {int before=fsync_calls;dcc_ap_log(&s,1,"x",0,0,1);check(fsync_calls==before+1,"log: sync = 1 flushes");
     before=fsync_calls;dcc_ap_log(&s,1,"x",0,0,0);check(fsync_calls==before,"log: sync = 0 does not");}
    {char big[400];int k;for(k=0;k<399;k++)big[k]='a';big[399]=0;
     reset_all();dcc_ap_log(&s,5,big,1,4294967295u,0);
     {struct ffile *f=file_of(DCC_AP_LOG);
      check(f&&f->size<=200&&f->data[f->size-1]=='\n',"log: a very long text is cut, the line still ends in a newline");
      check(f&&f->size>=2&&f->data[f->size-2]!='\n',"log: the cut line is one line");}}
    /* rotation */
    reset_all();
    for(i=0;i<40;i++)dcc_ap_log(&s,i,"fill the file with events of an earlier run, one line after another",1,i,0);
    dcc_ap_log_rotate();
    check(!file_of(DCC_AP_LOG_OLD)&&file_of(DCC_AP_LOG)&&file_of(DCC_AP_LOG)->size>0&&file_of(DCC_AP_LOG)->size<=DCC_AP_LOG_LIMIT,"rotation: a log below the limit stays");
    for(i=0;i<80;i++)dcc_ap_log(&s,i,"fill the file with events of an earlier run, one line after another",1,i,0);
    {long size=file_of(DCC_AP_LOG)->size;
     dcc_ap_log_rotate();
     check(size>DCC_AP_LOG_LIMIT&&file_of(DCC_AP_LOG_OLD)&&file_of(DCC_AP_LOG_OLD)->size==size&&!file_of(DCC_AP_LOG),"rotation: a log above the limit is moved to .1");}
    dcc_ap_log(&s,1,"first line of the new file",0,0,0);
    check(file_of(DCC_AP_LOG)&&file_of(DCC_AP_LOG)->size<100,"rotation: the next line starts a new file");
    for(i=0;i<80;i++)dcc_ap_log(&s,i,"fill the file with events of an earlier run, one line after another",1,i,0);
    dcc_ap_log_rotate();
    check(file_of(DCC_AP_LOG_OLD)&&!file_of(DCC_AP_LOG),"rotation: a second one replaces the older .1");
    reset_all();rename_works=0;
    for(i=0;i<120;i++)dcc_ap_log(&s,i,"fill the file with events of an earlier run, one line after another",1,i,0);
    dcc_ap_log_rotate();
    check(file_of(DCC_AP_LOG)&&file_of(DCC_AP_LOG)->size==0,"rotation without rename: the file is started afresh instead of growing");
    /* the hard limit inside one process */
    reset_all();
    for(i=0;i<400;i++)dcc_ap_log(&s,i,"fill the file with events of an earlier run, one line after another",1,i,0);
    check(file_of(DCC_AP_LOG)&&file_of(DCC_AP_LOG)->size>=DCC_AP_LOG_HARD&&file_of(DCC_AP_LOG)->size<DCC_AP_LOG_HARD+200,"hard limit: no line is written once the file is full");
    check(log_has(DCC_AP_LOG,"t=0 L0 fill")&&!log_has(DCC_AP_LOG,"t=399 "),"hard limit: the early lines are kept, the late ones are not written");
    /* an unwritable partition does not hurt */
    reset_all();persistence_writable=0;
    dcc_ap_log(&s,1,"nowhere to go",0,0,1);
    check(!file_of(DCC_AP_LOG),"unwritable partition: the log call returns quietly");

    /* ---- the part that runs in the hooks: struct dcc_ap_run with a fake clock ---- */
    {
        struct dcc_ap_run R;
        struct dcc_ap_state j;
        int rc;unsigned bits,judged,fl;
        out("-- connections (dcc_ap_run_*)\n");

        reset_all();dcc_ap_run_init(&R);
        check(R.level=='X'&&!dcc_ap_run_acts(&R)&&!dcc_ap_run_sender(&R),"run: before the first connection nothing acts");
        check(dcc_ap_run_start(&R,&rc,&bits)==1&&rc==-1&&R.ok&&R.st.starts==1&&R.st.level=='0',"run: first start of an install: hooks may be installed, no journal read, level 0");
        check(dcc_ap_run_judge(&R,5000)==0&&dcc_ap_run_end(&R,5000)==0,"run: judging or ending without a connection does nothing");
        check(dcc_ap_run_begin(&R,1000,&judged)==1&&judged==0&&R.level=='0'&&R.begins==1,"run: the first hook of a connection begins it at level 0");
        check(!dcc_ap_run_acts(&R)&&!dcc_ap_run_sender(&R),"run: level 0 changes no answer, the sender stays off");
        check(dcc_ap_load(&j)==1&&j.open==1,"run: the journal says open BEFORE anything is done");
        check(dcc_ap_run_begin(&R,1010,&judged)==0&&R.begins==1,"run: a second hook of the same connection does not begin another attempt");
        check(dcc_ap_run_judge(&R,1000+DCC_AP_STABLE_MS-1)==0&&R.open==1,"run: not old enough yet: not judged");
        fl=dcc_ap_run_judge(&R,1000+DCC_AP_STABLE_MS);
        check(fl==(DCC_AP_GOOD|DCC_AP_UP)&&R.seconds==15&&R.st.level=='1'&&R.level=='0',"run: after 15 s still up: good, level 1 for the NEXT connection, this one stays at 0");
        check(dcc_ap_load(&j)==1&&j.open==0&&j.level=='1'&&j.strikes==0,"run: the journal says closed, level 1");
        check(dcc_ap_run_end(&R,1000+40000)==0,"run: the TearDown after a judgement adds nothing");
        check(dcc_ap_run_begin(&R,100000,&judged)==1&&R.level=='1'&&dcc_ap_run_acts(&R)&&!dcc_ap_run_sender(&R)&&R.begins==2,"run: the next connection runs at level 1: answers change, the sender stays off");
        check(dcc_ap_run_judge(&R,100000+20000)==(DCC_AP_GOOD|DCC_AP_UP)&&R.st.level=='2',"run: level 1 stable: level 2 next");
        check(dcc_ap_run_end(&R,100000+25000)==0&&dcc_ap_run_begin(&R,200000,&judged)==1&&R.level=='2'&&dcc_ap_run_sender(&R),"run: level 2 runs, the sender may send");
        check(dcc_ap_run_judge(&R,200000+20000)==(DCC_AP_GOOD|DCC_AP_UP)&&R.st.level=='3',"run: level 2 stable: level 3 next");
        check(dcc_ap_run_end(&R,200000+25000)==0&&dcc_ap_run_begin(&R,300000,&judged)==1&&R.level=='3'&&dcc_ap_run_sender(&R),"run: level 3 runs, the sender may send");
        check(dcc_ap_run_end(&R,300000+3000)==DCC_AP_BAD&&R.st.strikes==1&&R.st.level=='3',"run: level 3 ended after 3 s: bad, one strike");
        check(dcc_ap_run_begin(&R,400000,&judged)==1&&dcc_ap_run_end(&R,400000+2000)==(DCC_AP_BAD|DCC_AP_DOWN)&&R.st.level=='2'&&R.st.cap=='2',"run: a second bad one: level 2 next, level 3 is not tried again");

        /* a short connection at level 0 ends well after a bad one */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        check(dcc_ap_run_end(&R,6000)==DCC_AP_BAD&&R.st.strikes==1&&R.st.level=='0',"run: the phone ended it after 5 s: bad, one strike, level stays");
        (void)dcc_ap_run_begin(&R,10000,&judged);
        check(dcc_ap_run_end(&R,10000+DCC_AP_STABLE_MS+500)==(DCC_AP_GOOD|DCC_AP_UP)&&R.st.strikes==0&&R.st.level=='1',"run: a connection that ended after more than 15 s: good, the strike is cleared");

        /* the watch thread's view: still connected, long enough */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        check(dcc_ap_run_judge(&R,8000)==0,"run: watch tick after 7 s: nothing yet");
        check(dcc_ap_run_judge(&R,16500)==(DCC_AP_GOOD|DCC_AP_UP),"run: watch tick after 15.5 s: good");
        check(dcc_ap_run_judge(&R,17500)==0,"run: the next tick finds nothing open");

        /* a TearDown that could not judge (another thread holds the lock): the next connection judges the old attempt first */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        R.lock=1;
        check(dcc_ap_run_end(&R,4000)==0&&R.open==1&&R.done==1&&R.begun==0,"run: TearDown while another thread judges: left open, the connection is released");
        R.lock=0;
        check(dcc_ap_run_begin(&R,9000,&judged)==1&&judged==DCC_AP_BAD&&R.st.strikes==1&&R.open==1&&R.start_ms==9000,"run: the next connection judges the old one as bad (3 s) and begins afresh");

        /* a hook that comes second waits for the first one's result (here: ready is already set) */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        delay_total=0;
        check(dcc_ap_run_begin(&R,1001,&judged)==0&&delay_total==0,"run: a second hook does not wait when the first one is done");
        R.ready=0;delay_total=0;
        check(dcc_ap_run_begin(&R,1002,&judged)==0&&delay_total==500,"run: a second hook waits at most half a second for a first one that does not finish");

        /* the journal cannot be written at the start of a connection: stock answers only, no record */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        persistence_writable=0;
        check(dcc_ap_run_begin(&R,1000,&judged)==1&&R.level=='0'&&!R.ok&&R.open==0&&R.store_fail==1&&!dcc_ap_run_acts(&R),"run: journal not writable at the connection: level 0, nothing changes, nothing recorded");
        check(dcc_ap_run_end(&R,2000)==0,"run: a connection without an attempt ends quietly");
        persistence_writable=1;
        check(dcc_ap_run_begin(&R,3000,&judged)==1&&R.level=='0',"run: once the journal failed, this process stays at level 0");

        /* the journal cannot be written when the verdict falls */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        persistence_writable=0;
        fl=dcc_ap_run_judge(&R,1000+DCC_AP_STABLE_MS);
        check((fl&DCC_AP_STORE_FAILED)&&(fl&DCC_AP_GOOD)&&!R.ok&&R.open==0,"run: verdict reached, journal not writable: reported, no more records");
        persistence_writable=1;

        /* no journal at the start: the hooks may be installed, every connection runs at level 0 */
        reset_all();dcc_ap_run_init(&R);persistence_writable=0;
        check(dcc_ap_run_start(&R,&rc,&bits)==0&&!R.ok&&R.store_fail==1,"run: no usable journal at the start: the hooks are not installed (stock CarPlay), nothing could limit a bad level");
        check(dcc_ap_run_begin(&R,1000,&judged)==1&&R.level=='0'&&!dcc_ap_run_acts(&R),"run: ... and should a hook run anyway, it changes nothing");
        persistence_writable=1;

        /* the journal says off: the hooks are not installed */
        reset_all();dcc_ap_run_init(&R);
        dcc_ap_fresh(&j);j.level='X';j.cap='0';(void)dcc_ap_store(&j);
        check(dcc_ap_run_start(&R,&rc,&bits)==0&&rc==1,"run: journal says off: the hooks are not installed");

        /* a process that dies in the middle of an attempt: the next process counts a strike */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        dcc_ap_run_init(&R);   /* the next process */
        check(dcc_ap_run_start(&R,&rc,&bits)==1&&rc==1&&(bits&1u)&&!(bits&2u)&&R.st.strikes==1&&R.st.starts==2&&R.unfinished==1,"run: a new process finds the open attempt: one strike");
        (void)dcc_ap_run_begin(&R,1000,&judged);
        dcc_ap_run_init(&R);
        check(dcc_ap_run_start(&R,&rc,&bits)==0&&(bits&3u)==3u&&R.st.level=='X',"run: the second unfinished attempt in a row at level 0: the hooks are not installed any more");

        /* the same one level higher: the level goes down by one and the hooks stay installed */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);(void)dcc_ap_run_judge(&R,1000+DCC_AP_STABLE_MS);(void)dcc_ap_run_end(&R,1000+DCC_AP_STABLE_MS+10);
        (void)dcc_ap_run_begin(&R,100000,&judged);   /* level 1 */
        dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        dcc_ap_run_init(&R);
        check(dcc_ap_run_start(&R,&rc,&bits)==1&&(bits&3u)==3u&&R.st.level=='0'&&R.st.cap=='0',"run: two unfinished attempts at level 1: level 0, the hooks stay installed");

        /* level 0: the attempt is recorded too, and two bad ones switch the hooks off for the next start */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);
        check(R.level=='0'&&!dcc_ap_run_acts(&R)&&R.open==1&&dcc_ap_load(&j)==1&&j.open==1,"run: level 0: nothing changes, the attempt is recorded");
        (void)dcc_ap_run_end(&R,2000);
        (void)dcc_ap_run_begin(&R,3000,&judged);
        check(dcc_ap_run_end(&R,4000)==(DCC_AP_BAD|DCC_AP_DOWN)&&R.st.level=='X',"run: two bad connections at level 0: off from the next start");
        (void)dcc_ap_run_begin(&R,5000,&judged);
        check(R.level=='0'||R.level=='X',"run: the running process never raises the level by itself");
        dcc_ap_run_init(&R);
        check(dcc_ap_run_start(&R,&rc,&bits)==0,"run: the next start: off");

        /* times near the wrap of 32 bits */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,4294960000u,&judged);
        check(dcc_ap_run_judge(&R,4294960000u+14000u)==0&&dcc_ap_run_judge(&R,(uint32_t)(4294960000u+16000u))==(DCC_AP_GOOD|DCC_AP_UP),"run: the clock wraps in the middle of a connection: still 16 s");
    }

    /* ---- beta.25: the ladder reaching 'X' is one visible line (PROTECTION TRIPPED), once per event ---- */
    {
        struct dcc_ap_run R;
        int rc,trips;unsigned bits,judged,fl;
        out("-- protection tripped (level X is visible)\n");

        /* the pure decisions */
        dcc_ap_fresh(&s);
        {char lv;int allnull=1;
         for(lv='0';lv<='3';lv++){s.level=lv;if(dcc_ap_trip_start_text(0,&s)||dcc_ap_trip_start_text(3,&s))allnull=0;}
         check(allnull,"trip text: no line at any level 0 to 3, whatever the start bits say");}
        s.level='X';s.cap='0';
        check(is_text(dcc_ap_trip_start_text(0,&s),DCC_AP_TRIP_START_STORED)&&is_text(dcc_ap_trip_start_text(1,&s),DCC_AP_TRIP_START_STORED),"trip text at the start: level X from an earlier connection (also with one strike counted now)");
        check(is_text(dcc_ap_trip_start_text(3,&s),DCC_AP_TRIP_START_OPEN)&&is_text(dcc_ap_trip_start_text(2,&s),DCC_AP_TRIP_START_OPEN),"trip text at the start: the strike of THIS start took the level down to X");
        check(dcc_ap_tripped_by(DCC_AP_BAD|DCC_AP_DOWN,&s)&&dcc_ap_tripped_by(DCC_AP_DOWN,&s),"tripped_by: a judgement that lowered the level to X");
        check(!dcc_ap_tripped_by(DCC_AP_BAD,&s)&&!dcc_ap_tripped_by(DCC_AP_GOOD,&s)&&!dcc_ap_tripped_by(0,&s)&&!dcc_ap_tripped_by(DCC_AP_UP,&s),"tripped_by: a judgement that did not lower anything is not a trip, also while the level is X");
        s.level='2';
        check(!dcc_ap_tripped_by(DCC_AP_BAD|DCC_AP_DOWN,&s),"tripped_by: lowering to level 2 is not a trip");
        s.level='0';
        check(!dcc_ap_tripped_by(DCC_AP_BAD|DCC_AP_DOWN,&s),"tripped_by: lowering to level 0 is not a trip either (only X switches the hooks off)");

        /* the texts are recognisable and fit one line of the log with the longest prefix */
        {static const char *const text[3]={DCC_AP_TRIP_DOWN,DCC_AP_TRIP_START_OPEN,DCC_AP_TRIP_START_STORED};
         int k,okt=1,okl=1;
         s.level='X';s.starts=99;
         for(k=0;k<3;k++){
             struct ffile *f;
             reset_all();
             {const char *w="PROTECTION TRIPPED: ";int q;for(q=0;w[q];q++)if(text[k][q]!=w[q])okt=0;}
             dcc_ap_log_trip(&s,4294967295u,text[k],1);
             f=file_of(DCC_AP_LOG);
             if(!f||!log_has(DCC_AP_LOG,text[k])||f->data[f->size-1]!='\n'||count_lines(DCC_AP_LOG)!=1)okl=0;
         }
         check(okt,"trip texts start with PROTECTION TRIPPED: (what tools/diagnose.cjs looks for)");
         check(okl,"trip texts: whole text in one log line even with the longest prefix (s99, 10-digit time, level X)");}

        /* the reserve beyond the hard limit: a full log still takes the trip line, but only a few of them */
        reset_all();dcc_ap_fresh(&s);s.level='X';
        for(i=0;i<400;i++)dcc_ap_log(&s,i,"fill the file with events of an earlier run, one line after another",1,i,0);
        {long full=file_of(DCC_AP_LOG)->size;int before=count_lines(DCC_AP_LOG),k;
         check(full>=DCC_AP_LOG_HARD,"reserve: the log is full for normal lines");
         dcc_ap_log(&s,9,"one more normal line",0,0,0);
         check(count_lines(DCC_AP_LOG)==before,"reserve: a normal line is refused");
         dcc_ap_log_trip(&s,9,DCC_AP_TRIP_DOWN,0);
         check(count_lines(DCC_AP_LOG)==before+1&&log_has(DCC_AP_LOG,"PROTECTION TRIPPED: CarPlay hooks off from the next"),"reserve: the trip line is still written");
         for(k=0;k<20;k++)dcc_ap_log_trip(&s,9,DCC_AP_TRIP_DOWN,0);
         check(file_of(DCC_AP_LOG)->size<DCC_AP_LOG_HARD+DCC_AP_LOG_RESERVE+200,"reserve: the file stays bounded, however many trip lines come");}
        reset_all();dcc_ap_fresh(&s);s.level='X';
        {int before=fsync_calls;dcc_ap_log_trip(&s,1,"x",1);check(fsync_calls==before+1&&count_lines(DCC_AP_LOG)==1,"trip line: sync = 1 flushes");
         before=fsync_calls;dcc_ap_log_trip(&s,1,"x",0);check(fsync_calls==before&&count_lines(DCC_AP_LOG)==2,"trip line: sync = 0 does not flush on its own (the next line with sync = 1 flushes the file)");}
        reset_all();persistence_writable=0;dcc_ap_fresh(&s);
        dcc_ap_log_trip(&s,1,DCC_AP_TRIP_DOWN,1);
        check(!file_of(DCC_AP_LOG),"trip line: an unwritable partition returns quietly");

        /* the whole way, as the hook sees it: two bad connections at level 0 trip exactly once, every later start says it once */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        trips=0;
        (void)dcc_ap_run_begin(&R,1000,&judged);
        fl=dcc_ap_run_end(&R,6000);
        if(dcc_ap_tripped_by(fl,&R.st))trips++;
        check(fl==DCC_AP_BAD&&trips==0,"way to X: the first bad connection at level 0 is no trip");
        (void)dcc_ap_run_begin(&R,10000,&judged);
        fl=dcc_ap_run_end(&R,15000);
        if(dcc_ap_tripped_by(fl,&R.st))trips++;
        check(fl==(DCC_AP_BAD|DCC_AP_DOWN)&&R.st.level=='X'&&trips==1,"way to X: the second one takes it to X: exactly one trip");
        fl=dcc_ap_run_end(&R,16000);
        if(dcc_ap_tripped_by(fl,&R.st))trips++;
        fl=dcc_ap_run_judge(&R,17000);
        if(dcc_ap_tripped_by(fl,&R.st))trips++;
        check(trips==1,"way to X: a second TearDown or a watch tick afterwards does not trip again (nothing is judged twice)");
        dcc_ap_run_init(&R);
        check(dcc_ap_run_start(&R,&rc,&bits)==0&&is_text(dcc_ap_trip_start_text(bits,&R.st),DCC_AP_TRIP_START_STORED),"way to X: the next start finds X in the journal and says so (once per process)");
        /* the start that counts the second strike itself */
        reset_all();dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        (void)dcc_ap_run_begin(&R,1000,&judged);dcc_ap_run_init(&R);(void)dcc_ap_run_start(&R,&rc,&bits);
        check(dcc_ap_trip_start_text(bits,&R.st)==NULL,"way to X: one unfinished attempt: no trip yet");
        (void)dcc_ap_run_begin(&R,1000,&judged);dcc_ap_run_init(&R);
        check(dcc_ap_run_start(&R,&rc,&bits)==0&&is_text(dcc_ap_trip_start_text(bits,&R.st),DCC_AP_TRIP_START_OPEN),"way to X: the second unfinished attempt trips at the start, the text names it");
    }

    /* beta.26: the hooks do not wait for the flash. With defer = 1 the journal is written and read back in the hook as before (the "open" mark is in the file, so a new
     * process finds it), the fsync is owed and done by dcc_ap_run_flush() from another thread; with defer = 0 everything is as it was. */
    {
        struct dcc_ap_run D;
        unsigned judged2=0,bits2=0,fl2;
        int rc2=0,before;
        struct dcc_ap_state j;
        reset_all();dcc_ap_run_init(&D);
        check(D.defer==0&&D.sync_due==0,"deferred flush: off after init (the process start and the host tests above run as before)");
        (void)dcc_ap_run_start(&D,&rc2,&bits2);
        before=fsync_calls;
        (void)dcc_ap_run_begin(&D,1000,&judged2);
        check(fsync_calls>before&&D.sync_due==0&&D.open,"defer = 0: begin flushes at once, nothing owed (unchanged)");
        (void)dcc_ap_run_end(&D,2000);

        reset_all();dcc_ap_run_init(&D);(void)dcc_ap_run_start(&D,&rc2,&bits2);D.defer=1;
        before=fsync_calls;
        check(dcc_ap_run_begin(&D,1000,&judged2)==1&&D.open&&D.ok,"defer = 1: the connection begins");
        check(fsync_calls==before,"defer = 1: begin does NOT call fsync (the stack thread does not wait for the flash)");
        check(D.sync_due==1,"defer = 1: the flush is owed");
        check(dcc_ap_load(&j)==1&&j.open==1&&j.level==D.st.level,"defer = 1: the journal in the file already says open (a crash of the process cannot lose it)");
        check(dcc_ap_run_flush(&D)==1&&fsync_calls==before+1&&D.sync_due==0,"flush: one fsync of the journal, nothing owed afterwards");
        check(dcc_ap_run_flush(&D)==0&&fsync_calls==before+1,"flush: nothing owed = nothing done");
        /* a new process after a crash in the first seconds finds the open attempt although no flush ran */
        {struct dcc_ap_run N;dcc_ap_run_init(&N);(void)dcc_ap_run_start(&N,&rc2,&bits2);
         check((bits2&1u)&&N.unfinished==1&&N.st.strikes==1,"defer = 1: a process that starts after a crash finds the open attempt and counts the strike (the ladder works as before)");}
        /* the verdict */
        reset_all();dcc_ap_run_init(&D);(void)dcc_ap_run_start(&D,&rc2,&bits2);D.defer=1;
        (void)dcc_ap_run_begin(&D,1000,&judged2);(void)dcc_ap_run_flush(&D);
        before=fsync_calls;
        fl2=dcc_ap_run_end(&D,20000);
        check((fl2&DCC_AP_GOOD)&&fsync_calls==before&&D.sync_due==1,"defer = 1: the verdict (good) is stored without fsync, the flush is owed");
        check(dcc_ap_load(&j)==1&&j.open==0&&j.strikes==0,"defer = 1: the journal in the file holds the verdict");
        check(dcc_ap_run_flush(&D)==1&&fsync_calls==before+1,"flush after the verdict");
        reset_all();dcc_ap_run_init(&D);(void)dcc_ap_run_start(&D,&rc2,&bits2);D.defer=1;
        (void)dcc_ap_run_begin(&D,1000,&judged2);(void)dcc_ap_run_flush(&D);
        fl2=dcc_ap_run_end(&D,3000);
        check((fl2&DCC_AP_BAD)&&D.st.strikes==1&&D.sync_due==1,"defer = 1: a bad verdict counts its strike the same way");
        /* a failing flush is the same as a journal that cannot be written: no more levels or records */
        fsync_fails=1;
        check(dcc_ap_run_flush(&D)==-1&&D.ok==0&&D.store_fail==1&&D.sync_due==0,"failing flush: the journal is treated as unusable (ok = 0), counted, not owed again");
        fsync_fails=0;
        /* the write itself fails: as before, level 0 for this connection, nothing owed */
        reset_all();dcc_ap_run_init(&D);(void)dcc_ap_run_start(&D,&rc2,&bits2);D.defer=1;persistence_writable=0;
        (void)dcc_ap_run_begin(&D,1000,&judged2);
        check(D.ok==0&&D.level=='0'&&D.sync_due==0&&!D.open,"defer = 1 and an unwritable partition: this connection runs at level 0, no record, nothing owed (as before)");
        persistence_writable=1;
        /* the plain functions */
        reset_all();dcc_ap_fresh(&s);
        before=fsync_calls;
        check(dcc_ap_store_ex(&s,0)==1&&fsync_calls==before&&dcc_ap_load(&t)==1,"store_ex(sync = 0): written and read back, no fsync");
        check(dcc_ap_store_ex(&s,1)==1&&fsync_calls==before+1,"store_ex(sync = 1) = dcc_ap_store: with fsync");
        {long size=file_of(DCC_AP_JOURNAL)->size;
         check(dcc_ap_sync_file(DCC_AP_JOURNAL)==1&&fsync_calls==before+2&&file_of(DCC_AP_JOURNAL)->size==size&&dcc_ap_load(&t)==1,"sync_file: one fsync, the content is untouched");}
        check(dcc_ap_sync_file("/persistence/no-such-file")==0&&!file_of("/persistence/no-such-file"),"sync_file: a missing file is not created");
        fsync_fails=1;check(dcc_ap_sync_file(DCC_AP_JOURNAL)==0,"sync_file: a failing fsync is reported");fsync_fails=0;
        persistence_writable=0;check(dcc_ap_sync_file(DCC_AP_JOURNAL)==0,"sync_file: an unwritable partition is reported");persistence_writable=1;
    }

    out_num(failures);out(failures?" FAILED\n":" failures: ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
