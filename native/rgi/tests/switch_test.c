/* Tests of the arrow switch decision (dcc_switch.h): when the file is due, what a reading means, the wrap of the 32-bit clock. The files themselves
 * are read by the relay and by the sender; their host tests play the real file reads. */
#include "dcc_switch.h"
#include <stdio.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#x);exit(1);}}while(0)
static const uint32_t bases[3]={0u,5000u,0xFFFFFFFFu-700u};
static void due_once_per_second(void){
    unsigned k;
    for(k=0;k<3;k++){
        DccSwitch s;uint32_t b=bases[k];dcc_switch_init(&s);
        CHECK(dcc_switch_due(&s,b)&&!s.off&&!s.have);                       /* never read: due at once, and the verdict before the first reading is ON */
        CHECK(!dcc_switch_note(&s,b,DCC_SWITCH_MISSING)&&!s.off);           /* a first reading of ON is no change */
        CHECK(!dcc_switch_due(&s,b)&&!dcc_switch_due(&s,b+1)&&!dcc_switch_due(&s,b+500)&&!dcc_switch_due(&s,b+999));
        CHECK(dcc_switch_due(&s,b+1000)&&dcc_switch_due(&s,b+1001)&&dcc_switch_due(&s,b+60000));
        /* the clock steps back (or jumps by more than 2^31): read now */
        CHECK(dcc_switch_due(&s,b-1)&&dcc_switch_due(&s,b-50000));
        (void)dcc_switch_note(&s,b+1000,'1');CHECK(!dcc_switch_due(&s,b+1999)&&dcc_switch_due(&s,b+2000));
    }
    puts("PASS due: never read = due, 999 ms not, 1000 ms due, a step back is due at once, the 32-bit wrap changes nothing");
}
static void meaning(void){
    DccSwitch s;dcc_switch_init(&s);
    CHECK(dcc_switch_note(&s,0,'0')&&s.off);                                /* '0' = OFF, a change */
    CHECK(!dcc_switch_note(&s,1000,'0')&&s.off);                            /* still OFF: no change */
    CHECK(!dcc_switch_note(&s,2000,DCC_SWITCH_ERROR)&&s.off);               /* a failed read keeps the verdict */
    CHECK(dcc_switch_note(&s,3000,'1')&&!s.off);                            /* '1' = ON again, a change */
    CHECK(!dcc_switch_note(&s,4000,'1')&&!s.off);
    CHECK(!dcc_switch_note(&s,4500,DCC_SWITCH_ERROR)&&!s.off);
    CHECK(dcc_switch_note(&s,5000,'0')&&s.off);
    CHECK(dcc_switch_note(&s,6000,DCC_SWITCH_MISSING)&&!s.off);             /* the file is gone: ON */
    CHECK(dcc_switch_note(&s,7000,'0')&&s.off);
    CHECK(dcc_switch_note(&s,8000,'x')&&!s.off);                            /* any other first character: ON */
    CHECK(dcc_switch_note(&s,9000,'0')&&s.off);
    CHECK(dcc_switch_note(&s,10000,0)&&!s.off);                             /* a NUL byte is not the character '0' */
    CHECK(dcc_switch_note(&s,11000,'0')&&s.off);
    CHECK(dcc_switch_note(&s,12000,' ')&&!s.off);
    CHECK(dcc_switch_note(&s,13000,'0')&&s.off&&!dcc_switch_note(&s,14000,'0'));
    CHECK(DCC_SWITCH_PERIOD_MS==1000u&&DCC_SWITCH_MISSING==-1&&DCC_SWITCH_ERROR==-2);
    /* an error before any reading: the verdict is ON (the default) and stays so */
    dcc_switch_init(&s);CHECK(!dcc_switch_note(&s,0,DCC_SWITCH_ERROR)&&!s.off&&s.have);
    puts("PASS meaning: only a first character '0' is OFF; missing, empty and other is ON; a failed read keeps the verdict");
}
int main(void){
    due_once_per_second();
    meaning();
    puts("SWITCH DECISION TESTS PASSED");
    return 0;
}
