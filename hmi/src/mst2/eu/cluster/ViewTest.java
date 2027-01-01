package mst2.eu.cluster;

import java.io.File;

/* 0.5.1: the parts that follow the view of the cluster (ClusterView, and in the CarPlay part the second view area) have not run on a radio yet. The
 * package is delivered with the debug file on card 1, so the debug file alone must not switch them on. They need a second, empty file named
 * mst2-eu-viewtest (or mst2-eu-viewtest.txt) in the top folder of the SD card, or /dev/shmem/mst2-eu-viewtest, AND the debug file. The CarPlay part
 * follows the same rule (include/dcc_viewarea.h). Looked for at most every LOOK_MS; nothing is written. */
final class ViewTest {
    static final String[] MARKS={"/dev/shmem/mst2-eu-viewtest","/sdc1/mst2-eu-viewtest","/sdc1/mst2-eu-viewtest.txt","/sdc2/mst2-eu-viewtest","/sdc2/mst2-eu-viewtest.txt","/sdc0/mst2-eu-viewtest","/sdc0/mst2-eu-viewtest.txt"};
    static final long LOOK_MS=10000L;
    private static long looked;
    private static boolean asked,there;

    static boolean found(String[] marks){
        for(int i=0;i<marks.length;i++){
            try{if(new File(marks[i]).isFile())return true;}catch(Throwable ignored){}
        }
        return false;
    }

    /** Both files: the debug file and the test file. */
    static boolean allowed(boolean debug,boolean test){return debug&&test;}

    static synchronized boolean on(){
        if(!Debug.on())return false;
        long now=System.currentTimeMillis();
        if(!asked||now-looked>=LOOK_MS||now<looked){asked=true;looked=now;there=found(MARKS);}
        return allowed(true,there);
    }
}
