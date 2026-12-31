package mst2.eu.cluster;

import java.io.File;

/* The debug switch (beta.35): counters, events, traces and the record of the drive are written only when a marker file is found, so a radio in daily use
 * writes nothing of that kind. Marker: a file named mst2-eu-debug (or mst2-eu-debug.txt) in the top folder of the SD card, or /dev/shmem/mst2-eu-debug.
 * It is looked for from the first question on, at most every two seconds, for LOOK_MS (the card is mounted some time after the start); found once it
 * stays on until the radio is switched off, not found in that time it stays off. The native parts follow the same rule (include/dcc_stage.h).
 * beta.51: when the file is found on the card, the RAM mark is written as well (the native parts look there first).
 * Files other parts need to work are not touched by this switch. On a computer (no /dev/shmem: the tests) it is always on. */
final class Debug {
    static final String RAM="/dev/shmem/mst2-eu-debug";
    static final String[] MARKS={RAM,"/sdc1/mst2-eu-debug","/sdc1/mst2-eu-debug.txt","/sdc2/mst2-eu-debug","/sdc2/mst2-eu-debug.txt","/sdc0/mst2-eu-debug","/sdc0/mst2-eu-debug.txt"};
    static final long LOOK_MS=180000L,EVERY_MS=2000L;
    static final int ON=1,OPEN=0,OFF=-1;
    private static final Debug REAL=new Debug(MARKS);
    private static final boolean RADIO=new File("/dev/shmem").isDirectory();

    private final String[] marks;
    private int state;
    private long first,looked;
    private boolean asked;
    Debug(String[] marks){this.marks=marks;}

    /** ON, OPEN (not known yet) or OFF, for a time in milliseconds. */
    synchronized int state(long now){
        if(state!=OPEN)return state;
        if(!asked){asked=true;first=now;looked=now-EVERY_MS;}
        if(now-looked>=EVERY_MS||now-first>=LOOK_MS){
            looked=now;
            for(int i=0;i<marks.length;i++){
                try{
                    if(new File(marks[i]).isFile()){
                        // beta.51: found on the card: leave the RAM mark (first place of the list, gone when the radio is switched off), so that the
                        // native parts, which look at their own moments, come to the same answer
                        if(i>0){try{new java.io.FileOutputStream(marks[0]).close();}catch(Throwable ignored){}}
                        return state=ON;
                    }
                }catch(Throwable ignored){}
            }
            if(now-first>=LOOK_MS)return state=OFF;
        }
        return OPEN;
    }

    /** The rule of this radio; on a computer always ON. */
    static int now(){return RADIO?REAL.state(System.currentTimeMillis()):ON;}
    static boolean on(){return now()==ON;}
}
