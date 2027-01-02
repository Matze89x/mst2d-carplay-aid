package mst2.eu.cluster;

/**
 * The arrow part of the state reader: read the state file of the RGI part, parse it, hand it to the Publisher, take it back when it must go, and trace it.
 * One round per reader round (250 ms), on the reader thread. Everything it needs from the outside comes through Env, so the whole chain is tested on the host with
 * a fake clock and fake files (hmi/test: ChainCheck); StateReader hands the real files and the real Publisher. No stock class is touched here.
 *
 * What it does, in this order of priority:
 *  - SELFOFF: 5 exceptions inside 60 s switch only this part off for the rest of the run (counter guidance_selfoff, what was shown is taken back once). The video,
 *    gate and boot-protection part of the reader loop is not in here and goes on. A refused read or parse (missing, torn or out-of-range file) is no exception: it
 *    is the normal case of a file that is written in place; it is counted (state_reads_failed) and may make the state go stale.
 *  - SWITCH: the file /dev/shmem/mst2-eu-feat-arrows whose first character is "0" switches the arrow chain off (anything else, also no file, = on; a restart of the
 *    radio removes the file). Nothing is published, what was shown is taken back once. Only the arrows: the video path is not looked at here.
 *  - DISCONNECT: CarPlay is known to be not connected (the same question the video lease asks): nothing is published, what was shown is taken back once; when it
 *    is connected again the state file is read as new.
 *  - otherwise PUBLISH: the state file text goes through Snapshot.Watch (freshness) to the Publisher.
 * The files of the two switches are looked at every 2 s (one small RAM file each, read only when it is a regular file, so a pipe can never block the reader).
 * The file /dev/shmem/mst2-eu-feat-turnto decides the street line: first character "c" = the current street first, anything else = the street the maneuver leads into.
 *
 * "What was shown is taken back once" means: only when this chain handed over something that may be drawn since the last withdrawal (armed). The counters
 * clears_* count those withdrawals by reason (see Stage); the Publisher writes the empty values at most once for them.
 */
final class ArrowChain {
    static final String ARROWS_SWITCH="/dev/shmem/mst2-eu-feat-arrows",TURNTO_SWITCH="/dev/shmem/mst2-eu-feat-turnto",FULLTEXT_SWITCH="/dev/shmem/mst2-eu-feat-fulltext",LINES_SWITCH="/dev/shmem/mst2-eu-feat-lines";
    /** 0.5.2.13: turnwhen: first character e = earlier (twice as far), n = always the next maneuver, else as before. follow: 5 / 3 / 1 = the symbol "follow the road"
     *  only from 5, 3, 1 km before the maneuver, n = never, else always (as before). */
    static final String TURNWHEN_SWITCH="/dev/shmem/mst2-eu-feat-turnwhen",FOLLOW_SWITCH="/dev/shmem/mst2-eu-feat-follow";
    static final long FEATURE_POLL_MS=2000;

    /** Why something is not shown (the word in the trace is whyName). */
    static final int WHY_NONE=0,WHY_STATE0=1,WHY_SILENCE=2,WHY_SWITCH=3,WHY_INSTRUCTIONS=4,WHY_DISCONNECT=5,WHY_SELFOFF=6,WHY_FACTORY=7,WHY_OTHER=8,WHY_IDLE=9;
    private static final String[] WHY_NAMES={"none","state0","silence","switch","instructions","disconnect","selfoff","factory","other","idle"};
    static String whyName(int why){return why>=0&&why<WHY_NAMES.length?WHY_NAMES[why]:"other";}

    /** The seam to the outside world. */
    interface Env {
        /** The text of the state file; throws when it is missing, empty, too long or read short (a refused read, not an error). */
        String stateText() throws Exception;
        /** Modification time of the file as of the last stateText() (0 = the file system has none). */
        long stateModified();
        /** The first up to 16 bytes of a small RAM file as text, or null when it is missing, no regular file or unreadable. Never blocks. */
        String firstText(String path);
        /** true: CarPlay is known to be not connected. */
        boolean disconnected();
        /** true: the display offer says the phone draws the guidance itself (nothing active is published). */
        boolean suppressed();
        /** Hands a state to the Publisher; why = the reason when it is not drawn. */
        void send(Snapshot state,int why);
        /** Takes back what was shown (the Publisher writes the empty values once). */
        void clear(int why);
        /** The street line rule: true = the current street first. */
        void turnTo(boolean currentFirst);
        /** AID2 build: true = the whole instruction of the phone in the street line. */
        void fullText(boolean on);
        /** AID2 build: what happens to a long text (see Snapshot.Plan.lines). */
        void lines(char way);
        void gate(char when,int followMetres);
        /** 0.5.2.19: two marks for the yes/no record, "cp=F map=F" (see FlagTrace); null = not known. */
        String extra();
        /** What the ASL thread wrote last (null = nothing shown) and why it is not shown. */
        Snapshot.Frame shown();
        int shownWhy();
    }

    /** Five errors inside 60 s: one more than the chain forgives. */
    static final class ErrorWindow {
        static final int LIMIT=5;
        static final long WINDOW_MS=60000;
        private final long[] at=new long[LIMIT];
        private int count;

        /**
         * Records one error at a time. Returns true when this is the LIMIT-th within WINDOW_MS (a gap of exactly WINDOW_MS still counts as inside). A clock that went
         * back forgets the older errors (their age cannot be told any more).
         */
        boolean record(long now){
            if(count>0&&now<at[count-1])count=0;
            if(count==LIMIT){for(int i=1;i<LIMIT;i++)at[i-1]=at[i];count=LIMIT-1;}
            at[count++]=now;
            return count==LIMIT&&now-at[0]<=WINDOW_MS;
        }
    }

    /** The first character rules of the two switch files (pure). */
    static boolean arrowsOff(String text){return text!=null&&text.length()>0&&text.charAt(0)=='0';}
    static boolean currentFirst(String text){return text!=null&&text.length()>0&&text.charAt(0)=='c';}

    private static final int MODE_PUBLISH=0,MODE_SWITCH=1,MODE_DISCONNECT=2,MODE_SELFOFF=3,MODE_IDLE=4;
    private static final String[] MODE_WORDS={"publish","clear:switch","clear:disconnect","clear:selfoff","clear:idle"};

    private final Env env;
    private final HmiTrace trace;
    private final Snapshot.Watch watch=new Snapshot.Watch();
    private final ErrorWindow errors=new ErrorWindow();
    private long featuresAt;
    private boolean featuresRead,switchOff,turnToSet,currentFirst,fullText=true;
    private char lines='a';
    private char turnWhen='s';private int followM=-1;private boolean gateSet;
    private boolean selfOff,armed,firstState;
    private int mode=MODE_PUBLISH;

    /** @param trace the trace of the published values, or null for none */
    ArrowChain(Env env,HmiTrace trace){this.env=env;this.trace=trace;}
    /** 0.5.2.19: the yes/no record (FlagTrace); without it nothing of it is written. */
    private FlagTrace flags;
    private Snapshot lastState;
    ArrowChain withFlags(FlagTrace record){flags=record;return this;}

    /** true: the relay says a phone route is active (the symbol parade keeps out of the way). */
    boolean active(){return watch.active();}

    /** true: the arrow switch (S1) is off: the HMI draws nothing, the symbol parade included. */
    boolean switchedOff(){return mode==MODE_SWITCH;}

    /** The bundle goes idle (kill switch): nothing is remembered; the caller has taken the display back. */
    void idle(long now){
        watch.reset();armed=false;
        if(mode!=MODE_SELFOFF)mode=MODE_IDLE;
        traceRound(now);
    }

    /** The display offer changed to "carplay" and the caller took everything back: counted, and the chain knows nothing is shown any more. */
    void instructionsCleared(){
        armed=false;
        Stage.inc(Stage.CLEARS_INSTRUCTIONS);
    }

    /** One reader round. Never throws; an exception inside is counted and may switch the chain off (ErrorWindow). */
    void round(long now){
        try{
            step(now);
        }catch(Throwable error){
            failed(now,error);
        }
        try{
            traceRound(now);
        }catch(Throwable error){
            failed(now,error);   // a failing trace is a real error too, but its failed WRITE (an IOException) never gets here: HmiTrace counts and swallows it
        }
    }

    private void step(long now){
        if(selfOff){mode=MODE_SELFOFF;return;}
        pollFeatures(now);
        if(switchOff){withhold(MODE_SWITCH,now);return;}
        if(env.disconnected()){withhold(MODE_DISCONNECT,now);return;}
        if(mode!=MODE_PUBLISH)mode=MODE_PUBLISH;   // back: the freshness was reset on the way out (withhold, idle), so what the file says now is read as new
        String text;
        try{text=env.stateText();}
        catch(RuntimeException bug){throw bug;}
        catch(Exception refused){readFailed(now);return;}
        Stage.inc(Stage.STATE_READ_OK);
        // the RGI part rewrites the file at every message of the phone, also with equal content (a car standing still): a new modification time is a sign of life as
        // well. A file system without a usable modification time never changes it: the content rule then works as before.
        int action=watch.tick(text,env.stateModified(),now);
        if(action==Snapshot.Watch.PARSE){
            Snapshot state;
            try{state=Snapshot.parse(text);}
            catch(RuntimeException bug){throw bug;}
            catch(Exception refused){readFailed(now);return;}
            watch.parsed(text,state.active,now);
            deliver(state);
            Stage.inc(Stage.STATE_CHANGES);Stage.inc(Stage.STATE_PUBLISHED);
            Stage.set(Stage.RGI_STATE_NOW,state.state);
            for(int i=0;i<state.ignored;i++)Stage.inc(Stage.STATE_FIELDS_IGNORED);
            if(!firstState){firstState=true;Stage.event("first guidance state from the RGI part read, active="+(state.active?"1":"0"));}
        }else if(action==Snapshot.Watch.STALE){
            takeBack(WHY_SILENCE);Stage.inc(Stage.STATE_STALE_RESETS);
        }else if(action==Snapshot.Watch.REFRESH){
            Snapshot state;
            try{state=Snapshot.parse(text);}
            catch(RuntimeException bug){throw bug;}
            catch(Exception refused){readFailed(now);return;}
            deliver(state);watch.refreshed(now);Stage.inc(Stage.STATE_PUBLISHED);
        }
    }

    /** A read or a parse was refused: an active state that was not seen for STALE_MS is taken back, the next good read is parsed whatever it holds. */
    private void readFailed(long now){
        Stage.inc(Stage.STATE_READ_FAILED);
        if(watch.failed(now)){takeBack(WHY_SILENCE);Stage.inc(Stage.STATE_STALE_RESETS);}
    }

    /** Hands one parsed state to the Publisher; a state that is not drawn takes back what was shown, and the reason is counted. */
    private void deliver(Snapshot state){
        lastState=state;
        boolean show=state.publishable();
        int why=WHY_NONE;
        if(!show){
            why=reasonOf(state);
            if(armed){armed=false;countClear(why);}
        }
        env.send(state,why);
        if(show){
            Stage.inc(Stage.ARROWS_SENT);
            if(!env.suppressed())armed=true;   // while the phone draws the guidance itself nothing active is written, so nothing could be taken back later
        }
    }

    /** The reason a state that is not drawn gives (what the file says; the relay's own words are not in the file, only the state and the verdict). */
    static int reasonOf(Snapshot state){
        if(state.state==Snapshot.ROUTE_NONE)return WHY_STATE0;
        if(state.state==Snapshot.ROUTE_SET||state.state==Snapshot.ROUTE_REROUTING||state.state==Snapshot.ROUTE_ARRIVED)return WHY_SILENCE;   // hidden by a time limit of the relay
        return WHY_OTHER;   // 3, 4, 6: the phone calculates, locates or drives to the route
    }

    private void countClear(int why){
        if(why==WHY_STATE0)Stage.inc(Stage.CLEARS_STATE0);
        else if(why==WHY_SILENCE)Stage.inc(Stage.CLEARS_SILENCE);
        else if(why==WHY_SWITCH)Stage.inc(Stage.CLEARS_SWITCH);
        else if(why==WHY_DISCONNECT)Stage.inc(Stage.CLEARS_DISCONNECT);
        else Stage.inc(Stage.CLEARS_OTHER);
    }

    /** The state went stale (nothing seen for STALE_MS) or the reads kept failing: the Publisher is told once, the withdrawal counted when something was shown. */
    private void takeBack(int why){
        env.clear(why);
        if(armed){armed=false;countClear(why);}
    }

    /** The switch is off or CarPlay is gone: nothing is read or published; on the way in, what was shown is taken back once. */
    private void withhold(int newMode,long now){
        if(mode==newMode)return;
        mode=newMode;
        watch.reset();
        // armed: a state was handed over (the frame may still be on its way to the ASL thread); shown(): something is on the cluster that did not come from a state (a parade symbol)
        if(armed||env.shown()!=null){
            int why=newMode==MODE_SWITCH?WHY_SWITCH:WHY_DISCONNECT;
            armed=false;
            env.clear(why);
            countClear(why);
        }
    }

    private void pollFeatures(long now){
        if(featuresRead&&now>=featuresAt&&now-featuresAt<FEATURE_POLL_MS)return;
        featuresRead=true;featuresAt=now;
        switchOff=arrowsOff(env.firstText(ARROWS_SWITCH));
        Stage.set(Stage.SWITCH_OFF_ACTIVE,switchOff?1:0);
        boolean current=currentFirst(env.firstText(TURNTO_SWITCH));
        if(!turnToSet||current!=currentFirst){turnToSet=true;currentFirst=current;env.turnTo(current);Stage.set(Stage.TURNTO_MODE,current?1:0);}
        boolean full=!arrowsOff(env.firstText(FULLTEXT_SWITCH));   // the same rule: only a leading 0 switches off
        if(full!=fullText){fullText=full;env.fullText(full);}
        String text=env.firstText(LINES_SWITCH);
        char way=text!=null&&text.length()>0&&text.charAt(0)=='e'?'e':'a';
        if(way!=lines){lines=way;env.lines(way);}
        char when=turnWhen(env.firstText(TURNWHEN_SWITCH));int follow=followMetres(env.firstText(FOLLOW_SWITCH));
        if(!gateSet||when!=turnWhen||follow!=followM){gateSet=true;turnWhen=when;followM=follow;env.gate(when,follow);}
    }

    static char turnWhen(String text){char c=text==null||text.length()==0?'s':text.charAt(0);return c=='e'?'e':c=='n'?'n':'s';}
    static int followMetres(String text){char c=text==null||text.length()==0?'a':text.charAt(0);return c=='5'?5000:c=='3'?3000:c=='1'?1000:c=='n'?0:-1;}

    /** An exception of the chain: counted; the fifth within 60 s switches the chain off for good, and what was shown is taken back once. */
    private void failed(long now,Throwable error){
        Stage.inc(Stage.GUIDANCE_ERRORS);
        if(Stage.get(Stage.GUIDANCE_ERRORS)==1)System.out.println("[mst2-eu-rgi] arrow part failed: "+error);
        if(!errors.record(now)||selfOff)return;
        selfOff=true;mode=MODE_SELFOFF;armed=false;
        Stage.set(Stage.GUIDANCE_SELFOFF,1);
        Stage.event("arrow part switched itself off: 5 errors within 60 s");
        try{env.clear(WHY_SELFOFF);}catch(Throwable ignored){}
        try{watch.reset();}catch(Throwable ignored){}
    }

    /** One look at what is published, for the number trace (reader thread). */
    private void traceRound(long now){
        if(flags!=null)flags.observe(now,FlagTrace.marks(mode==MODE_PUBLISH?lastState:null,mode==MODE_PUBLISH&&!env.suppressed()?env.shown():null,env.extra()));
        if(trace==null)return;
        if(mode!=MODE_PUBLISH){trace.observe(now,0,0,-1,-1,-1,-1,0,MODE_WORDS[mode]);return;}
        if(env.suppressed()){trace.observe(now,0,0,-1,-1,-1,-1,0,"clear:instructions");return;}
        Snapshot.Frame f=env.shown();
        if(f==null){trace.observe(now,0,0,-1,-1,-1,-1,0,"clear:"+whyName(env.shownWhy()));return;}
        trace.observe(now,f.main,f.direction,f.distance,f.barOn?f.bar:-1,(int)f.remaining,f.destination,f.lanes.length,f.gated?"gate":"publish");
    }

    // ---- what the reader thread needs around the chain: built at first use, and a catch-all around every round ----
    // (nested here only because this file is one of the host test sources: StateReader itself needs the stock jar and cannot be compiled on the host)

    /** Builds the chain. May throw anything: a class that cannot be loaded or bound, a constructor that fails. */
    interface Maker {
        ArrowChain make() throws Throwable;
    }

    /**
     * Where the reader keeps its arrow part. The chain is NOT built together with the reader but at its first use, on the reader thread and inside
     * try/catch (Throwable): a failure while loading or building it must not reach the thread that starts the bundle, because the video, gate and boot-protection
     * parts of the reader loop (and ClusterGates.start) come after it. When the chain cannot be built, ONLY the arrow part is off for the rest of the run: the
     * failure is counted (guidance_errors), guidance_selfoff is 1, one event line and one console line say so. Nothing was published by a chain that never
     * existed, so nothing has to be taken back. The slot never throws and never tries a second time. Used on the reader thread only.
     */
    static final class Slot {
        private final Maker maker;
        private ArrowChain chain;
        private boolean tried;

        Slot(Maker maker){this.maker=maker;}

        /** The chain, built by the first call; null when it could not be built (then for good). */
        ArrowChain chain(){
            if(!tried){
                tried=true;
                try{
                    chain=maker.make();
                    if(chain==null)throw new IllegalStateException("no chain made");
                }catch(Throwable error){
                    chain=null;
                    unbuilt(error);
                }
            }
            return chain;
        }

        private static void unbuilt(Throwable error){
            try{
                Stage.inc(Stage.GUIDANCE_ERRORS);
                Stage.set(Stage.GUIDANCE_SELFOFF,1);
                Stage.event("arrow part could not be built, off for the rest of the run: "+error.getClass().getName());
                System.out.println("[mst2-eu-rgi] arrow part could not be built: "+error);
            }catch(Throwable ignored){}
        }

        // the same calls the reader makes on the chain; with no chain every one of them does nothing and says "not switched off, no route"
        void round(long now){ArrowChain c=chain();if(c!=null)c.round(now);}
        void idle(long now){ArrowChain c=chain();if(c!=null)c.idle(now);}
        void instructionsCleared(){ArrowChain c=chain();if(c!=null)c.instructionsCleared();}
        boolean switchedOff(){ArrowChain c=chain();return c!=null&&c.switchedOff();}
        boolean active(){ArrowChain c=chain();return c!=null&&c.active();}
    }

    /**
     * One whole round of the reader loop, in a catch-all: whatever it throws (an Error as well) is caught and only counted, so the loop, and with it the thread (the
     * video polling, the gates, the boot protection), goes on. The first failure of the loop leaves one event line and one console line; after every failure
     * the catcher pauses (the length of a round) so that a failure that repeats cannot make the loop spin. Used on the reader thread only.
     */
    static final class RoundCatcher {
        private final int counter;
        private final long pauseMs;
        private boolean reported;

        /** @param counter the Stage counter that counts a failed round; pauseMs the pause after a failed round */
        RoundCatcher(int counter,long pauseMs){this.counter=counter;this.pauseMs=pauseMs;}

        /** Runs the round. Never throws. Returns true when the round ran through, false when it threw. */
        boolean run(Runnable round){
            try{
                round.run();
                return true;
            }catch(Throwable error){
                failed(error);
                return false;
            }
        }

        private void failed(Throwable error){
            try{
                Stage.inc(counter);
                if(!reported){
                    reported=true;
                    Stage.event("reader round failed, the loop goes on: "+error.getClass().getName());
                    System.out.println("[mst2-eu-rgi] reader round failed: "+error);
                }
            }catch(Throwable ignored){}
            try{Thread.sleep(pauseMs);}catch(Throwable ignored){}
        }
    }
}
