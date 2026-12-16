#include "dcc_log.h"
#include <string.h>

static int nibble(char c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}
static void clear_capture(DccLogReader *r){
    r->used=0;r->high_nibble=-1;r->capturing=0;
}
void dcc_log_init(DccLogReader *r){
    if(r){memset(r,0,sizeof(*r));r->high_nibble=-1;}
}
/* Both phrases start with '[' and contain no other '[': after a mismatch the match can only restart with the current byte, so no table is needed. */
static unsigned step_phrase(unsigned matched,const char *phrase,size_t length,char c,int *complete){
    *complete=0;
    if(c==phrase[matched]){if(++matched==length){*complete=1;return 0;}return matched;}
    return c==phrase[0]?1u:0u;
}
static void scan_marks(DccLogReader *r,char c,DccLogMarkCallback mark,void *context){
    static const char location[]="[FFFB] LocationInformation",link[]="[1D00] StartIdentification";int complete;
    r->location_match=step_phrase(r->location_match,location,sizeof(location)-1,c,&complete);
    if(complete&&mark)mark(context,DCC_LOG_MARK_LOCATION);
    r->link_match=step_phrase(r->link_match,link,sizeof(link)-1,c,&complete);
    if(complete&&mark)mark(context,DCC_LOG_MARK_LINK_START);
}
DccResult dcc_log_feed(DccLogReader *r,const char *text,size_t bytes,
    DccLogCallback callback,void *context,size_t *messages){
    return dcc_log_feed_marked(r,text,bytes,callback,NULL,context,messages);
}
DccResult dcc_log_feed_marked(DccLogReader *r,const char *text,size_t bytes,
    DccLogCallback callback,DccLogMarkCallback mark,void *context,size_t *messages){
    static const char marker[]="CTRL[";size_t i,count=0;DccResult result=DCC_OK;
    if(!r||(!text&&bytes)||!messages)return DCC_ARGUMENT;
    for(i=0;i<bytes;i++){
        char c=text[i];int n;
        scan_marks(r,c,mark,context);
        if(!r->capturing){
            if(c==marker[r->marker]){
                if(++r->marker==sizeof(marker)-1){r->marker=0;r->capturing=1;r->used=0;r->high_nibble=-1;}
            }else r->marker=c==marker[0]?1u:0u;
            continue;
        }
        if(c==']'){
            DccMessage message;DccResult decoded;
            if(r->high_nibble>=0||r->used<6){result=DCC_FRAME;clear_capture(r);continue;}
            decoded=dcc_decode(r->frame,r->used,&message);
            if(decoded==DCC_OK){
                if(callback)callback(context,&message);
                ++count;
            }else{
                result=decoded;
                if(r->frame[4]==0x52)++r->other_52;
            }
            clear_capture(r);
            continue;
        }
        n=nibble(c);
        if(n>=0){
            if(r->high_nibble<0)r->high_nibble=n;
            else{
                if(r->used==sizeof(r->frame)){result=DCC_LIMIT;clear_capture(r);continue;}
                r->frame[r->used++]=(uint8_t)((r->high_nibble<<4)|n);r->high_nibble=-1;
            }
        }else if(c!=' '&&c!='\t'&&c!='\r'&&c!='\n'){
            result=DCC_FRAME;clear_capture(r);
        }
    }
    *messages=count;
    return result;
}
