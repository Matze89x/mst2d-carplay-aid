package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;

/**
 * What the native video part says about its carrier mode (beta.25), read only.
 *
 * In carrier mode the factory keeps writing its own constant-rate stream into the cluster video device and the native part only exchanges the
 * payload of that stream for the phone picture. Two consequences for this bundle (measured on the working Delphi system): a display cycle
 * (rate 0 and back) would be a visible dropout exactly when the picture starts, and a still picture is no sign that the phone is gone.
 *
 * File: /dev/shmem/mst2-eu-carrier.state, written by the native video part about once a second (see include/dcc_stage.h): the first line is
 * "# mst2-eu stage v1 carrier t=&lt;ms&gt;", then one name=value per line. Used here: enabled (the carrier may act), session_now (a carrier
 * session runs now), state (0 pass, 1 armed, 2 takeover, 3 hold phone, 4 return hold). The file is rewritten in place, so a read can see it
 * empty or cut; such a read is counted and ignored. A missing file, an unreadable file or one whose t= value stopped changing for FRESH_MS
 * means "no carrier": the behaviour then is the one of the own stream.
 *
 * Nothing here blocks or throws; the numbers go to the stage counters.
 */
final class CarrierState {
    static final String FILE="/dev/shmem/mst2-eu-carrier.state";
    static final long READ_MS=500,FRESH_MS=4000;
    static final int MAX_BYTES=16384;
    static final int STATE_PASS=0,STATE_ARMED=1,STATE_TAKEOVER=2,STATE_HOLD_PHONE=3,STATE_RETURN_HOLD=4;
    /** indexes of the result of parse() */
    static final int P_TIME=0,P_ENABLED=1,P_SESSION=2,P_STATE=3,P_LENGTH=4;

    private static boolean have,enabled,session;
    private static int state=-1;
    private static long seenTime=-1,seenAt,readAt;

    private CarrierState(){}

    /**
     * The numbers of a state file text: {time, enabled, session_now, state}, -1 for a missing item; null when it is not a state file of the carrier
     * (head line missing or no t= value).
     */
    static long[] parse(String text){
        if(text==null)return null;
        int end=text.indexOf('\n');
        if(end<0)end=text.length();
        String head=text.substring(0,end);
        if(!head.startsWith("# mst2-eu stage v1 carrier t="))return null;
        long[] result=new long[P_LENGTH];
        for(int i=0;i<result.length;i++)result[i]=-1;
        result[P_TIME]=number(head.substring("# mst2-eu stage v1 carrier t=".length()));
        if(result[P_TIME]<0)return null;
        int at=end+1;
        while(at>0&&at<text.length()){
            int next=text.indexOf('\n',at);
            if(next<0)next=text.length();
            String line=text.substring(at,next);
            int eq=line.indexOf('=');
            if(eq>0){
                String key=line.substring(0,eq);
                if(key.equals("enabled"))result[P_ENABLED]=number(line.substring(eq+1));
                else if(key.equals("session_now"))result[P_SESSION]=number(line.substring(eq+1));
                else if(key.equals("state"))result[P_STATE]=number(line.substring(eq+1));
            }
            at=next+1;
        }
        return result;
    }

    /** A decimal number, -1 when it is none (or too long). */
    private static long number(String text){
        text=text.trim();
        if(text.length()==0||text.length()>12)return -1;
        long value=0;
        for(int i=0;i<text.length();i++){
            char c=text.charAt(i);
            if(c<'0'||c>'9')return -1;
            value=value*10+(c-'0');
        }
        return value;
    }

    /** Called every tick of the state reader; looks at the file at most every READ_MS. */
    static synchronized void poll(long now){
        if(readAt!=0&&now>=readAt&&now-readAt<READ_MS)return;
        readAt=now;
        try{
            File file=new File(FILE);
            long length=file.length();
            if(length<=0||length>MAX_BYTES){
                if(file.exists())Stage.inc(Stage.CARRIER_READ_FAILED);
                return;
            }
            byte[] bytes=new byte[(int)length];
            FileInputStream input=new FileInputStream(file);
            int used=0;
            try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
            long[] values=parse(new String(bytes,0,used,"US-ASCII"));
            if(values==null){Stage.inc(Stage.CARRIER_READ_FAILED);return;}
            Stage.inc(Stage.CARRIER_READ_OK);
            accept(values,now);
        }catch(Throwable ignored){Stage.inc(Stage.CARRIER_READ_FAILED);}
    }

    /** The numbers of one good read (test hook as well). */
    static synchronized void accept(long[] values,long now){
        if(!have||values[P_TIME]!=seenTime){seenTime=values[P_TIME];seenAt=now;}
        have=true;
        enabled=values[P_ENABLED]==1;
        session=values[P_SESSION]==1;
        state=(int)values[P_STATE];
        publish(now);
    }

    /** Everything forgotten (tests, bundle stop). */
    static synchronized void reset(){have=false;enabled=false;session=false;state=-1;seenTime=-1;seenAt=0;readAt=0;Stage.set(Stage.CARRIER_MODE_NOW,0);Stage.set(Stage.CARRIER_ALIVE_NOW,0);}

    private static boolean fresh(long now){return have&&now>=seenAt&&now-seenAt<=FRESH_MS;}

    /** true: the native part carries the picture inside the factory stream (or is ready to): no display cycle for the take-over. */
    static synchronized boolean carrier(long now){return fresh(now)&&(enabled||session);}

    /** true: the carrier is exchanging stream content right now, so a still picture is not a lost phone. */
    static synchronized boolean alive(long now){return fresh(now)&&session&&state==STATE_TAKEOVER;}

    private static void publish(long now){
        Stage.set(Stage.CARRIER_MODE_NOW,carrier(now)?1:0);
        Stage.set(Stage.CARRIER_ALIVE_NOW,alive(now)?1:0);
    }

    /** Every tick after poll(): the counters follow time as well (the file may have gone stale). */
    static synchronized void tickStage(long now){publish(now);}
}
