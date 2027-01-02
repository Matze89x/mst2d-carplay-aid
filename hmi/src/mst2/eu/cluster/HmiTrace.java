package mst2.eu.cluster;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.Calendar;
import java.util.Date;
import java.util.TimeZone;

/**
 * The number trace of the arrow part of the HMI: /dev/shmem/mst2-eu-hmi.trace (RAM, never /persistence). Written by the reader thread, never by the ASL thread.
 * The card logger copies every /dev/shmem/mst2-eu-* file, so no installer change is needed.
 *
 * One line per change of what is published, at most one per second, and one as a sign of life every 10 s:
 *   c=HHMMSS main=M dir=D dist=N bar=B rtt=R dest=E ln=L why=W
 * c = clock of the radio (only to match a photo of the cluster, which shows the time, to a line), main/dir = the maneuver symbol and its direction byte,
 * dist = metres to the maneuver (-1 unknown), bar = countdown bar percent (-1 = off), rtt = remaining seconds (-1 unknown), dest = metres to the destination
 * (-1 unknown), ln = number of lane rows, why = publish | gate (the "follow the road" symbol because the maneuver is far) | clear:state0 | clear:silence |
 * clear:switch | clear:instructions | clear:disconnect | clear:selfoff | clear:factory | clear:other | clear:idle | clear:none.
 * The file starts with a line "S z=MINUTES" (offset of the clock of the radio from UTC, so that c= can be placed in time) once per start of the bundle.
 * NUMBERS AND FIXED WORDS ONLY: never a street, a destination or a coordinate. At 16 KiB the file is emptied and goes on with the header line "R" (no rename: it
 * did not work in the radio).
 *
 * Pure apart from the file: the clock is handed in. A failing write is counted (hmi_trace_errors) and never thrown; anything else that goes wrong is a real error
 * and passes to the caller (the arrow chain counts it and may switch the arrow part off, see ArrowChain).
 */
final class HmiTrace {
    static final String FILE="/dev/shmem/mst2-eu-hmi.trace";
    /** the file never gets longer than this (bytes) */
    static final int LIMIT=16384;
    static final long MIN_GAP_MS=1000,HEARTBEAT_MS=10000;
    /** 0.5.3.9: while nothing is published (a "clear" line that repeats) the sign of life comes only this often. A log from a car showed why: after a drive
     *  the radio stayed on, the clear line was repeated every 10 s, the file reached its limit and was emptied - the record of the drive was gone. */
    static final long IDLE_HEARTBEAT_MS=300000;
    /** 0.5.3.9: what the file held before it is emptied goes here (written, not renamed: a rename did not work in the radio). */
    static final String OLD_SUFFIX=".1";

    private final String path;
    private final TimeZone zone;
    private String lastKey;
    private long lastAt,failedAt;
    private boolean started,failed;

    HmiTrace(String path,TimeZone zone){this.path=path;this.zone=zone;}

    /** "HHMMSS" of a time in a zone (zero padded). */
    static String clock(long ms,TimeZone zone){
        Calendar c=Calendar.getInstance(zone);c.setTime(new Date(ms));
        return two(c.get(Calendar.HOUR_OF_DAY))+two(c.get(Calendar.MINUTE))+two(c.get(Calendar.SECOND));
    }
    private static String two(int n){return n<10?"0"+n:String.valueOf(n);}

    /** Minutes the clock of the zone is ahead of UTC at a time. */
    static int offsetMinutes(long ms,TimeZone zone){
        Calendar c=Calendar.getInstance(zone);c.setTime(new Date(ms));
        return (c.get(Calendar.ZONE_OFFSET)+c.get(Calendar.DST_OFFSET))/60000;
    }

    /** The text of one line (without the newline). */
    static String line(long now,TimeZone zone,int main,int dir,int dist,int bar,int rtt,int dest,int lanes,String why){
        return "c="+clock(now,zone)+" main="+main+" dir="+dir+" dist="+dist+" bar="+bar+" rtt="+rtt+" dest="+dest+" ln="+lanes+" why="+why;
    }

    /**
     * One look at what is published now. Writes a line when the values or the reason changed (at most one per MIN_GAP_MS; a change that has to wait is written
     * at the first look after the gap, with the values of that moment) or when HEARTBEAT_MS passed since the last line. Returns true when a line was written.
     */
    boolean observe(long now,int main,int dir,int dist,int bar,int rtt,int dest,int lanes,String why){
        if(failed&&now>=failedAt&&now-failedAt<HEARTBEAT_MS)return false;   // a failed write: the next try after the pause (the disk is not hammered)
        String key=main+","+dir+","+dist+","+bar+","+rtt+","+dest+","+lanes+","+why;
        boolean back=started&&now<lastAt;   // the clock went back: no reason to wait for it to catch up
        boolean changed=lastKey==null||!key.equals(lastKey);
        boolean gap=!started||back||now-lastAt>=MIN_GAP_MS;
        boolean idle=!changed&&main==0&&why!=null&&why.startsWith("clear");
        boolean beat=started&&(back||now-lastAt>=(idle?IDLE_HEARTBEAT_MS:HEARTBEAT_MS));
        if(!(changed&&gap)&&!beat)return false;
        boolean wrote=append(now,line(now,zone,main,dir,dist,bar,rtt,dest,lanes,why),!started);
        if(!wrote){failed=true;failedAt=now;return false;}
        failed=false;started=true;lastKey=key;lastAt=now;
        return true;
    }

    /** Copies the full file to path + OLD_SUFFIX before it is emptied; a failure only costs the old lines. */
    private void keep(File file,int size){
        try{
            byte[] old=new byte[Math.min(size,LIMIT)];int used=0;
            java.io.FileInputStream in=new java.io.FileInputStream(file);
            try{while(used<old.length){int n=in.read(old,used,old.length-used);if(n<0)break;used+=n;}}finally{in.close();}
            FileOutputStream out=new FileOutputStream(path+OLD_SUFFIX);
            try{out.write(old,0,used);}finally{out.close();}
        }catch(IOException problem){Stage.inc(Stage.HMI_TRACE_ERRORS);}
    }

    /** Appends a line (and, at the very first one, the start line). Emptying the file first when the line would not fit. Returns false when the write failed. */
    private boolean append(long now,String text,boolean first){
        if(!Debug.on())return true;   // no debug marker: nothing is written, and that is no failure
        try{
            String start=first?"S z="+offsetMinutes(now,zone)+"\n":"";
            byte[] bytes=(start+text+"\n").getBytes("US-ASCII");
            File file=new File(path);
            long size=file.exists()?file.length():0;
            if(size+bytes.length>LIMIT){
                keep(file,(int)size);
                FileOutputStream restart=new FileOutputStream(path);   // opened for writing without append: the file is emptied
                try{restart.write("R\n".getBytes("US-ASCII"));}finally{restart.close();}
                Stage.inc(Stage.HMI_TRACE_RESETS);
            }
            FileOutputStream out=new FileOutputStream(path,true);
            try{out.write(bytes);}finally{out.close();}
            Stage.inc(Stage.HMI_TRACE_LINES);
            return true;
        }catch(IOException problem){
            Stage.inc(Stage.HMI_TRACE_ERRORS);
            return false;
        }
    }
}
