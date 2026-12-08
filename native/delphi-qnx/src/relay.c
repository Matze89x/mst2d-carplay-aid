#include "dcc_qnx.h"
#include "dcc_log.h"
#include "dcc_route.h"
#include "dcc_stage.h"

#define INPUT "/dev/shmem/iap2.log"
#define OUTPUT "/dev/shmem/mst2-eu-rgi.state"
#define TEMP "/dev/shmem/mst2-eu-rgi.state.tmp"
#define COMPONENT 0x0010u
#define SEEN "/dev/shmem/mst2-eu-rgi-seen"

typedef struct {DccRoute route;unsigned fresh,current_empty;} Relay;

/* Diagnosis counters (beta.15, dcc_stage.h): /dev/shmem/mst2-eu-stage-rgi.txt */
static uint32_t st_open_fail,st_opened,st_bytes,st_applied,st_rejected,st_last_id,st_active,st_resets,st_dirty;
static void stage_flush(void){
    struct dcc_stage_item items[12];unsigned n=0;
#define ITEM(label,val) do{items[n].name=(label);items[n].value=(uint32_t)(val);++n;}while(0)
    ITEM("iap2_log_opened",st_opened);ITEM("iap2_log_open_failed",st_open_fail);ITEM("iap2_log_bytes_read",st_bytes);
    ITEM("route_messages_applied",st_applied);ITEM("route_messages_not_applied",st_rejected);ITEM("last_message_id",st_last_id);
    ITEM("route_active",st_active);ITEM("iap2_log_restarts",st_resets);
#undef ITEM
    dcc_stage_write("rgi",dcc_stage_ms(),items,n);st_dirty=0;
}

/* "1" once a valid 0x52xx arrived, "0" otherwise. The sender in the CarPlay process (rgi_start.c) stops asking the phone on "1". */
static void mark_seen(int seen){
    int fd=open(SEEN,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd>=0){write(fd,seen?"1\n":"0\n",2);close(fd);}
}
static int seen_marked;
static void publish(const DccRoute *route){
    char snapshot[4096];size_t bytes=0;int fd;
    if(dcc_route_snapshot(route,snapshot,sizeof(snapshot),&bytes)!=DCC_OK)return;
    fd=open(TEMP,O_WRONLY|O_CREAT|O_TRUNC,0666);
    if(fd<0)return;
    if(write(fd,snapshot,bytes)!=(ssize_t)bytes){close(fd);return;}
    close(fd);rename(TEMP,OUTPUT);
}
static void received(void *opaque,const DccMessage *message){
    Relay *relay=(Relay *)opaque;
    if(dcc_route_apply(&relay->route,message,COMPONENT)!=DCC_OK){++st_rejected;st_dirty=1;return;}
    ++st_applied;st_last_id=message->id;st_active=relay->route.active?1u:0u;st_dirty=1;
    if(!seen_marked){mark_seen(1);seen_marked=1;dcc_stage_event("rgi",dcc_stage_ms(),"first route guidance message of the phone applied, message id",1,message->id);stage_flush();}
    if(message->id==0x5201){const DccField *current=dcc_find(message,DCC_ROOT,13,0);relay->fresh=1;
        if(!relay->route.active||!current||current->length)relay->current_empty=0;
        else if(!relay->current_empty)relay->current_empty=1;
    }
    publish(&relay->route);
}
static void *run(void *unused){
    Relay relay;DccLogReader reader;char chunk[2048];int fd=-1;off_t position=0;unsigned idle=0,idle_ticks=0;(void)unused;
    dcc_route_init(&relay.route);relay.fresh=0;relay.current_empty=0;dcc_log_init(&reader);publish(&relay.route);
    mark_seen(0);seen_marked=0;
    for(;;){
        ssize_t bytes;size_t messages=0;
        if(fd<0){fd=open(INPUT,O_RDONLY);if(fd<0){if(!st_open_fail){st_dirty=1;}++st_open_fail;if((st_open_fail&7u)==1u)stage_flush();delay(250);continue;}position=0;dcc_log_init(&reader);if(!st_opened)dcc_stage_event("rgi",dcc_stage_ms(),"reading the iAP2 driver log (/dev/shmem/iap2.log)",0,0);++st_opened;st_dirty=1;}
        bytes=read(fd,chunk,sizeof(chunk));
        if(bytes>0){position+=bytes;st_bytes+=(uint32_t)bytes;st_dirty=1;dcc_log_feed(&reader,chunk,(size_t)bytes,received,&relay,&messages);continue;}
        if(bytes<0){close(fd);fd=-1;delay(100);continue;}
        delay(100);
        if(st_dirty&&(++idle_ticks&15u)==0)stage_flush();
        if(relay.current_empty&&relay.current_empty<31){relay.current_empty++;if(relay.current_empty==31){relay.route.current_index=-1;publish(&relay.route);}}
        if(relay.fresh){relay.fresh=0;idle=0;}else if(idle<50)idle++;
        if(idle==50&&relay.route.active){dcc_route_init(&relay.route);publish(&relay.route);idle++;}
        {off_t end=lseek(fd,0,SEEK_END);if(end<0){close(fd);fd=-1;continue;}
         if(end<position){position=0;dcc_log_init(&reader);dcc_route_init(&relay.route);relay.current_empty=0;publish(&relay.route);mark_seen(0);seen_marked=0;++st_resets;st_dirty=1;}
         lseek(fd,position,SEEK_SET);}
    }
    return NULL;
}
int dcc_relay_start(void){pthread_t thread;if(pthread_create(&thread,NULL,run,NULL)!=0)return -1;return pthread_detach(thread);}
