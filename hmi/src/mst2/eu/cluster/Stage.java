package mst2.eu.cluster;

import java.io.File;
import java.io.FileOutputStream;

/**
 * Diagnosis counters of the HMI bundle (beta.15), the counterpart of include/dcc_stage.h of the native parts.
 *
 *   /dev/shmem/mst2-eu-stage-hmi.txt      "# mst2-eu stage v1 hmi t=&lt;ms since the bundle started&gt;" then one name=value per line, rewritten every 2 s
 *   /dev/shmem/mst2-eu-stage-events.log   shared with the native parts, one line per event, append only, stops at EVENT_LIMIT bytes
 *                                         ("t=&lt;ms since the bundle started&gt; hmi &lt;text&gt;": the time base differs from the native parts, the ORDER of the
 *                                         lines in the file is the common timeline)
 *
 * Only counts and fixed words, never data of the phone or of the car. A failing write is ignored; nothing here can disturb the bundle.
 * The counters are plain ints written from the reader thread and the ASL thread; a torn read in the diagnosis does not matter.
 */
final class Stage {
    static final String FILE="/dev/shmem/mst2-eu-stage-hmi.txt";
    static final String EVENTS="/dev/shmem/mst2-eu-stage-events.log";
    static final int EVENT_LIMIT=7000;

    static final int STARTED=0,TICKS=1,STATE_READ_OK=2,STATE_READ_FAILED=3,STATE_CHANGES=4,STATE_PUBLISHED=5,STATE_STALE_RESETS=6,PUBLISH_OK=7,PUBLISH_ERRORS=8,
        VIDEO_HEADER_OK=9,VIDEO_HEADER_BAD=10,VIDEO_SEQUENCE_CHANGES=11,VIDEO_ACTIVE_NOW=12,VIDEO_STALE_RESETS=13,MAP_HIDE_SENT=14,MAP_SHOW_SENT=15,
        MAP_DISPATCH_ERRORS=16,KILL_SWITCH_SEEN=17,BOOT_CONFIRMED=18;
    static final String[] NAMES={"bundle_started","reader_rounds","state_reads_ok","state_reads_failed","state_changes","state_published","state_stale_resets",
        "publish_ok","publish_errors","video_header_ok","video_header_bad","video_sequence_changes","video_active_now","video_stale_resets","map_hide_sent",
        "map_show_sent","map_dispatch_errors","kill_switch_seen","boot_confirmed"};
    private static final int[] VALUES=new int[NAMES.length];
    private static final long START=System.currentTimeMillis();

    private Stage(){}

    static void inc(int index){if(index>=0&&index<VALUES.length&&VALUES[index]<Integer.MAX_VALUE)VALUES[index]++;}
    static void set(int index,int value){if(index>=0&&index<VALUES.length)VALUES[index]=value;}
    static int get(int index){return index>=0&&index<VALUES.length?VALUES[index]:0;}

    /** The text of the counter file for a time (milliseconds since the bundle started). */
    static String render(long ms){
        StringBuffer text=new StringBuffer(512);
        text.append("# mst2-eu stage v1 hmi t=").append(ms).append('\n');
        for(int i=0;i<NAMES.length;i++)text.append(NAMES[i]).append('=').append(VALUES[i]).append('\n');
        return text.toString();
    }

    static void write(){
        try{
            FileOutputStream out=new FileOutputStream(FILE);
            try{out.write(render(System.currentTimeMillis()-START).getBytes("US-ASCII"));}finally{out.close();}
        }catch(Throwable ignored){}
    }

    static String line(long ms,String text){return "t="+ms+" hmi "+text+"\n";}

    static void event(String text){
        try{
            File file=new File(EVENTS);
            if(file.length()>=EVENT_LIMIT)return;
            FileOutputStream out=new FileOutputStream(EVENTS,true);
            try{out.write(line(System.currentTimeMillis()-START,text).getBytes("US-ASCII"));}finally{out.close();}
        }catch(Throwable ignored){}
    }
}
