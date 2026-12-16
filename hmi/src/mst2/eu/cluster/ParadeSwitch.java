package mst2.eu.cluster;

import java.io.File;

/**
 * The symbol parade, to try on the cluster which BAP main elements it really draws (off by default, nothing to do unless the marker file exists).
 *
 * Marker: a file named mst2-eu-parade in the root of the SD card (/sdc0 or /sdc1; looked for the same way as the kill switch files of Guard, existence
 * only, the file is never created, read or deleted here). While it exists, the bundle is not locked (kill switch / boot-loop breaker / the arrow switch /dev/shmem/mst2-eu-feat-arrows set to 0: then the HMI draws nothing at all), no phone route
 * is active and the factory navigation does not guide, the parade runs ONCE: the main
 * elements 1..31, each with the directions 0, left (64) and right (192), 2.5 s per step (93 steps, about 3 min 52 s), drawn through the same write path
 * as the guidance (list 751 + the BAP values + property 732, see Publisher.parade); the text line of the cluster carries "#13 L" (element, direction) so
 * the number can be read off the display. At the end, or when anything forbids it (the marker file goes, a phone route becomes active, the factory
 * navigation starts, the bundle is locked) everything is taken back. It does not start again until the marker file has been seen gone and is there again.
 * An exception ends only the parade (counter parade_errors); nothing else of the bundle is touched, nothing is written to /persistence.
 *
 * The state machine is Maneuver.Parade (pure, the clock handed in); this class is the glue: the marker poll, the permission, the counters.
 */
final class ParadeSwitch {
    static final String NAME="mst2-eu-parade";
    static final String[] FILES={"/sdc0/"+NAME,"/sdc1/"+NAME};
    static final long POLL_MS=2000;

    private final Maneuver.Parade runner=new Maneuver.Parade();
    private boolean there;
    private long polledAt;
    private int runs,done,aborts;

    /** true: at least one of the files exists (existence only; the same pattern as Guard.anyExists, own copy so that Guard stays as it is). */
    static boolean anyExists(String[] paths){
        for(int i=0;i<paths.length;i++){try{if(new File(paths[i]).exists())return true;}catch(Throwable ignored){}}
        return false;
    }

    /**
     * One reader round (every 250 ms), after the lock and the boot checks. Never throws.
     * @param locked      the bundle must stay out of the way (kill switch, boot-loop breaker or the arrow switch off: the reader calls with true then)
     * @param routeActive the file of the RGI part says a phone route is active
     */
    void update(long now,boolean locked,boolean routeActive){
        try{
            if(polledAt==0||now<polledAt||now-polledAt>=POLL_MS){polledAt=now;there=anyExists(FILES);Stage.set(Stage.PARADE_FILE_NOW,there?1:0);}
            boolean allowed=!locked&&!routeActive&&!(there&&Publisher.factoryGuides());
            int action=runner.tick(now,there,allowed);
            if(action==Maneuver.Parade.SHOW)Publisher.parade(runner.main(),runner.direction(),runner.label());
            else if(action==Maneuver.Parade.CLEAR)Publisher.paradeEnd(true);   // takes back the symbol of the parade only: a frame of the real guidance written after it stays
            sync();
        }catch(Throwable error){
            Stage.inc(Stage.PARADE_ERRORS);
            try{runner.abort();Publisher.paradeEnd(true);}catch(Throwable ignored){}
            try{sync();}catch(Throwable ignored){}
        }
    }

    /** The bundle goes idle (kill switch): a running parade ends; Publisher.clear() has taken the display back. */
    void stop(){
        try{runner.abort();sync();}catch(Throwable ignored){}
    }

    private void sync(){
        Stage.set(Stage.PARADE_STEP_NOW,runner.progress());
        if(runner.runs()!=runs){Stage.set(Stage.PARADE_RUNS,runner.runs());Stage.event("symbol parade started");runs=runner.runs();}
        if(runner.done()!=done){Stage.set(Stage.PARADE_DONE,runner.done());Stage.event("symbol parade done");done=runner.done();}
        if(runner.aborts()!=aborts){Stage.set(Stage.PARADE_ABORTS,runner.aborts());Stage.event("symbol parade stopped early");aborts=runner.aborts();}
    }
}
