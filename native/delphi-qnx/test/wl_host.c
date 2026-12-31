/* Host test (freestanding) for include/dcc_wl.h with a fake file system: the name tables (steps, codes, the fixed word list), the journal line
 * (format, parse, limits, buffer bounds), the append helper (nothing without "debug on", the 32 KiB stop, the 16 KiB rotation to .1), the ladder
 * record (24 bytes, check value, damage in every byte), the strike logic with dcc_wl_decide, and the persistence table of the module commands. */
#include "dcc_wl.h"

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
static void out_num(long v){char b[24];int n=0;if(v<0){out("-");v=-v;}if(!v)b[n++]='0';while(v){b[n++]=(char)('0'+v%10);v/=10;}{char r[24];int i;for(i=0;i<n;i++)r[i]=b[n-1-i];r[n]=0;out(r);}}
void *memcpy(void *d,const void *s,size_t n){char *x=d;const char *y=s;while(n--)*x++=*y++;return d;}
void *memset(void *d,int c,size_t n){char *x=d;while(n--)*x++=(char)c;return d;}
int memcmp(const void *a,const void *b,size_t n){const unsigned char *x=a,*y=b;while(n--){if(*x!=*y)return *x-*y;x++;y++;}return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}

/* ---- fake file system: every call is counted, so "nothing happens" can be proven ---- */
#define FILES 6
#define FILE_ROOM 40000
struct ffile{char name[160];char data[FILE_ROOM];long size;int used;};
static struct ffile files[FILES];
static struct{int file;long pos;int open;}fds[8];
static int open_calls,write_calls,rename_calls,fsync_calls,lseek_calls;
static int open_fails,rename_works=1,write_fails;
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
int open(const char *path,int flags,...){
    int f=-1,i;
    open_calls++;
    if(open_fails)return -1;
    for(i=0;i<FILES;i++)if(files[i].used&&same(files[i].name,path))f=i;
    if(f<0){
        if(!(flags&O_CREAT))return -1;
        for(i=0;i<FILES;i++)if(!files[i].used){f=i;files[i].used=1;files[i].size=0;{int k=0;for(;path[k]&&k<159;k++)files[i].name[k]=path[k];files[i].name[k]=0;}break;}
    }
    if(f<0)return -1;
    if(flags&O_TRUNC)files[f].size=0;
    for(i=0;i<8;i++)if(!fds[i].open){fds[i].open=1;fds[i].file=f;fds[i].pos=0;return i;}
    return -1;
}
int close(int fd){fds[fd].open=0;return 0;}
off_t lseek(int fd,off_t off,int w){lseek_calls++;if(w==SEEK_END)fds[fd].pos=files[fds[fd].file].size+off;else fds[fd].pos=off;return fds[fd].pos;}
ssize_t write(int fd,const void *b,size_t n){struct ffile *f=&files[fds[fd].file];
    write_calls++;
    if(write_fails)return -1;
    if(fds[fd].pos+(long)n>(long)sizeof(f->data))return -1;
    memcpy(f->data+fds[fd].pos,b,n);fds[fd].pos+=(long)n;if(fds[fd].pos>f->size)f->size=fds[fd].pos;return (ssize_t)n;}
ssize_t read(int fd,void *b,size_t n){struct ffile *f=&files[fds[fd].file];long left=f->size-fds[fd].pos;
    if(left<=0)return 0;if((long)n<left)left=(long)n;memcpy(b,f->data+fds[fd].pos,(size_t)left);fds[fd].pos+=left;return left;}
int fsync(int fd){(void)fd;fsync_calls++;return 0;}
int rename(const char *from,const char *to){
    int i,a=-1,b=-1;
    rename_calls++;
    if(!rename_works)return -1;
    for(i=0;i<FILES;i++){if(files[i].used&&same(files[i].name,from))a=i;if(files[i].used&&same(files[i].name,to))b=i;}
    if(a<0)return -1;
    if(b>=0)files[b].used=0;
    {int k=0;for(;to[k]&&k<159;k++)files[a].name[k]=to[k];files[a].name[k]=0;}
    return 0;
}

static int failures,checks;
static void check(int ok,const char *what){checks++;out(ok?"  ok   ":"  FAIL ");out(what);out("\n");if(!ok)failures++;}
static struct ffile *file_of(const char *n){int i;for(i=0;i<FILES;i++)if(files[i].used&&same(files[i].name,n))return &files[i];return NULL;}
static int file_count(void){int i,c=0;for(i=0;i<FILES;i++)if(files[i].used)c++;return c;}
static int fd_open_count(void){int i,c=0;for(i=0;i<8;i++)if(fds[i].open)c++;return c;}
static void reset_all(void){int i;for(i=0;i<FILES;i++)files[i].used=0;for(i=0;i<8;i++)fds[i].open=0;
    open_calls=write_calls=rename_calls=fsync_calls=lseek_calls=0;open_fails=0;rename_works=1;write_fails=0;}
static int io_calls(void){return open_calls+write_calls+rename_calls+fsync_calls+lseek_calls;}
static int line_eq(const struct dcc_wl_line *x,const struct dcc_wl_line *y){
    return x->boot==y->boot&&x->attempt==y->attempt&&x->seq==y->seq&&x->ms==y->ms&&x->step==y->step&&x->code==y->code&&x->reason==y->reason&&
           x->n==y->n&&x->a==y->a&&x->b==y->b;
}
static int rec_is(const struct dcc_wl_rec *r,unsigned level,unsigned strikes,unsigned last,unsigned code){
    return r->level==level&&r->strikes==strikes&&r->last==last&&r->code==code;
}
/* every line of a fake file parses; returns the number of lines, -1 when one does not parse or the file does not end with a line end */
static int lines_valid(const char *name,struct dcc_wl_line *last){
    struct ffile *f=file_of(name);long at=0;int count=0;
    if(!f)return -1;
    while(at<f->size){
        long e=at;struct dcc_wl_line l;
        while(e<f->size&&f->data[e]!='\n')e++;
        if(e>=f->size)return -1;
        if(!dcc_wl_line_parse(f->data+at,(unsigned)(e+1-at),&l))return -1;
        if(last)*last=l;
        count++;at=e+1;
    }
    return count;
}
static void ev_apply(struct dcc_wl_rec *r,unsigned step,unsigned code,unsigned *flags){
    struct dcc_wl_event e;unsigned f;e.step=step;e.code=code;f=dcc_wl_rec_apply(r,&e);if(flags)*flags=f;
}
static int may(const struct dcc_wl_rec *r,unsigned step){struct dcc_wl_event e;e.step=step;e.code=DCC_WL_BEGIN;return dcc_wl_decide(r,&e);}
/* one attempt of the chain as the parts run it: every step BEGIN then OK from S01 up, and at fail_step the given code; stops where decide says no.
 * Returns the step it stopped at (0 = it ran through to S22). */
static unsigned attempt(struct dcc_wl_rec *r,unsigned fail_step,unsigned fail_code){
    unsigned s;
    for(s=1;s<=DCC_WL_LEVEL_MAX;s++){
        if(!may(r,s))return s;
        ev_apply(r,s,DCC_WL_BEGIN,NULL);
        if(s==fail_step){ev_apply(r,s,fail_code,NULL);return s;}
        ev_apply(r,s,DCC_WL_OK,NULL);
    }
    return 0;
}

#define RAMF "/tmp/wl-test/journal.txt"
#define LOGF "/tmp/wl-test/wl.log"
#define LOGF_OLD LOGF ".1"

void test_main(void){
    struct dcc_wl_line l,t;
    char buf[DCC_WL_LINE_MAX+32];
    unsigned i,k,n;

    /* ---- group A: name tables ---- */
    {int ok=1,uniq=1,chars=1,back=1;unsigned longest=0;
     for(i=1;i<=DCC_WL_STEP_MAX;i++){const char *s=dcc_wl_step_name(i);
         if(!s||strlen(s)!=3||s[0]!='S'||s[1]!=(char)('0'+i/10)||s[2]!=(char)('0'+i%10))ok=0;
         else if(dcc_wl_step_find(s,3)!=(int)i)back=0;}
     check(ok&&back,"steps: S01..S23 are named by their number and found again by name");
     check(!dcc_wl_step_name(0)&&!dcc_wl_step_name(24)&&dcc_wl_step_find("S00",3)<0&&dcc_wl_step_find("S24",3)<0&&dcc_wl_step_find("S1",2)<0&&dcc_wl_step_find("S011",4)<0,
           "steps: 0, 24 and misspelt names are no step");
     check(DCC_WL_S01==1&&DCC_WL_S05==5&&DCC_WL_S10==10&&DCC_WL_S14==14&&DCC_WL_S18==18&&DCC_WL_S23==23,"steps: the enum values are the step numbers");
     check(dcc_wl_step_stage(1)==0&&dcc_wl_step_stage(4)==0&&dcc_wl_step_stage(5)==1&&dcc_wl_step_stage(9)==1&&dcc_wl_step_stage(10)==2&&dcc_wl_step_stage(13)==2&&
           dcc_wl_step_stage(14)==3&&dcc_wl_step_stage(17)==3&&dcc_wl_step_stage(18)==4&&dcc_wl_step_stage(23)==4&&dcc_wl_step_stage(0)==-1&&dcc_wl_step_stage(24)==-1,
           "steps: the stages of the build plan (S01-04, S05-09, S10-13, S14-17, S18-23)");
     {static const char *const want[DCC_WL_CODE_COUNT]={"BEGIN","OK","SKIP","TMO","REFUSED","NOTSENT_PERSIST","MISMATCH","NOFACT","ERR","ABORT","DOWN"};
      ok=1;
      for(i=0;i<DCC_WL_CODE_COUNT;i++){const char *s=dcc_wl_code_name(i);if(!s||!same(s,want[i])||dcc_wl_code_find(s,(unsigned)strlen(s))!=(int)i)ok=0;}
      check(ok&&DCC_WL_CODE_COUNT==11&&DCC_WL_BEGIN==0&&DCC_WL_DOWN==10,"codes: the eleven codes of the build plan, in its order, found again by name");
      check(!dcc_wl_code_name(DCC_WL_CODE_COUNT)&&dcc_wl_code_find("ok",2)<0&&dcc_wl_code_find("O",1)<0&&dcc_wl_code_find("OKAY",4)<0&&dcc_wl_code_find("",0)<0,
            "codes: other spellings are no code");}
     ok=1;
     for(i=0;i<DCC_WL_R_COUNT;i++){const char *s=dcc_wl_reason_name(i);unsigned len;
         if(!s||!s[0]){ok=0;continue;}
         len=(unsigned)strlen(s);if(len>longest)longest=len;
         for(k=0;k<len;k++)if(!((s[k]>='a'&&s[k]<='z')||(s[k]>='0'&&s[k]<='9')))chars=0;
         if(dcc_wl_reason_find(s,len)!=(int)i)back=0;
         for(k=0;k<i;k++)if(dcc_wl_reason_name(k)&&same(dcc_wl_reason_name(k),s))uniq=0;}
     check(ok&&back,"reasons: every entry of the word list has a word and is found again by it");
     check(uniq,"reasons: no word stands twice");
     check(chars&&longest<=DCC_WL_WORD_MAX,"reasons: lower-case letters and digits only, at most 12 characters (no blank, no '=', nothing a parser could trip over)");
     check(!dcc_wl_reason_name(DCC_WL_R_COUNT)&&!dcc_wl_reason_name(0xffffffffu)&&dcc_wl_reason_find("",0)<0&&dcc_wl_reason_find("mark",4)<0&&dcc_wl_reason_find("markers",7)<0,
           "reasons: nothing outside the list, no prefix and no longer word");
     check(same(dcc_wl_reason_name(DCC_WL_R_NONE),"none")&&same(dcc_wl_reason_name(DCC_WL_R_MARKER),"marker")&&same(dcc_wl_reason_name(DCC_WL_R_KILLSWITCH),"killswitch")&&
           same(dcc_wl_reason_name(DCC_WL_R_BREAKER),"breaker")&&same(dcc_wl_reason_name(DCC_WL_R_PROCESS),"process")&&same(dcc_wl_reason_name(DCC_WL_R_HASH),"hash")&&
           same(dcc_wl_reason_name(DCC_WL_R_CABLE),"cable"),"reasons: the six gates are marker, killswitch, breaker, process, hash, cable");
     check(dcc_wl_reason_find("menu",4)<0&&dcc_wl_reason_find("switch",6)<0,"reasons: there is no menu switch, so there is no word for one");
     check(same(dcc_wl_reason_name(DCC_WL_R_PROFILE),"profile")&&same(dcc_wl_reason_name(DCC_WL_R_RELAY),"relay")&&same(dcc_wl_reason_name(DCC_WL_R_STRIKES),"strikes")&&
           same(dcc_wl_reason_name(DCC_WL_R_PERSIST),"persist")&&same(dcc_wl_reason_name(DCC_WL_R_UNKNOWN),"unknown")&&same(dcc_wl_reason_name(DCC_WL_R_HOTSPOT),"hotspot")&&
           same(dcc_wl_reason_name(DCC_WL_R_CODING),"coding")&&same(dcc_wl_reason_name(DCC_WL_R_RESTORE),"restore"),
           "reasons: the words the build plan names (profile, relay, hotspot, coding) and those of the ladder and the send barrier keep their place");}

    /* ---- group B: format and parse round trip ---- */
    l.boot=3;l.attempt=7;l.seq=42;l.ms=123456;l.step=DCC_WL_S05;l.code=DCC_WL_TMO;l.reason=DCC_WL_R_EVENT;l.n=1;l.a=0x6205;l.b=2000;
    n=dcc_wl_line_format(buf,sizeof(buf),&l);
    check(n==48&&same(buf,"W1 3 7 42 123456 S05 TMO event n=1 a=6205 b=7d0\n"),"line: a fixed example is written exactly as the build plan gives the form");
    check(dcc_wl_line_parse(buf,n,&t)&&line_eq(&l,&t),"line: the parser gives the same values back");
    {struct dcc_wl_line z;memset(&z,0,sizeof(z));z.step=DCC_WL_S01;
     n=dcc_wl_line_format(buf,sizeof(buf),&z);
     check(same(buf,"W1 0 0 0 0 S01 BEGIN none n=0 a=0 b=0\n")&&dcc_wl_line_parse(buf,n,&t)&&line_eq(&z,&t),"line: all zero is written with single zeros and read back");}
    {int ok=1;unsigned s,c,r=0;
     for(s=1;s<=DCC_WL_STEP_MAX;s++)for(c=0;c<DCC_WL_CODE_COUNT;c++){
         l.boot=s;l.attempt=c;l.seq=s*100u+c;l.ms=s*1000003u;l.step=s;l.code=c;l.reason=r;l.n=s+c;l.a=0x80010501u+s;l.b=c*0x1111u;
         r=(r+1u)%DCC_WL_R_COUNT;
         n=dcc_wl_line_format(buf,sizeof(buf),&l);
         if(!n||buf[n-1]!='\n'||buf[n]!=0||!dcc_wl_line_parse(buf,n,&t)||!line_eq(&l,&t))ok=0;
     }
     check(ok,"line: every step with every code goes through format and parse unchanged (253 lines)");
     ok=1;
     for(r=0;r<DCC_WL_R_COUNT;r++){
         l.step=DCC_WL_S01+(r%DCC_WL_STEP_MAX);l.code=r%DCC_WL_CODE_COUNT;l.reason=r;
         n=dcc_wl_line_format(buf,sizeof(buf),&l);
         if(!n||!dcc_wl_line_parse(buf,n,&t)||!line_eq(&l,&t))ok=0;
     }
     check(ok,"line: every word of the list goes through format and parse unchanged");}
    {struct dcc_wl_line m;m.boot=DCC_WL_BOOT_MAX;m.attempt=DCC_WL_TRY_MAX;m.seq=DCC_WL_SEQ_MAX;m.ms=0xffffffffu;m.step=DCC_WL_S23;m.code=DCC_WL_NOTSENT_PERSIST;
     m.reason=DCC_WL_R_KILLSWITCH;m.n=DCC_WL_COUNT_MAX;m.a=0xffffffffu;m.b=0xffffffffu;
     n=dcc_wl_line_format(buf,sizeof(buf),&m);
     check(n&&dcc_wl_line_parse(buf,n,&t)&&line_eq(&m,&t)&&t.ms==0xffffffffu&&t.a==0xffffffffu,"line: the largest values of every field are read back exactly");}

    /* ---- group C: overlong values, buffer bounds, strict parser ---- */
    {struct dcc_wl_line m;m.boot=1000000000u;m.attempt=0xffffffffu;m.seq=0xffffffffu;m.ms=0xffffffffu;m.step=DCC_WL_S23;m.code=DCC_WL_NOTSENT_PERSIST;
     m.reason=DCC_WL_R_KILLSWITCH;m.n=0xffffffffu;m.a=0xffffffffu;m.b=0xffffffffu;
     n=dcc_wl_line_format(buf,sizeof(buf),&m);
     check(same(buf,"W1 9999 9999 999999 4294967295 S23 NOTSENT_PERSIST killswitch n=99999999 a=ffffffff b=ffffffff\n"),
           "overlong: counters above their field are cut to the field's largest value");
     check(dcc_wl_line_parse(buf,n,&t)&&t.boot==DCC_WL_BOOT_MAX&&t.attempt==DCC_WL_TRY_MAX&&t.seq==DCC_WL_SEQ_MAX&&t.n==DCC_WL_COUNT_MAX,"overlong: the cut line is still a valid line");
     /* the longest line any input can give: every field at its widest, the longest code, the longest word of the list */
     {unsigned r,widest=0,most=0;
      for(r=0;r<DCC_WL_R_COUNT;r++){m.reason=r;k=dcc_wl_line_format(buf,sizeof(buf),&m);if(k>most)most=k;if(strlen(dcc_wl_reason_name(r))>widest)widest=(unsigned)strlen(dcc_wl_reason_name(r));}
      check(most>0&&most+1u<=DCC_WL_LINE_MAX&&most+(DCC_WL_WORD_MAX-widest)+1u<=DCC_WL_LINE_MAX,"overlong: the longest possible line fits DCC_WL_LINE_MAX, also with a 12-character word");}
     /* every buffer size from 0 up: either the whole line or nothing, and never a byte beyond the size */
     {char guard[DCC_WL_LINE_MAX+64];int ok=1,touched=0;unsigned cap,full;
      m.reason=DCC_WL_R_KILLSWITCH;full=dcc_wl_line_format(buf,sizeof(buf),&m);
      for(cap=0;cap<=full+8u;cap++){
          unsigned got;
          memset(guard,0x5a,sizeof(guard));
          got=dcc_wl_line_format(guard+16,cap,&m);
          for(k=0;k<16;k++)if(guard[k]!=0x5a)touched=1;
          for(k=16+cap;k<sizeof(guard);k++)if(guard[k]!=0x5a)touched=1;
          if(cap<full+1u){if(got!=0||(cap>0&&guard[16]!=0))ok=0;}
          else if(got!=full||memcmp(guard+16,buf,full+1u)!=0)ok=0;
      }
      check(!touched,"bounds: with every buffer size from 0 to past the line no byte outside the buffer is written");
      check(ok,"bounds: a buffer that is too small gets an empty string and the answer 0, never half a line");
      check(dcc_wl_line_format(NULL,100,&m)==0&&dcc_wl_line_format(buf,sizeof(buf),NULL)==0,"bounds: no buffer or no line is answered with 0");}
     m.step=0;check(dcc_wl_line_format(buf,sizeof(buf),&m)==0&&buf[0]==0,"format: step 0 gives no line");
     m.step=24;check(dcc_wl_line_format(buf,sizeof(buf),&m)==0,"format: step 24 gives no line");
     m.step=DCC_WL_S01;m.code=DCC_WL_CODE_COUNT;check(dcc_wl_line_format(buf,sizeof(buf),&m)==0,"format: a code outside the list gives no line");
     m.code=DCC_WL_OK;m.reason=DCC_WL_R_COUNT;check(dcc_wl_line_format(buf,sizeof(buf),&m)==0,"format: a reason outside the word list gives no line (free text is impossible)");
     m.reason=0x7fffffffu;check(dcc_wl_line_format(buf,sizeof(buf),&m)==0,"format: a pointer-sized number as reason gives no line either");}
    {static const char *const bad[]={
        "W1 3 7 42 123456 S05 TMO Lisas-iPhone n=1 a=6205 b=7d0\n",      /* free text as reason */
        "W1 3 7 42 123456 S05 TMO aa:bb:cc:dd:ee:ff n=1 a=6205 b=7d0\n", /* an address as reason */
        "W1 3 7 42 123456 S05 TMO event n=1 a=6205 b=7D0\n",             /* upper-case hex */
        "W1 03 7 42 123456 S05 TMO event n=1 a=6205 b=7d0\n",            /* leading zero */
        "W1 3 7 42 123456 S05 TMO event n=1 a=06205 b=7d0\n",            /* leading zero in hex */
        "W1 3 7 42 123456 S05 TMO event n=1 a=6205 b=7d0",               /* no line end */
        "W1 3 7 42 123456 S05 TMO event n=1 a=6205 b=7d0\n\n",           /* a tail */
        "W1 3 7 42 123456 S05 TMO event n=1 a=6205 b=7d0 x\n",           /* a twelfth field */
        "W1 3 7 42 123456 S05 TMO event n=1 a=6205\n",                   /* a field missing */
        "W2 3 7 42 123456 S05 TMO event n=1 a=6205 b=7d0\n",             /* another tag */
        "W1  3 7 42 123456 S05 TMO event n=1 a=6205 b=7d0\n",            /* two blanks */
        "W1 3 7 42 123456 S00 TMO event n=1 a=6205 b=7d0\n",             /* no such step */
        "W1 3 7 42 123456 S24 TMO event n=1 a=6205 b=7d0\n",
        "W1 3 7 42 123456 S05 tmo event n=1 a=6205 b=7d0\n",             /* no such code */
        "W1 10000 7 42 123456 S05 TMO event n=1 a=6205 b=7d0\n",         /* boot above its field */
        "W1 3 7 42 4294967296 S05 TMO event n=1 a=6205 b=7d0\n",         /* more than 32 bits */
        "W1 3 7 42 123456 S05 TMO event n=1 a=123456789 b=7d0\n",        /* nine hex digits */
        "W1 3 7 42 123456 S05 TMO event n=-1 a=6205 b=7d0\n",
        "W1 3 7 42 123456 S05 TMO event a=6205 n=1 b=7d0\n"};            /* fields in another order */
     int ok=1;
     for(i=0;i<sizeof(bad)/sizeof(bad[0]);i++)if(dcc_wl_line_parse(bad[i],(unsigned)strlen(bad[i]),&t)){ok=0;out("    accepted: ");out(bad[i]);}
     check(ok,"parse: free text, addresses, other spellings, tails, missing fields and values above the field are refused (19 lines)");}
    {const char *good="W1 3 7 42 123456 S05 TMO event n=1 a=6205 b=7d0\n";unsigned len=(unsigned)strlen(good),pos,val;int ok=1,cuts=1;char mut[DCC_WL_LINE_MAX],again[DCC_WL_LINE_MAX];
     for(pos=0;pos<len;pos++)for(val=0;val<256;val++){
         if((char)val==good[pos])continue;
         memcpy(mut,good,len);mut[pos]=(char)val;
         if(dcc_wl_line_parse(mut,len,&t)){   /* a changed digit is another valid line; anything accepted must be exactly what the formatter writes */
             if(dcc_wl_line_format(again,sizeof(again),&t)!=len||memcmp(again,mut,len)!=0)ok=0;
         }
     }
     check(ok,"parse: of all single-byte changes of a line only those are accepted that are themselves exactly a formatted line");
     for(k=0;k<len;k++)if(dcc_wl_line_parse(good,k,&t))cuts=0;
     check(cuts&&dcc_wl_line_parse(good,len,&t),"parse: every shortened line is refused, the whole one is read");
     {char big[DCC_WL_LINE_MAX*2];memset(big,'1',sizeof(big));memcpy(big,"W1 ",3);big[sizeof(big)-1]='\n';
      check(!dcc_wl_line_parse(big,sizeof(big),&t)&&!dcc_wl_line_parse(big,DCC_WL_LINE_MAX,&t)&&!dcc_wl_line_parse(NULL,10,&t)&&!dcc_wl_line_parse(good,len,NULL),
            "parse: a line longer than the buffer, no text and no target are refused");}}

    /* ---- group D: the append helper ---- */
    l.boot=3;l.attempt=7;l.seq=1;l.ms=5000;l.step=DCC_WL_S03;l.code=DCC_WL_BEGIN;l.reason=DCC_WL_R_NONE;l.n=0;l.a=0;l.b=0;
    reset_all();
    check(dcc_wl_append(0,RAMF,DCC_WL_JOURNAL_RAM_LIMIT,DCC_WL_FULL_STOP,0,&l)==0&&dcc_wl_append(0,LOGF,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l)==0&&
          io_calls()==0&&file_count()==0,"debug off: append answers 0 and makes no call at all (no open, no seek, no write, no rename, no fsync), no file exists");
    check(dcc_wl_journal(0,&l)==0&&io_calls()==0&&file_count()==0,"debug off: the two-file form does nothing either");
    {int fd=open(LOGF,O_WRONLY|O_CREAT,0644);(void)write(fd,"W1 1 1 1 1 S01 OK none n=0 a=0 b=0\n",35);close(fd);
     open_calls=write_calls=lseek_calls=0;
     for(i=0;i<50;i++)(void)dcc_wl_append(0,LOGF,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l);
     check(io_calls()==0&&file_of(LOGF)->size==35&&!file_of(LOGF_OLD),"debug off: a log that is already there is neither opened nor grown nor rotated");}
    reset_all();
    check(dcc_wl_append(1,RAMF,DCC_WL_JOURNAL_RAM_LIMIT,DCC_WL_FULL_STOP,0,&l)==1&&file_of(RAMF)&&lines_valid(RAMF,&t)==1&&line_eq(&l,&t)&&fsync_calls==0&&fd_open_count()==0,
          "debug on: one line is in the file exactly as formatted, no fsync when none is asked, the descriptor is closed");
    l.seq=2;l.code=DCC_WL_OK;
    check(dcc_wl_append(1,RAMF,DCC_WL_JOURNAL_RAM_LIMIT,DCC_WL_FULL_STOP,1,&l)==1&&lines_valid(RAMF,&t)==2&&line_eq(&l,&t)&&fsync_calls==1,
          "debug on: the second line is appended behind the first, sync = 1 flushes once");
    /* the RAM journal: stops at 32 KiB, keeps the early lines */
    reset_all();
    {int wrote=0,stopped=0;long size;struct dcc_wl_line first;
     l.code=DCC_WL_OK;l.reason=DCC_WL_R_NONE;
     for(i=0;i<3000;i++){int r;l.seq=i;l.n=i;r=dcc_wl_append(1,RAMF,DCC_WL_JOURNAL_RAM_LIMIT,DCC_WL_FULL_STOP,0,&l);if(r==1){if(stopped)stopped=-1000;wrote++;}else if(r==0)stopped++;else stopped=-1000;}
     size=file_of(RAMF)->size;
     check(size<=(long)DCC_WL_JOURNAL_RAM_LIMIT&&size>(long)DCC_WL_JOURNAL_RAM_LIMIT-(long)DCC_WL_LINE_MAX,"RAM journal: it fills up to 32 KiB and never goes beyond (not by one byte)");
     check(wrote>500&&stopped>0&&wrote+stopped==3000&&lines_valid(RAMF,&t)==wrote&&t.seq==(unsigned)wrote-1u,"RAM journal: once full every further line is answered with 0, the last line in it is whole");
     dcc_wl_line_parse(file_of(RAMF)->data,(unsigned)(strlen("W1 3 7 0 5000 S03 OK none n=0 a=0 b=0\n")),&first);
     check(first.seq==0&&!file_of(RAMF ".1")&&rename_calls==0,"RAM journal: the early lines stay (seq 0 is still the first), nothing is rotated");
     l.seq=5;l.n=5;
     check(dcc_wl_append(1,RAMF,100,DCC_WL_FULL_STOP,0,&l)==0&&file_of(RAMF)->size==size,"RAM journal: a smaller limit than the file holds stops it at once");}
    /* the persistent log: rotates at 16 KiB to .1 */
    reset_all();
    {int rotations=0,bad=0,too_big=0;long last_size=0;
     for(i=0;i<2000;i++){
         int r;l.seq=i;l.n=i;
         r=dcc_wl_append(1,LOGF,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l);
         if(r!=1)bad++;
         if(file_of(LOGF)->size<last_size){rotations++;
             if(!file_of(LOGF_OLD)||file_of(LOGF_OLD)->size!=last_size||lines_valid(LOGF,&t)!=1||t.seq!=i)bad++;}   /* the old file is whole, the new one starts with this line */
         last_size=file_of(LOGF)->size;
         if(last_size>(long)DCC_WL_LOG_LIMIT||(file_of(LOGF_OLD)&&file_of(LOGF_OLD)->size>(long)DCC_WL_LOG_LIMIT))too_big++;
     }
     check(bad==0&&rotations>=3&&rename_calls==rotations,"persistent log: a full file is moved to .1 and the line that did not fit starts the new one; no line is lost on the way");
     check(too_big==0&&file_of(LOGF_OLD)&&file_of(LOGF_OLD)->size>(long)DCC_WL_LOG_LIMIT-(long)DCC_WL_LINE_MAX,"persistent log: neither file ever goes beyond 16 KiB, the moved one is filled up to it");
     check(lines_valid(LOGF,&t)>0&&t.seq==1999&&lines_valid(LOGF_OLD,&t)>0&&file_count()==2,"persistent log: both files hold whole lines only, the newest line is in the current file, there are two files and no third");
     check(fsync_calls==2000,"persistent log: every line is flushed");
     /* a rename that fails: start the file again rather than let it grow */
     rename_works=0;
     for(i=0;i<1000;i++){l.seq=i;if(dcc_wl_append(1,LOGF,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,0,&l)!=1)bad++;if(file_of(LOGF)->size>(long)DCC_WL_LOG_LIMIT)too_big++;}
     check(bad==0&&too_big==0&&lines_valid(LOGF,&t)>0&&t.seq==999,"persistent log: when the rename fails the file starts again and still never goes beyond 16 KiB");
     rename_works=1;}
    reset_all();
    {struct dcc_wl_line broken=l;char longpath[200];
     broken.reason=DCC_WL_R_COUNT;
     check(dcc_wl_append(1,LOGF,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&broken)==-1&&io_calls()==0&&file_count()==0,"append: a line that cannot be formatted is an error and creates no file");
     memset(longpath,'p',sizeof(longpath));longpath[0]='/';longpath[sizeof(longpath)-1]=0;
     check(dcc_wl_append(1,longpath,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l)==-1&&io_calls()==0,"append: a path too long for the .1 name is an error before any file is touched");
     memset(longpath,'p',sizeof(longpath));longpath[0]='/';longpath[DCC_WL_PATH_MAX-3u]=0;   /* the longest path that still fits with ".1" */
     check(dcc_wl_append(1,longpath,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,0,&l)==1,"append: the longest path that leaves room for .1 works");
     check(dcc_wl_append(1,NULL,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l)==-1&&dcc_wl_append(1,"",DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l)==-1,"append: no path is an error");
     reset_all();open_fails=1;
     check(dcc_wl_append(1,LOGF,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l)==-1&&write_calls==0,"append: a file that cannot be opened is an error, nothing is written");
     reset_all();write_fails=1;
     check(dcc_wl_append(1,LOGF,DCC_WL_LOG_LIMIT,DCC_WL_FULL_ROTATE,1,&l)==-1&&fd_open_count()==0,"append: a failing write is an error and the descriptor is closed");
     reset_all();
     check(dcc_wl_append(1,LOGF,10,DCC_WL_FULL_ROTATE,1,&l)==0&&dcc_wl_append(1,RAMF,10,DCC_WL_FULL_STOP,1,&l)==0&&io_calls()==0,"append: a limit smaller than one line writes nothing and rotates nothing");}
    reset_all();
    l.seq=9;
    check(dcc_wl_journal(1,&l)==3u&&file_of(DCC_WL_JOURNAL_RAM)&&file_of(DCC_WL_LOG)&&lines_valid(DCC_WL_JOURNAL_RAM,&t)==1&&line_eq(&l,&t)&&lines_valid(DCC_WL_LOG,&t)==1&&line_eq(&l,&t)&&fsync_calls==1,
          "two-file form: with debug on the same line is in the RAM journal and in the persistent log, only the persistent one is flushed");
    check(same(DCC_WL_JOURNAL_RAM,"/dev/shmem/mst2-eu-wl-journal.txt")&&same(DCC_WL_LOG,"/persistence/mst2-eu-wl.log")&&same(DCC_WL_LADDER,"/persistence/mst2-eu-wl.dat")&&
          DCC_WL_JOURNAL_RAM_LIMIT==32768u&&DCC_WL_LOG_LIMIT==16384u,"files: the names and sizes of the build plan (RAM 32 KiB, persistent 16 KiB, the ladder file)");

    /* ---- group E: the ladder record ---- */
    {struct dcc_wl_rec r,q;char rec[DCC_WL_RECORD+1];
     dcc_wl_rec_fresh(&r);
     check(dcc_wl_rec_encode(rec,&r)==DCC_WL_RECORD&&DCC_WL_RECORD==24u&&strlen(rec)==24&&rec[23]=='\n',"record: 24 bytes ending in a line end");
     check(rec[0]=='W'&&rec[1]=='1'&&rec_is(&r,0,0,0,DCC_WL_BEGIN)&&dcc_wl_rec_decode(rec,DCC_WL_RECORD,&q)==1&&rec_is(&q,0,0,0,DCC_WL_BEGIN),"record: a fresh one has tag W1, level 0, no strikes, no step yet, and is read back");
     /* fixed records: the literals pin the layout and the check seed, so a tool on the computer can be tested against the same text */
     {static const char *const vec[4]={"W1 L00 K00 S00 C00 AEB6\n","W1 L04 K02 S05 C03 F2E8\n","W1 L21 K03 S01 C00 78D3\n","W1 L22 K00 S23 C10 1A96\n"};
      static const struct dcc_wl_rec want[4]={{0,0,0,0},{4,2,5,3},{21,3,1,0},{22,0,23,10}};
      int okv=1;
      for(k=0;k<4;k++){
          dcc_wl_rec_encode(rec,&want[k]);
          if(!same(rec,vec[k])){okv=0;out("    is: ");out(rec);}
          if(!dcc_wl_rec_decode(vec[k],DCC_WL_RECORD,&q)||!rec_is(&q,want[k].level,want[k].strikes,want[k].last,want[k].code))okv=0;
      }
      check(okv,"record: four fixed test vectors are encoded and decoded as written");}
     /* the check value is not the one of the CarPlay ladder or of the boot journal over the same bytes */
     {unsigned ap=0xA5A5u,boot=0x5A5Au;dcc_wl_rec_fresh(&r);dcc_wl_rec_encode(rec,&r);
      for(k=0;k<19;k++){ap=(ap*31u+(unsigned char)rec[k])&0xFFFFu;boot=(boot*31u+(unsigned char)rec[k])&0xFFFFu;}
      check(dcc_wl_check(rec,19)!=ap&&dcc_wl_check(rec,19)!=boot,"record: its check seed differs from dcc_ap.h and dcc_boot.h");}
     {int ok=1,count=0;unsigned lv,st,la,co;
      for(lv=0;lv<=DCC_WL_LEVEL_MAX;lv++)for(st=0;st<=DCC_WL_STRIKES_MAX;st++)for(la=0;la<=DCC_WL_STEP_MAX;la++)for(co=0;co<DCC_WL_CODE_COUNT;co++){
          r.level=lv;r.strikes=st;r.last=la;r.code=co;
          if(!dcc_wl_rec_sane(&r))continue;
          count++;dcc_wl_rec_encode(rec,&r);
          if(dcc_wl_rec_decode(rec,DCC_WL_RECORD,&q)!=1||!rec_is(&q,lv,st,la,co))ok=0;
      }
      check(ok&&count>20000,"record: every possible state is encoded and decoded unchanged");}
     /* impossible values with a CORRECT check value are refused too, and what comes back is the bottom */
     {static const struct dcc_wl_rec bad[7]={{23,0,1,1},{4,4,5,3},{4,1,24,3},{4,1,5,11},{4,0,0,1},{22,1,5,3},{99,99,99,99}};
      int ok=1;
      for(k=0;k<7;k++){dcc_wl_rec_encode(rec,&bad[k]);q.level=7;q.strikes=2;q.last=9;q.code=4;
          if(dcc_wl_rec_decode(rec,DCC_WL_RECORD,&q)!=0||!rec_is(&q,0,0,0,DCC_WL_BEGIN)||dcc_wl_rec_sane(&bad[k]))ok=0;}
      check(ok,"record: values the ladder cannot produce are refused although the check value fits (level 23, 4 strikes, step 24, code 11, strikes at the top)");
      r.level=500;r.strikes=500;r.last=500;r.code=500;dcc_wl_rec_encode(rec,&r);
      check(strlen(rec)==24&&same(rec+3,"L99 K99 S99 C99 ")==0&&rec[4]=='9'&&rec[9]=='9'&&rec[13]=='9'&&rec[17]=='9',"record: values far above the field are limited to two digits, the record keeps its 24 bytes");}
     /* damage: every other value at every position, and every length */
     {unsigned pos,val,len;int accepted=0,lens=0,bottoms=1;char good[DCC_WL_RECORD+8],mut[DCC_WL_RECORD+8];
      static const struct dcc_wl_rec base[3]={{0,0,0,0},{4,2,5,3},{21,3,22,9}};
      for(k=0;k<3;k++){
          dcc_wl_rec_encode(good,&base[k]);
          for(pos=0;pos<DCC_WL_RECORD;pos++)for(val=0;val<256;val++){
              if((char)val==good[pos])continue;
              memcpy(mut,good,DCC_WL_RECORD);mut[pos]=(char)val;
              q.level=7;q.strikes=2;q.last=9;q.code=4;
              if(dcc_wl_rec_decode(mut,DCC_WL_RECORD,&q))accepted++;
              if(!rec_is(&q,0,0,0,DCC_WL_BEGIN))bottoms=0;
          }
          memset(mut,0,sizeof(mut));memcpy(mut,good,DCC_WL_RECORD);
          for(len=0;len<=DCC_WL_RECORD+6u;len++)if(len!=DCC_WL_RECORD&&dcc_wl_rec_decode(mut,len,&q))lens++;
      }
      check(accepted==0,"damage: every other value in every one of the 24 bytes is refused (3 records x 24 positions x 255 values)");
      check(bottoms,"damage: a refused record always comes back as level 0 with no strikes, never as half-read values");
      check(lens==0&&dcc_wl_rec_decode(NULL,DCC_WL_RECORD,&q)==0,"damage: every other length (shorter, longer, empty) and no text are refused");
      /* two bytes swapped, a record of the CarPlay ladder, all blanks */
      dcc_wl_rec_encode(good,&base[1]);memcpy(mut,good,DCC_WL_RECORD);mut[4]=good[5];mut[5]=good[4];
      check(!dcc_wl_rec_decode(mut,DCC_WL_RECORD,&q)&&!dcc_wl_rec_decode("A1 1 3 0 0 07 6FD2\n     ",DCC_WL_RECORD,&q)&&!dcc_wl_rec_decode("                       \n",DCC_WL_RECORD,&q),
            "damage: swapped digits, a record of the CarPlay ladder and an empty line are refused");}}

    /* ---- group F: strikes and dcc_wl_decide ---- */
    {struct dcc_wl_rec r,q;char rec[DCC_WL_RECORD+1];unsigned flags,s;int ok;struct dcc_wl_event e;
     dcc_wl_rec_fresh(&r);
     ok=1;for(s=1;s<=DCC_WL_STEP_MAX;s++)if(!may(&r,s))ok=0;
     check(ok&&dcc_wl_barred_step(&r)==0,"decide: a fresh record lets every step be tried");
     e.step=0;e.code=DCC_WL_BEGIN;ok=!dcc_wl_decide(&r,&e);e.step=24;ok=ok&&!dcc_wl_decide(&r,&e);e.step=0xffffffffu;ok=ok&&!dcc_wl_decide(&r,&e);
     check(ok&&!dcc_wl_decide(&r,NULL),"decide: step 0, step 24 and no event are never allowed");
     check(DCC_WL_STRIKES_MAX==3u,"strikes: the limit is three");
     /* the chain runs to S04, S05 times out; three attempts */
     check(attempt(&r,DCC_WL_S05,DCC_WL_TMO)==5&&rec_is(&r,4,1,5,DCC_WL_TMO)&&may(&r,5),"strikes: first failure at S05: one strike, level 4, S05 may be tried again");
     check(attempt(&r,DCC_WL_S05,DCC_WL_TMO)==5&&rec_is(&r,4,2,5,DCC_WL_TMO)&&may(&r,5)&&dcc_wl_barred_step(&r)==0,
           "strikes: second failure at S05: two strikes, although every new attempt went through S01 to S04 first; still allowed");
     ev_apply(&r,5,DCC_WL_BEGIN,NULL);ev_apply(&r,5,DCC_WL_TMO,&flags);
     check(rec_is(&r,4,3,5,DCC_WL_TMO)&&flags==(DCC_WL_F_STRIKE|DCC_WL_F_BARRED)&&dcc_wl_barred_step(&r)==5,"strikes: third failure at S05 bars it, and the event says so");
     ok=1;for(s=1;s<=4;s++)if(!may(&r,s))ok=0;for(s=5;s<=22;s++)if(may(&r,s))ok=0;
     check(ok,"decide: barred at S05: S01 to S04 may run, S05 to S22 may not");
     check(may(&r,DCC_WL_S23),"decide: the way back S23 is allowed under a bar");
     /* it stays below: many more attempts, good steps below, a reboot through the file */
     ok=1;
     for(i=0;i<50;i++){if(attempt(&r,0,DCC_WL_OK)!=5)ok=0;if(dcc_wl_barred_step(&r)!=5||r.level!=4||r.strikes!=3)ok=0;
         dcc_wl_rec_encode(rec,&r);if(dcc_wl_rec_decode(rec,DCC_WL_RECORD,&q)!=1)ok=0;r=q;if(dcc_wl_rec_start(&r)!=0)ok=0;}
     check(ok&&rec_is(&r,4,3,4,DCC_WL_OK),"bar: fifty further attempts, each stored and read back, stop at S05 every time; good steps below do not lift it");
     ev_apply(&r,5,DCC_WL_OK,&flags);
     check(r.level==4&&r.strikes==3&&flags==0&&!may(&r,5),"bar: even an OK reported for the barred step does not lift it (only clearing the record does)");
     ev_apply(&r,9,DCC_WL_OK,&flags);
     check(r.level==4&&r.strikes==3&&!may(&r,5)&&!may(&r,9),"bar: an OK reported for a step above it does not lift it either");
     dcc_wl_rec_fresh(&r);
     check(may(&r,5)&&may(&r,22),"bar: the cleared record (renewed install) lets the chain up again");
     /* two strikes, then it works: the count ends */
     dcc_wl_rec_fresh(&r);(void)attempt(&r,5,DCC_WL_ERR);(void)attempt(&r,5,DCC_WL_ERR);
     for(s=1;s<=4;s++){ev_apply(&r,s,DCC_WL_BEGIN,NULL);ev_apply(&r,s,DCC_WL_OK,NULL);}
     ev_apply(&r,5,DCC_WL_BEGIN,NULL);ev_apply(&r,5,DCC_WL_OK,&flags);
     check(rec_is(&r,5,0,5,DCC_WL_OK)&&flags==(DCC_WL_F_CLEARED|DCC_WL_F_UP),"strikes: a success at the struck step ends the count and the level rises");
     (void)attempt(&r,5,DCC_WL_ERR);(void)attempt(&r,5,DCC_WL_ERR);
     check(r.strikes==2&&may(&r,5),"strikes: after that it takes three in a row again (two do not bar)");
     /* the same step: a failure at another step starts its own count */
     dcc_wl_rec_fresh(&r);(void)attempt(&r,8,DCC_WL_REFUSED);(void)attempt(&r,8,DCC_WL_REFUSED);
     check(rec_is(&r,7,2,8,DCC_WL_REFUSED),"same step: two strikes at S08");
     (void)attempt(&r,3,DCC_WL_MISMATCH);
     check(rec_is(&r,2,1,3,DCC_WL_MISMATCH)&&dcc_wl_barred_step(&r)==0,"same step: a failure at S03 is the first strike at S03, not the third at S08");
     (void)attempt(&r,3,DCC_WL_MISMATCH);(void)attempt(&r,3,DCC_WL_MISMATCH);
     check(dcc_wl_barred_step(&r)==3&&may(&r,2)&&!may(&r,3)&&!may(&r,8),"same step: three at S03 bar S03");
     /* strikes at S08, then the chain gets past it: the count is over */
     dcc_wl_rec_fresh(&r);(void)attempt(&r,8,DCC_WL_TMO);(void)attempt(&r,8,DCC_WL_TMO);(void)attempt(&r,12,DCC_WL_TMO);
     check(rec_is(&r,11,1,12,DCC_WL_TMO),"same step: a chain that got past S08 and fails at S12 has one strike at S12");
     /* a bar moves down, never up */
     dcc_wl_rec_fresh(&r);(void)attempt(&r,10,DCC_WL_ERR);(void)attempt(&r,10,DCC_WL_ERR);(void)attempt(&r,10,DCC_WL_ERR);
     check(dcc_wl_barred_step(&r)==10,"bar: three failures at S10 bar S10");
     ev_apply(&r,8,DCC_WL_BEGIN,NULL);ev_apply(&r,8,DCC_WL_ERR,&flags);
     check(dcc_wl_barred_step(&r)==8&&r.strikes==3&&flags==(DCC_WL_F_STRIKE|DCC_WL_F_BARRED)&&!may(&r,8)&&may(&r,7),"bar: a failure below a bar moves the bar down to that step");
     ev_apply(&r,8,DCC_WL_OK,NULL);ev_apply(&r,9,DCC_WL_OK,NULL);
     check(dcc_wl_barred_step(&r)==8,"bar: it does not move up again");
     /* which codes are strikes */
     {static const unsigned strike[4]={DCC_WL_TMO,DCC_WL_REFUSED,DCC_WL_MISMATCH,DCC_WL_ERR};
      static const unsigned calm[6]={DCC_WL_BEGIN,DCC_WL_SKIP,DCC_WL_NOTSENT_PERSIST,DCC_WL_NOFACT,DCC_WL_ABORT,DCC_WL_DOWN};
      ok=1;
      for(k=0;k<4;k++){dcc_wl_rec_fresh(&r);for(i=0;i<3;i++){ev_apply(&r,6,DCC_WL_BEGIN,NULL);ev_apply(&r,6,strike[k],&flags);}
          if(dcc_wl_barred_step(&r)!=6||!dcc_wl_code_is_strike(strike[k])||!(flags&DCC_WL_F_BARRED))ok=0;}
      check(ok,"codes: TMO, REFUSED, MISMATCH and ERR each bar a step after three in a row");
      ok=1;
      for(k=0;k<6;k++){dcc_wl_rec_fresh(&r);for(i=0;i<20;i++){ev_apply(&r,6,DCC_WL_BEGIN,NULL);ev_apply(&r,6,calm[k],&flags);if(flags)ok=0;}
          if(r.strikes||r.level||dcc_wl_barred_step(&r)||dcc_wl_code_is_strike(calm[k])||r.last!=6||r.code!=calm[k])ok=0;}
      check(ok&&!dcc_wl_code_is_strike(DCC_WL_OK),"codes: SKIP, NOTSENT_PERSIST, NOFACT, ABORT and DOWN are no strikes, twenty in a row bar nothing; the record still names them as the last code");}
     /* a crash: BEGIN without a result, found by the next process */
     dcc_wl_rec_fresh(&r);for(s=1;s<=5;s++){ev_apply(&r,s,DCC_WL_BEGIN,NULL);ev_apply(&r,s,DCC_WL_OK,NULL);}
     ev_apply(&r,6,DCC_WL_BEGIN,&flags);
     check(rec_is(&r,5,0,6,DCC_WL_BEGIN)&&flags==0,"crash: BEGIN is in the record before the step acts, and is no strike by itself");
     dcc_wl_rec_encode(rec,&r);(void)dcc_wl_rec_decode(rec,DCC_WL_RECORD,&q);
     check(dcc_wl_rec_start(&q)==1u&&rec_is(&q,5,1,6,DCC_WL_ABORT),"crash: the next start finds the open step: one strike at S06, the code becomes ABORT");
     check(dcc_wl_rec_start(&q)==0&&q.strikes==1,"crash: a further start does not count the same crash again");
     ev_apply(&q,6,DCC_WL_BEGIN,NULL);check(dcc_wl_rec_start(&q)==1u&&q.strikes==2,"crash: the second crash in S06 is the second strike");
     ev_apply(&q,6,DCC_WL_BEGIN,NULL);check(dcc_wl_rec_start(&q)==3u&&dcc_wl_barred_step(&q)==6&&!may(&q,6)&&may(&q,5),"crash: the third bars S06, and the start says so");
     dcc_wl_rec_fresh(&r);check(dcc_wl_rec_start(&r)==0&&rec_is(&r,0,0,0,DCC_WL_BEGIN),"crash: a fresh record (no step yet) is no open step");
     dcc_wl_rec_fresh(&r);(void)attempt(&r,7,DCC_WL_TMO);check(dcc_wl_rec_start(&r)==0&&r.strikes==1,"crash: a step that ended with a result is not counted again at the start");
     /* S23, the way back */
     dcc_wl_rec_fresh(&r);(void)attempt(&r,1,DCC_WL_ERR);(void)attempt(&r,1,DCC_WL_ERR);(void)attempt(&r,1,DCC_WL_ERR);
     ok=1;for(s=1;s<=22;s++)if(may(&r,s))ok=0;
     check(ok&&dcc_wl_barred_step(&r)==1&&may(&r,23),"way back: with S01 barred nothing may run except S23");
     dcc_wl_rec_fresh(&r);(void)attempt(&r,9,DCC_WL_TMO);
     for(i=0;i<10;i++){ev_apply(&r,23,DCC_WL_BEGIN,NULL);ev_apply(&r,23,DCC_WL_ERR,&flags);if(flags)ok=0;}
     check(ok&&rec_is(&r,8,1,23,DCC_WL_ERR)&&may(&r,23)&&may(&r,9),"way back: ten failing S23 leave level and strikes alone (the record names S23 as the last step), S23 stays allowed");
     ev_apply(&r,23,DCC_WL_OK,&flags);check(r.level==8&&r.strikes==1&&flags==0,"way back: a good S23 does not raise the level or clear the strike at S09");
     ev_apply(&r,23,DCC_WL_BEGIN,NULL);check(dcc_wl_rec_start(&r)==0&&rec_is(&r,8,1,23,DCC_WL_ABORT),"way back: an S23 that never ended is not a ladder strike");
     dcc_wl_rec_fresh(&r);for(s=1;s<=22;s++){ev_apply(&r,s,DCC_WL_BEGIN,NULL);ev_apply(&r,s,DCC_WL_OK,NULL);}
     dcc_wl_rec_encode(rec,&r);
     check(r.level==22&&dcc_wl_rec_decode(rec,DCC_WL_RECORD,&q)==1&&q.level==22,"level: a chain that ran through stands at 22 and the record holds it");
     /* a damaged record: from the bottom, no strikes */
     ok=1;for(s=1;s<=DCC_WL_STEP_MAX;s++)if(!may(NULL,s))ok=0;
     check(ok&&dcc_wl_barred_step(NULL)==0,"damaged: no record at all counts as fresh, every step may be tried");
     r.level=40;r.strikes=3;r.last=5;r.code=DCC_WL_TMO;
     check(may(&r,5)&&may(&r,22)&&dcc_wl_barred_step(&r)==0,"damaged: impossible values (level 40 with three strikes) bar nothing");
     r.level=4;r.strikes=7;r.last=5;r.code=DCC_WL_TMO;
     check(may(&r,5)&&!dcc_wl_rec_sane(&r),"damaged: a strike count the ladder cannot reach is damage, not a bar");
     ev_apply(&r,1,DCC_WL_BEGIN,NULL);
     check(rec_is(&r,0,0,1,DCC_WL_BEGIN),"damaged: the first event entered into such a record starts it from the bottom with no strikes");
     r.level=4;r.strikes=7;r.last=5;r.code=DCC_WL_BEGIN;
     check(dcc_wl_rec_start(&r)==0&&rec_is(&r,0,0,0,DCC_WL_BEGIN),"damaged: the start of a process sets it to the bottom and counts nothing");
     (void)dcc_wl_rec_decode("W1 L04 K03 S05 C03 0000\n",DCC_WL_RECORD,&q);
     check(rec_is(&q,0,0,0,DCC_WL_BEGIN)&&may(&q,5),"damaged: a barred record with a wrong check value decodes to the bottom, and S05 may be tried");
     /* events that are no events */
     dcc_wl_rec_fresh(&r);(void)attempt(&r,5,DCC_WL_TMO);q=r;
     ev_apply(&r,0,DCC_WL_ERR,&flags);ok=flags==0;ev_apply(&r,24,DCC_WL_ERR,&flags);ok=ok&&flags==0;ev_apply(&r,5,DCC_WL_CODE_COUNT,&flags);ok=ok&&flags==0;
     check(ok&&rec_is(&r,q.level,q.strikes,q.last,q.code)&&dcc_wl_rec_apply(&r,NULL)==0&&dcc_wl_rec_apply(NULL,&e)==0,"apply: an unknown step or code, no event and no record change nothing");}

    /* ---- group G: persistence of the module commands ---- */
    {unsigned id,code,reason;int ok=1,volatile_send=0,unproven=0,unknown=0;
     check(dcc_wl_persist_class(0x6205u,1)==DCC_WL_PERSISTENT_UNPROVEN&&DCC_WL_CMD_SERVICE_ID==0x6205u,"persistence: sending the service-identifier command 0x6205 is PERSISTENT_UNPROVEN");
     for(id=0;id<=0xffffu;id++){
         int c=dcc_wl_persist_class(id,1);
         if(dcc_wl_persist_class(id,0)!=DCC_WL_VOLATILE)ok=0;
         if(c==DCC_WL_VOLATILE)volatile_send++;else if(c==DCC_WL_PERSISTENT_UNPROVEN)unproven++;else if(c==DCC_WL_UNKNOWN)unknown++;else ok=0;
     }
     check(ok,"persistence: observing (no send) is VOLATILE for every one of the 65536 ids, 0x6205 included");
     check(volatile_send==2&&dcc_wl_persist_class(0x6200u,1)==DCC_WL_VOLATILE&&dcc_wl_persist_class(0x0309u,1)==DCC_WL_VOLATILE,
           "persistence: of all ids exactly two may be sent as VOLATILE: data 0x6200 and disconnect 0x0309");
     check(unproven==1&&unknown==65536-3,"persistence: exactly one id is PERSISTENT_UNPROVEN, every other id is UNKNOWN");
     check(dcc_wl_persist_class(0x6300u,1)==DCC_WL_UNKNOWN&&dcc_wl_persist_class(0x0402u,1)==DCC_WL_UNKNOWN&&dcc_wl_persist_class(0x0407u,1)==DCC_WL_UNKNOWN&&
           dcc_wl_persist_class(0x030Fu,1)==DCC_WL_UNKNOWN&&dcc_wl_persist_class(0x16205u,1)==DCC_WL_UNKNOWN,
           "persistence: ids we only watch (0x6300, 0x0402, 0x0407, 0x030F) are UNKNOWN as soon as someone wants to send them");
     code=77;reason=77;
     check(dcc_wl_send_allowed(0x6205u,&code,&reason)==0&&code==DCC_WL_NOTSENT_PERSIST&&reason==DCC_WL_R_PERSIST,"sender: 0x6205 is withheld, the journal line is NOTSENT_PERSIST persist");
     code=77;reason=77;
     check(dcc_wl_send_allowed(0x1234u,&code,&reason)==0&&code==DCC_WL_NOTSENT_PERSIST&&reason==DCC_WL_R_UNKNOWN,"sender: an id in no table is withheld, the journal line is NOTSENT_PERSIST unknown");
     code=77;reason=77;
     check(dcc_wl_send_allowed(0x6200u,&code,&reason)==1&&code==77&&reason==77&&dcc_wl_send_allowed(0x0309u,NULL,NULL)==1&&dcc_wl_send_allowed(0x6205u,NULL,NULL)==0,
           "sender: a VOLATILE command may go and code and reason are left alone; missing targets are no fault");
     ok=1;
     for(id=0;id<=0xffffu;id++)if(dcc_wl_send_allowed(id,&code,&reason)!=(dcc_wl_persist_class(id,1)==DCC_WL_VOLATILE))ok=0;
     check(ok,"sender: for every id the answer is yes only when the class is VOLATILE");
     /* the withheld command gives a whole journal line */
     (void)dcc_wl_send_allowed(0x6205u,&code,&reason);
     l.boot=1;l.attempt=1;l.seq=1;l.ms=10;l.step=DCC_WL_S06;l.code=code;l.reason=reason;l.n=0;l.a=0x6205u;l.b=0;
     n=dcc_wl_line_format(buf,sizeof(buf),&l);
     check(same(buf,"W1 1 1 1 10 S06 NOTSENT_PERSIST persist n=0 a=6205 b=0\n")&&dcc_wl_line_parse(buf,n,&t),"sender: the line of the withheld S06 reads as the build plan wants it");}

    out_num(checks);out(" checks, ");
    out_num(failures);out(failures?" FAILED\n":" failures: ALL OK\n");
    sys3(SYS_exit,failures?1:0,0,0);
}
__attribute__((naked)) void _start(void){__asm__ volatile(ENTRY_ASM);}
