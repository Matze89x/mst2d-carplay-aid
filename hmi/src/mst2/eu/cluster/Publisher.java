package mst2.eu.cluster;

import de.vw.mib.asl.api.navbap.ASLNavBAPAPI;
import de.vw.mib.asl.api.navbap.ASLNavBAPFactory;
import de.vw.mib.asl.api.navigation.guidance.ASLCalculationState;
import de.vw.mib.asl.api.navigation.guidance.ASLNavigationGuidanceAPI;
import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.framework.api.framework.Services;
import de.vw.mib.asl.framework.internal.framework.GenericCollector;
import de.vw.mib.asl.internal.navigation.guidance.ASLNavGuidanceDP;

/* Writes the guidance of the phone into the stock BAP values (ASLNavBAPAPI, the interface the factory navigation uses). What is written, in which order and
 * when nothing is written is decided by Snapshot.Plan (pure, tested on the host); this class only carries the decision to the stock calls on the ASL thread.
 *
 * The "empty" values are only written when we wrote something before: an empty snapshot of the RGI part (nothing active, e.g. at start) must
 * not overwrite what the factory navigation has put there. While the instructions file of the native part says "carplay" (suppress(true), see
 * ClusterRules.instructionsCarplay) the phone draws its own guidance and no active snapshot is written; the empty values (clear) still pass, so what was
 * written before the change can be taken back. While the factory navigation itself guides or calculates nothing is written at all (factoryGuides()).
 *
 * Threads: the reader thread (StateReader / ArrowChain) only queues jobs (ASLThreadSwitch.enqueue: an unbounded LinkedBlockingQueue, offer() never blocks); every call of
 * the stock and every touch of the Plan happens inside such a job on the ASL thread. What the ASL thread wrote last is handed back to the reader thread for its number
 * trace through two volatile fields (shown(), shownWhy()): the frame object is never changed after it was written. */
final class Publisher {
    private static final int ROUTE_STATE=732,MANEUVER_LIST=751,UNIT_AUTO=255;
    /** what was written, the street memory, the distance gate (touched on the ASL thread only) */
    private static final Snapshot.Plan PLAN=new Snapshot.Plan();
    /** true while the guidance of the phone must not be published (set by the state reader, read on the reader and the ASL thread) */
    private static volatile boolean suppressed;
    /** true while the symbol parade owns the display: an empty state of the file must not wipe the symbol (set and read on the reader thread, the job only follows the queue) */
    private static volatile boolean paradeOn;
    /** the street line rule (see Snapshot.Plan.currentFirst); set by the reader thread, copied into the Plan by every job */
    private static volatile boolean currentFirst;
    /** the whole instruction in the street line (see Snapshot.Plan.fullText) */
    private static volatile boolean fullText=true;
    /** what happens to a long text (see Snapshot.Plan.lines) */
    private static volatile char lines='a';
    /** what the ASL thread wrote last: the frame (null = nothing shown) and, when nothing is shown, why (ArrowChain.WHY_*) */
    private static volatile Snapshot.Frame shownFrame;
    private static volatile int shownWhy;
    static void suppress(boolean on){suppressed=on;}
    static boolean suppressed(){return suppressed;}
    static void turnToCurrentFirst(boolean on){currentFirst=on;}
    static void fullText(boolean on){fullText=on;}
    static void lines(char way){lines=way;}
    private static volatile char turnWhen='s';private static volatile int followM=-1;
    /** 0.5.2.13: the menu rows "Turn arrow" and "Straight-ahead arrow" (see Snapshot.Plan). */
    static void gate(char when,int follow){turnWhen=when;followM=follow;}
    static Snapshot.Frame shown(){return shownFrame;}
    static int shownWhy(){return shownWhy;}

    /** Takes back everything that was written (and ends a parade). Always passes, also while suppressed. */
    static void clear(){clear(ArrowChain.WHY_OTHER);}
    static void clear(int why){paradeOn=false;enqueue(new Snapshot(),why);}

    static void send(final Snapshot state){send(state,ArrowChain.WHY_NONE);}
    /** @param why the reason when the state is not drawn (ArrowChain.WHY_*), only for the trace */
    static void send(final Snapshot state,int why){
        if(state.publishable()&&suppressed)return;   // the phone shows the guidance itself: nothing active is published
        if(paradeOn&&!state.publishable())return;   // the parade shows a symbol: an empty state must not take it back
        enqueue(state,why);
    }

    /** One symbol of the parade (see ParadeSwitch): drawn through the same write path as the guidance. */
    static void parade(final int main,final int direction,final String label){
        paradeOn=true;
        post(new Runnable(){public void run(){try{
            count(PLAN.parade(main,direction,label,factoryGuides(),System.currentTimeMillis(),new StockSink()));
            shownFrame=PLAN.last();shownWhy=ArrowChain.WHY_NONE;
        }catch(Throwable error){failed(error);}}});
    }

    /** The parade is over: the display is released and, when takeBack is set, the symbol of the parade is taken back (a frame of the real guidance written after it stays). */
    static void paradeEnd(final boolean takeBack){
        paradeOn=false;
        if(!takeBack)return;
        post(new Runnable(){public void run(){try{
            count(PLAN.takeBack(System.currentTimeMillis(),new StockSink()));
            shownFrame=PLAN.last();shownWhy=ArrowChain.WHY_OTHER;
        }catch(Throwable error){failed(error);}}});
    }

    private static void enqueue(final Snapshot state,final int why){
        post(new Runnable(){public void run(){try{
            if(state.publishable()&&suppressed)return;   // suppressed after this job was queued
            PLAN.currentFirst=currentFirst;PLAN.fullText=fullText;PLAN.lines=lines;PLAN.turnWhen=turnWhen;PLAN.followM=followM;
            int result=PLAN.apply(state,suppressed,factoryGuides(),System.currentTimeMillis(),new StockSink());
            count(result);
            record(result,why);
        }catch(Throwable error){failed(error);}}});
    }

    /** Hands what is shown now to the reader thread (for its trace). */
    private static void record(int result,int why){
        Snapshot.Frame frame=PLAN.last();
        if(result==Snapshot.Plan.YIELDED){shownFrame=null;shownWhy=ArrowChain.WHY_FACTORY;}
        else if(result==Snapshot.Plan.SUPPRESSED){shownFrame=null;shownWhy=ArrowChain.WHY_INSTRUCTIONS;}
        else if(frame!=null){shownFrame=frame;shownWhy=ArrowChain.WHY_NONE;}
        else{shownFrame=null;shownWhy=why;}
    }

    private static void post(Runnable job){
        try{services().getASLThreadSwitch().enqueue(job);}
        catch(Throwable error){Stage.inc(Stage.PUBLISH_ERRORS);System.out.println("[mst2-eu-rgi] ASL unavailable: "+error);}
    }

    private static void count(int result){
        if(result==Snapshot.Plan.WRITTEN)Stage.inc(Stage.PUBLISH_OK);
        else if(result==Snapshot.Plan.CLEARED){Stage.inc(Stage.PUBLISH_OK);Stage.inc(Stage.PUBLISH_CLEARS);}
        else if(result==Snapshot.Plan.SKIPPED_EMPTY)Stage.inc(Stage.PUBLISH_EMPTY_SKIPPED);
    }

    private static void failed(Throwable error){
        Stage.inc(Stage.PUBLISH_ERRORS);
        if(Stage.get(Stage.PUBLISH_ERRORS)==1)System.out.println("[mst2-eu-rgi] publish failed: "+error);
    }

    /**
     * true while the factory navigation guides or calculates a route: it owns the cluster values then and nothing of the phone is written. Read from the datapool
     * singleton of the stock navigation (the same state the stock BAP code is fed from); nothing is created, nothing is called, any error means "does not guide".
     */
    static boolean factoryGuides(){
        try{
            ASLNavGuidanceDP data=ASLNavGuidanceDP.getInstance();
            if(data.getGuidanceState()==ASLNavigationGuidanceAPI.GUIDANCE_STATE_GUIDING)return true;
            ASLCalculationState[] calculation=data.getCalculationState();
            return calculation!=null&&calculation.length>0&&calculation[0]!=null&&calculation[0].getCalculationState()==ASLNavigationGuidanceAPI.CALCULATION_STATE_CALCULATING;
        }catch(Throwable error){return false;}
    }

    private static Services services(){return ASLFrameworkFactory.getASLFrameworkAPI().getServices();}

    /** The stock calls, in the order Snapshot.Frame writes them (list 751, the BAP values, property 732 last). */
    private static final class StockSink implements Snapshot.Sink {
        private final Services svc=services();
        private final ASLNavBAPAPI api=ASLNavBAPFactory.getNavBAPApi();
        public void maneuverRow(int main,int direction,String sides){
            GenericCollector item=new GenericCollector();
            item.setIntItem(0,main);item.setIntItem(1,direction);item.setIntItem(2,0);item.setStringItem(3,sides);
            svc.getASLListManager().getGenericASLList(MANEUVER_LIST).updateList(new Object[]{item});
        }
        public void distanceToNextManeuver(int distance,boolean barOn,int bar){api.updateBapDistanceToNextManeuver(distance,0,barOn,bar);}
        public void turnToInfo(String street,String sign){api.updateBapTurnToInfo(street,sign);}
        public void remainingTime(long seconds){api.updateBapTimeToDestinationRTT(seconds);}
        public void remainingTimeUnknown(){api.updateBapTimeToDestination2(-1,-1,0);}
        /** The third value is what the factory navigation passes for the guidance info 0 (destinationType 0; it is the only entry of a route without stopover):
         * true [read in the bytecode of HsmTargetBap.updateDistanceTime]. What the cluster does with it is UNBELEGT. */
        public void distanceToDestination(int meters){api.updateBapDistanceToDestination(meters,UNIT_AUTO,true);}
        public void laneGuidance(LaneData[] lanes,boolean on){api.updateBapLaneGuidance(lanes,on);}
        public void routeState(int value){svc.getASLPropertyManager().valueChangedInteger(ROUTE_STATE,value);}
    }
}
