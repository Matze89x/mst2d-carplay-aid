package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;

final class StateReader implements Runnable {
    private static final String PATH="/dev/shmem/mst2-eu-rgi.state";
    private static final String VIDEO_PATH="/dev/shmem/mst2_eu_alt111";
    private static final long STALE_MS=5500;
    private static final long VIDEO_STALE_MS=2500;
    private static final int VIDEO_MAGIC=0x31434344;
    private volatile boolean running=true;
    private String previous="";private long accepted=0,published=0;private boolean active=false;
    private int videoSequence;private long videoAccepted;private boolean videoActive,firstState,firstVideo;
    public void stop(){running=false;}
    private static final int CONFIRM_TICKS=480;   // 480 x 250 ms = 2 minutes up: the boot is confirmed (see Guard)
    private int ticks;private boolean off;
    public void run(){
        while(running){
            long now=System.currentTimeMillis();
            if(ticks<Integer.MAX_VALUE)ticks++;
            Stage.inc(Stage.TICKS);
            if((ticks&7)==3)Stage.write();   // every 2 s: the counters for the diagnosis
            if((ticks&7)==1){   // every 2 s
                boolean killed=Guard.killed();
                if(killed&&!off){Stage.set(Stage.KILL_SWITCH_SEEN,1);Stage.event("kill switch or boot-loop breaker: bundle idle");off=true;active=false;previous="";videoActive=false;Publisher.clear();KombiMapOwner.update(false);System.out.println("[mst2-eu-rgi] kill switch or boot-loop breaker: bundle idle");}
                else if(!killed&&off){off=false;}
            }
            if(ticks==CONFIRM_TICKS){try{if(Guard.confirm())Stage.set(Stage.BOOT_CONFIRMED,1);}catch(Throwable ignored){}}
            if(off){try{Thread.sleep(250);}catch(InterruptedException ignored){}continue;}
            try {
                String text=read();
                Stage.inc(Stage.STATE_READ_OK);
                if(!text.equals(previous)){
                    Snapshot state=Snapshot.parse(text);previous=text;accepted=now;active=state.active;Publisher.send(state);published=now;
                    Stage.inc(Stage.STATE_CHANGES);Stage.inc(Stage.STATE_PUBLISHED);
                    if(!firstState){firstState=true;Stage.event("first guidance state from the RGI part read, active="+(state.active?"1":"0"));}
                } else if(active&&now-accepted>STALE_MS){active=false;previous="";Publisher.clear();published=now;Stage.inc(Stage.STATE_STALE_RESETS);
                } else if(active&&now-published>=1000){Snapshot state=Snapshot.parse(text);Publisher.send(state);published=now;Stage.inc(Stage.STATE_PUBLISHED);}
            } catch(Throwable ignored){Stage.inc(Stage.STATE_READ_FAILED);if(active&&now-accepted>STALE_MS){active=false;previous="";Publisher.clear();published=now;Stage.inc(Stage.STATE_STALE_RESETS);}}
            pollVideo(now);
            try{Thread.sleep(250);}catch(InterruptedException ignored){}
        }
        KombiMapOwner.update(false);
    }
    private static String read() throws Exception {
        File file=new File(PATH);long length=file.length();if(length<=0||length>8192)throw new Exception("bad state length");
        byte[] bytes=new byte[(int)length];FileInputStream input=new FileInputStream(file);int used=0;
        try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
        if(used!=bytes.length)throw new Exception("short state read");return new String(bytes,"UTF-8");
    }
    private void pollVideo(long now){
        try {
            int[] header=readVideoHeader();int sequence=header[0],flags=header[3],length=header[4];
            Stage.inc(Stage.VIDEO_HEADER_OK);
            if(sequence!=videoSequence){
                videoSequence=sequence;
                videoActive=(flags&1)!=0&&length>0;
                videoAccepted=now;
                Stage.inc(Stage.VIDEO_SEQUENCE_CHANGES);
                if(videoActive&&!firstVideo){firstVideo=true;Stage.event("first live video access unit seen in the shared slot");}
            } else if(videoActive&&now-videoAccepted>VIDEO_STALE_MS){videoActive=false;Stage.inc(Stage.VIDEO_STALE_RESETS);}
        } catch(Throwable ignored){Stage.inc(Stage.VIDEO_HEADER_BAD);if(videoActive&&now-videoAccepted>VIDEO_STALE_MS){videoActive=false;Stage.inc(Stage.VIDEO_STALE_RESETS);}}
        Stage.set(Stage.VIDEO_ACTIVE_NOW,videoActive?1:0);
        KombiMapOwner.update(videoActive);
    }
    private static int[] readVideoHeader() throws Exception {
        byte[] bytes=new byte[28];FileInputStream input=new FileInputStream(new File(VIDEO_PATH));int used=0;
        try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
        if(used!=bytes.length)throw new Exception("short video header");
        int[] result=new int[7];for(int i=0;i<result.length;i++)result[i]=le32(bytes,i*4);
        if((result[0]&1)!=0||result[1]!=VIDEO_MAGIC||result[2]!=1||result[4]<0||result[4]>250000)throw new Exception("bad video header");
        byte[] sequenceBytes=new byte[4];input=new FileInputStream(new File(VIDEO_PATH));used=0;
        try{while(used<4){int n=input.read(sequenceBytes,used,4-used);if(n<0)break;used+=n;}}finally{input.close();}
        if(used!=4||le32(sequenceBytes,0)!=result[0])throw new Exception("torn video header");
        return result;
    }
    private static int le32(byte[] b,int at){return (b[at]&255)|((b[at+1]&255)<<8)|((b[at+2]&255)<<16)|(b[at+3]<<24);}
}
