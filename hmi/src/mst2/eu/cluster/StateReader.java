package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;

final class StateReader implements Runnable {
    private static final String PATH="/dev/shmem/mst2-eu-rgi.state";
    private static final String VIDEO_PATH="/dev/shmem/mst2_eu_alt111";
    private static final int VIDEO_MAGIC=0x31434344;
    private volatile boolean running=true;
    private long stateModified;
    /**
     * The arrow part of this loop (read the state file, parse, publish, take back, number trace; switches, CarPlay not connected, own error window): see ArrowChain.
     * It never throws; five exceptions within 60 s switch only that part off, the video, gate and boot protection part below goes on. It is not built here, with
     * the reader, but at its first use inside the reader thread (ArrowChain.Slot, try/catch of Throwable): when it cannot be built, only the arrow part is off
     * (guidance_errors, guidance_selfoff=1) and the loop goes on.
     */
    private final ArrowChain.Slot arrow=new ArrowChain.Slot(new ArrowChain.Maker(){
        public ArrowChain make()throws Throwable{return new ArrowChain(new ChainEnv(),new HmiTrace(HmiTrace.FILE,java.util.TimeZone.getDefault())).withFlags(new FlagTrace(FlagTrace.FILE,java.util.TimeZone.getDefault()));}
    });
    /** One whole round of the loop in a catch-all (ArrowChain.RoundCatcher): a failure is only counted (gates_errors), then a pause of one round; the thread never ends by it. */
    private final ArrowChain.RoundCatcher catcher=new ArrowChain.RoundCatcher(Stage.GATES_ERRORS,250);
    private final Runnable roundTask=new Runnable(){public void run(){round();}};
    /** the symbol parade (only runs while its marker file is on the SD card) */
    private final ParadeSwitch parade=new ParadeSwitch();
    private final VideoLease lease=new VideoLease();
    private boolean videoActive,firstVideo;
    private final ClusterRules.InstructionsGate instructions=new ClusterRules.InstructionsGate();
    private long instructionsAt;
    public void stop(){running=false;}
    private static final int CONFIRM_TICKS=480;   // 480 x 250 ms = 2 minutes up: the boot is confirmed (see Guard)
    // the first try after CONFIRM_TICKS, then every 40 rounds (10 s) while it fails, at most 12 tries in all; "nothing to do" ends the tries at once
    private final Guard.Confirmation confirmation=new Guard.Confirmation(CONFIRM_TICKS);
    private int ticks;private boolean off;
    public void run(){
        while(running)catcher.run(roundTask);   // a round that throws is counted and ends nothing
        try{KombiMapOwner.update(false,false);}catch(Throwable ignored){}
    }
    /** One round of the loop (every 250 ms). May throw: the caller is the catch-all of run(). */
    void round(){
        long now=System.currentTimeMillis();
        if(ticks<Integer.MAX_VALUE)ticks++;
        Stage.inc(Stage.TICKS);
        if((ticks&7)==3)Stage.write();   // every 2 s: the counters for the diagnosis
        if((ticks&7)==1){   // every 2 s
            boolean killed=Guard.killed();
            if((killed&&!off)||ticks==1){try{Guard.reportTrip();}catch(Throwable ignored){}}   // at the start and when the bundle goes idle: a tripped breaker is told before anything else (once, only reads the journal)
            if(killed&&!off){Stage.set(Stage.KILL_SWITCH_SEEN,1);Stage.event("kill switch or boot-loop breaker: bundle idle");off=true;parade.stop();videoActive=false;lease.reset();Publisher.clear(ArrowChain.WHY_IDLE);try{arrow.idle(now);}catch(Throwable ignored){}KombiMapOwner.update(false,false);ClusterGates.update(false,now);System.out.println("[mst2-eu-rgi] kill switch or boot-loop breaker: bundle idle");}
            else if(!killed&&off){off=false;}
            ClusterGates.poll(killed);   // kill files of the three cluster parts, installs and removals
        }
        if(ticks%PowerOff.LOOK_TICKS==0)pollPower();
        CarState.poll(ticks);
        if(ticks%DriveLog.EVERY==11){
            try{if(drive.look(ClusterCarPlay.connectedState()==ClusterCarPlay.CONN_YES,CarState.clock(),CarState.ignition(),now))Stage.event("record of the drive written");}catch(Throwable ignored){}
        }
        if(confirmation.due(ticks)){try{confirmation.attempt(ticks);}catch(Throwable ignored){}}
        if(off){try{Thread.sleep(250);}catch(InterruptedException ignored){}return;}
        pollInstructions(now);   // before the first guidance state is published
        arrow.round(now);   // the arrow part: built at its first use, its own try/catch, its own error window
        parade.update(now,off||arrow.switchedOff(),arrow.active());   // only does something while the marker file of the parade exists
        pollVideo(now);
        pause();
    }
    private final DriveLog drive=new DriveLog(DriveLog.FILE,DriveLog.RAM);
    private static final int POWER_TICKS=20;     // the first 5 s nothing is asked: the radio is still building its services
    private final PowerOff power=new PowerOff();
    private volatile int powerState=-1;private volatile boolean ignition=true,powerAsked;
    private boolean powerTold;                   // ASL thread
    private final Runnable powerTask=new Runnable(){public void run(){
        try{
            de.vw.mib.asl.api.system.ASLSystemAPI system=de.vw.mib.asl.api.system.ASLSystemFactory.getSystemApi();
            ignition=system.getClampSignalService().isCurrentClamp15Activated();
            powerState=system.getPowerStateService().getPowerState();
        }catch(Throwable error){
            powerState=-1;
            if(!powerTold){powerTold=true;Stage.event("power state: not known here: "+error);}
        }
        powerAsked=false;
    }};
    /** Until the boot is confirmed: was the radio switched off normally? Then this boot does not count for the boot-loop breaker (see PowerOff). The radio is only asked, on its
     *  own thread; an answer that does not come counts as "not known". */
    private void pollPower(){
        if(confirmation.ended()||ticks<POWER_TICKS)return;
        boolean fresh=!powerAsked;
        if(fresh&&power.look(powerState,ignition)&&Guard.takeBack())Stage.event("radio switched off after "+ticks/4+" s: this start does not count for the boot-loop breaker");
        if(fresh){powerAsked=true;if(!Asl.enqueue(powerTask))powerAsked=false;}
    }
    /**
     * Every 2 s: what the native video part says about the display offer (/dev/shmem/mst2-eu-instructions, max. 16 bytes). "carplay" = the phone shows
     * the guidance itself. Until 0.5.2.21 nothing was published then; since 0.5.2.22 the cluster gets its values all the same (ClusterRules.holdBack). Missing, empty or anything else (above all
     * "native") = publish as before. The verdict is handed to the Publisher at every look, so it cannot get out of step after a restart of the bundle.
     */
    private void pollInstructions(long now){
        if(!InstructionsFile.due(instructionsAt,now))return;
        instructionsAt=now;
        try{
            String text=InstructionsFile.read(InstructionsFile.FILE);
            if(text!=null)Stage.inc(Stage.INSTRUCTIONS_READS);
            int change=instructions.update(text);
            boolean carplay=instructions.carplay();
            Stage.set(Stage.INSTRUCTIONS_CARPLAY_NOW,carplay?1:0);
            boolean hold=ClusterRules.holdBack(carplay);   // 0.5.2.22: always false - the cluster gets its values whatever the map shows
            Publisher.suppress(hold);
            if(change==ClusterRules.InstructionsGate.ENTER_CARPLAY){
                if(hold){Publisher.clear(ArrowChain.WHY_INSTRUCTIONS);Stage.inc(Stage.INSTRUCTIONS_CLEARS);arrow.instructionsCleared();}
                Stage.event(hold?"instructions file says carplay: guidance of the phone not published":"instructions file says carplay: the phone draws its cards, the cluster keeps its values");
            }else if(change==ClusterRules.InstructionsGate.LEAVE_CARPLAY){
                Stage.event(hold?"instructions file no longer says carplay: guidance of the phone published again":"instructions file no longer says carplay: the phone draws the map alone");
            }
        }catch(Throwable ignored){}
    }
    /** 250 ms, but cut short when the radio told something about the cluster map switch (MapSwitchOwner.takeWake): its decision should not wait. */
    private void pause(){
        for(int i=0;i<5&&running;i++){
            try{Thread.sleep(50);}catch(InterruptedException ignored){}
            try{if(i<4&&MapSwitchOwner.takeWake())return;}catch(Throwable error){Stage.inc(Stage.SWITCH_ERRORS);}
        }
    }
    /** The real files, the real Publisher and the real CarPlay question for the arrow chain. */
    private final class ChainEnv implements ArrowChain.Env {
        public String stateText() throws Exception {return read();}
        public long stateModified(){return stateModified;}
        /** Up to 16 bytes of a switch file; only a regular file is opened (a pipe or a device under that name must never block the reader); any problem = no file. */
        public String firstText(String path){
            try{
                File file=new File(path);
                if(!file.isFile())return null;
                byte[] bytes=new byte[16];int used=0;FileInputStream input=new FileInputStream(file);
                try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
                return new String(bytes,0,used,"US-ASCII");
            }catch(Throwable ignored){return null;}
        }
        /** The same question the video lease asks (ClusterCarPlay.connectedState, answered from the sample of the ASL thread): only a known "not connected" counts. */
        public boolean disconnected(){
            try{return ClusterCarPlay.connectedState()==ClusterCarPlay.CONN_NO;}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);return false;}
        }
        public boolean suppressed(){return Publisher.suppressed();}
        public void send(Snapshot state,int why){Publisher.send(state,why);AutoView.guidance(AutoView.arrowsPossible(AutoView.drawable(state,why,Publisher.shown()),Publisher.suppressed()));}   // 0.5.2.10, 0.5.2.21, 0.5.3.7, 0.5.3.8
        public void clear(int why){Publisher.clear(why);AutoView.forget();AutoView.guidance(false);}
        public void turnTo(boolean currentFirst){Publisher.turnToCurrentFirst(currentFirst);}
        public void fullText(boolean on){Publisher.fullText(on);}
        public void lines(char way){Publisher.lines(way);}
        public void gate(char when,int followMetres){Publisher.gate(when,followMetres);}
        public String extra(){return "cp="+ClusterCarPlay.told()+" map="+ClusterNavigation.owned();}
        public Snapshot.Frame shown(){return Publisher.shown();}
        public int shownWhy(){return Publisher.shownWhy();}
    }
    private String read() throws Exception {
        File file=new File(PATH);long length=file.length();if(length<=0||length>8192)throw new Exception("bad state length");
        long modified=file.lastModified();
        byte[] bytes=new byte[(int)length];FileInputStream input=new FileInputStream(file);int used=0;
        try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
        if(used!=bytes.length)throw new Exception("short state read");
        stateModified=modified;
        return new String(bytes,"UTF-8");
    }
    private void pollVideo(long now){
        CarrierState.poll(now);
        CarrierState.tickStage(now);
        boolean carrierAlive=CarrierState.alive(now);
        boolean disconnected=false;
        try{disconnected=ClusterCarPlay.connectedState()==ClusterCarPlay.CONN_NO;}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
        try {
            int[] header=readVideoHeader();
            Stage.inc(Stage.VIDEO_HEADER_OK);
            lease.sample(header[0],header[3],header[4],carrierAlive,disconnected,now);
        } catch(Throwable ignored){Stage.inc(Stage.VIDEO_HEADER_BAD);lease.expire(carrierAlive,disconnected,now);}
        videoActive=lease.active();
        if(videoActive&&!firstVideo){firstVideo=true;Stage.event("first live video access unit seen in the shared slot");}
        Stage.set(Stage.VIDEO_ACTIVE_NOW,videoActive?1:0);
        // the cluster map renderer first, then the switch of the map to the cluster (the same order as the working system); every part counts its own errors
        try{KombiMapOwner.update(videoActive,MapSwitchOwner.inKombi());}catch(Throwable error){Stage.inc(Stage.OWNER_ERRORS);}
        try{MapSwitchOwner.update(videoActive);}catch(Throwable error){Stage.inc(Stage.SWITCH_ERRORS);}
        try{ClusterGates.update(videoActive,now);}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
    }
    private static int[] readVideoHeader() throws Exception {
        byte[] bytes=new byte[28];FileInputStream input=new FileInputStream(new File(VIDEO_PATH));int used=0;
        try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
        if(used!=bytes.length)throw new Exception("short video header");
        int[] result=new int[7];for(int i=0;i<result.length;i++)result[i]=le32(bytes,i*4);
        if((result[0]&1)!=0||result[1]!=VIDEO_MAGIC||(result[2]!=1&&result[2]!=2)||result[4]<0||result[4]>250000)throw new Exception("bad video header");
        byte[] sequenceBytes=new byte[4];input=new FileInputStream(new File(VIDEO_PATH));used=0;
        try{while(used<4){int n=input.read(sequenceBytes,used,4-used);if(n<0)break;used+=n;}}finally{input.close();}
        if(used!=4||le32(sequenceBytes,0)!=result[0])throw new Exception("torn video header");
        return result;
    }
    private static int le32(byte[] b,int at){return (b[at]&255)|((b[at+1]&255)<<8)|((b[at+2]&255)<<16)|(b[at+3]<<24);}
}
