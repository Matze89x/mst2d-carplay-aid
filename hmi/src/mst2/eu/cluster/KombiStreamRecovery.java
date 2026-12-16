package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.dsiproxy.DSIProxy;
import de.vw.mib.asl.framework.api.dsiproxy.DSIProxyFactory;
import de.vw.mib.asl.framework.api.dsiproxy.DSIServiceStateListener;
import de.vw.mib.asl.framework.internal.framework.dsi.DSIInterceptor;
import org.dsi.ifc.displaymanagement.DSIDisplayManagement;
import org.dsi.ifc.displaymanagement.DSIDisplayManagementListener;
import org.dsi.ifc.komogfxstreamsink.DSIKOMOGfxStreamSink;
import org.dsi.ifc.komogfxstreamsink.DSIKOMOGfxStreamSinkListener;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/* Cure for a frozen or black cluster picture (written from the measured behaviour of the working Delphi system, own code).
 *
 * It watches the cluster display (DSIDisplayManagement, display 4) and the cluster stream sink (DSIKOMOGfxStreamSink: gfxState, requestSync,
 * dataRate 0 off / 1 reduced / 2 full) WITHOUT ever blocking or changing a call of the stock code: three interceptors only look
 * (setUpdateRate of the display, its two results, the three sink notifications) and always let the call through. StreamRecoveryLogic decides
 * when a cycle is due (output saturated, sync stays requested, or the phone video takes over a cluster channel that was started before);
 * the cycle sets the update rate of the cluster display to 0, waits and sets the previous rate again. A cycle that is half done when the
 * bundle stops or the kill file appears is finished first (the previous rate is set again).
 *
 * Everything runs on the ASL thread (jobs are queued; the stock calls arrive there as well). Missing DSI classes, methods or services count in
 * the stage file and switch the part off; nothing here throws into the stock code.
 *
 * Files (RAM): /dev/shmem/mst2-eu-recovery.off switches it off (checked by ClusterGates), /dev/shmem/mst2-eu-recovery.state is the state for
 * the diagnosis (at most once a second, atomic), /dev/shmem/mst2-eu-sync.req gets a counter line whenever a new sync point is wanted from the
 * video encoder (the native video part may read it; a missing reader is harmless). The counter goes on from the value found in the file (it does
 * not start at 1 again after a restart of the bundle) and the line is written at once, on the ASL thread, when the cluster asks for the sync point.
 *
 * beta.25: in carrier mode (CarrierState) there is no display cycle at all, see StreamRecoveryLogic. The events of the cluster (stream state, display
 * registered again) are followed by an immediate look (one extra tick on the ASL thread instead of waiting up to 250 ms for the state reader). */
final class KombiStreamRecovery implements DSIServiceStateListener,DSIKOMOGfxStreamSinkListener {
    static final String STATE_FILE="/dev/shmem/mst2-eu-recovery.state";
    static final String SYNC_FILE="/dev/shmem/mst2-eu-sync.req";
    private static final int[] SINK_ATTRS={1,2,3};
    private static final int ATTR_VALID=1,SYNC_NEEDED=1;
    private static final long STATE_WRITE_MIN_MS=1000,OWN_SEND_WINDOW_MS=2000,HEARTBEAT_MS=1000;
    private static final int MAX_START_TRIES=20,MAX_RESOLVE_FAILS=20;

    private static final KombiStreamRecovery INSTANCE=new KombiStreamRecovery();
    private static volatile boolean enabled;
    private static volatile int generation;

    private final StreamRecoveryLogic logic=new StreamRecoveryLogic();
    private final Object lock=new Object();
    private final Tap serviceTap=new Tap(0),displayListenerTap=new Tap(1),sinkListenerTap=new Tap(2);

    private DSIProxy proxy;
    private DSIDisplayManagement display;
    private DSIKOMOGfxStreamSink sink;
    private boolean hooked,sinkSubscribed,queriedRate,stateDirty;
    private int setRateId=-1,setRateResultId=-1,getRateResultId=-1,gfxStateId=-1,requestSyncId=-1,dataRateId=-1;
    private Thread sendingThread;
    private int ownRate=-1;
    private long ownRateAt,lastStateWrite,lastQueued;
    private int syncSeq,startTries,resolveFails;
    // last inputs handed to tick() (caller threads): used to queue a job only when something changed
    private boolean qSat,qOwns,qVideo,qHave,qCarrier,qConnected,syncJobQueued,tickJobQueued;

    private KombiStreamRecovery(){}

    // ---- the interceptor: looks, never blocks ----

    private final class Tap extends DSIInterceptor {
        private final int kind;
        Tap(int kind){this.kind=kind;}
        int serviceId(Class type,String name,Class[] params){return getDSIServiceMethodId(type,name,params);}
        int listenerId(Class type,String name,Class[] params){return getDSIListenerMethodId(type,name,params);}
        public boolean before(String service,int instance,int method,Object[] args){
            try{
                if(enabled&&instance==0&&args!=null&&args.length>=2&&args[0] instanceof Integer&&args[1] instanceof Integer){
                    int first=((Integer)args[0]).intValue(),second=((Integer)args[1]).intValue();
                    if(kind==0)onServiceCall(method,first,second);
                    else if(kind==1)onDisplayResult(method,first,second);
                    else onSinkNotification(method,first,second);
                }
            }catch(Throwable error){fail("interceptor",error);}
            return true;
        }
    }

    // ---- control ----

    /** Allowed from now on (starts on the ASL thread). */
    static void install(){
        enabled=true;INSTANCE.startTries=0;INSTANCE.resolveFails=0;
        final int token=++generation;
        Asl.enqueue(new Runnable(){public void run(){if(enabled&&token==generation)INSTANCE.startOnAsl();}});
    }

    /** Not wanted any more: a half done cycle is finished, the interceptors and subscriptions are removed. */
    static void uninstall(){
        enabled=false;
        final int token=++generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)INSTANCE.stopOnAsl();}});
    }

    /**
     * The 250 ms clock of the state reader (any thread, does not block): hands the inputs to the ASL thread when they changed, while time
     * alone matters (a cycle, a debounce) and at least once a second.
     */
    static void tick(final long now,final boolean saturated,final boolean owns,final boolean phoneVideo,final boolean carrier,final boolean connected){
        if(!enabled)return;
        KombiStreamRecovery self=INSTANCE;
        boolean queue;
        synchronized(self.lock){
            queue=!self.qHave||saturated!=self.qSat||owns!=self.qOwns||phoneVideo!=self.qVideo||carrier!=self.qCarrier||connected!=self.qConnected||saturated
                ||self.logic.busy()||now<self.lastQueued||now-self.lastQueued>=HEARTBEAT_MS;
            if(queue){self.qHave=true;self.qSat=saturated;self.qOwns=owns;self.qVideo=phoneVideo;self.qCarrier=carrier;self.qConnected=connected;self.lastQueued=now;}
        }
        if(!queue)return;
        final int token=generation;
        Asl.enqueue(new Runnable(){public void run(){if(enabled&&token==generation)INSTANCE.tickOnAsl(now,saturated,owns,phoneVideo,carrier,connected);}});
    }

    static boolean installed(){return INSTANCE.hooked;}

    // ---- ASL thread ----

    private void startOnAsl(){
        try{
            DSIProxy found=DSIProxyFactory.getDSIProxyAPI().getDSIProxy();
            if(found==null){unavailable("no DSI proxy");return;}
            boolean first;
            synchronized(lock){proxy=found;first=!hooked;if(first)hooked=true;}
            if(first){
                found.addServiceInterceptor(DSIDisplayManagement.class,serviceTap);
                found.addListenerInterceptor(DSIDisplayManagementListener.class,displayListenerTap);
                found.addListenerInterceptor(DSIKOMOGfxStreamSinkListener.class,sinkListenerTap);
                found.addServiceStateListener(DSIDisplayManagement.class,this);
                found.addServiceStateListener(DSIKOMOGfxStreamSink.class,this);
            }
            resolveIds();
            ensureSubscriptions();
            seedSyncSeq();
            synchronized(lock){stateDirty=true;}
            writeState(System.currentTimeMillis(),true);
            Stage.set(Stage.REC_STATE,1);
            if(first)Stage.event("cluster stream recovery watching the cluster display and stream sink");
        }catch(Throwable error){unavailable("start: "+error);}
    }

    private void stopOnAsl(){
        int restore=0;
        DSIProxy found;DSIKOMOGfxStreamSink sinkNow;boolean subscribed,wasHooked;
        synchronized(lock){
            restore=logic.pendingRestoreRate();
            if(logic.stockRateOff())restore=0;
            found=proxy;sinkNow=sink;subscribed=sinkSubscribed;wasHooked=hooked;
        }
        try{
            if(restore>0){
                DSIDisplayManagement dm=ensureDisplay();
                if(dm!=null&&sendRate(dm,StreamRecoveryLogic.DISPLAY_CLUSTER,restore))Stage.inc(Stage.REC_STOP_RESTORES);
            }
            if(subscribed&&sinkNow!=null){try{sinkNow.clearNotification(SINK_ATTRS,this);}catch(Throwable ignored){}}
            if(wasHooked&&found!=null){
                try{found.removeServiceInterceptor(DSIDisplayManagement.class,serviceTap);}catch(Throwable ignored){}
                try{found.removeListenerInterceptor(DSIDisplayManagementListener.class,displayListenerTap);}catch(Throwable ignored){}
                try{found.removeListenerInterceptor(DSIKOMOGfxStreamSinkListener.class,sinkListenerTap);}catch(Throwable ignored){}
                try{found.removeServiceStateListener(DSIDisplayManagement.class,this);}catch(Throwable ignored){}
                try{found.removeServiceStateListener(DSIKOMOGfxStreamSink.class,this);}catch(Throwable ignored){}
            }
        }catch(Throwable error){fail("stop",error);}
        synchronized(lock){
            hooked=false;proxy=null;display=null;sink=null;sinkSubscribed=false;queriedRate=false;sendingThread=null;ownRate=-1;
            qHave=false;stateDirty=false;
            logic.reset();
        }
        Stage.set(Stage.REC_STATE,0);
    }

    private void tickOnAsl(long now,boolean saturated,boolean owns,boolean phoneVideo,boolean carrier,boolean connected){
        try{
            if(!enabled)return;
            if(!hooked){if(startTries>=MAX_START_TRIES)return;startTries++;startOnAsl();if(!hooked)return;}   // the first start was lost (ASL not ready): try again
            resolveIds();
            ensureSubscriptions();
            // disconnected: no phone video and CarPlay says it is not active (unknown counts as connected)
            boolean disconnected=!phoneVideo&&ClusterCarPlay.carPlayActive()==0;
            int action=logic.tick(now,saturated,owns,disconnected,phoneVideo,carrier,connected);
            if(action==StreamRecoveryLogic.ACT_DEACTIVATE){
                DSIDisplayManagement dm=ensureDisplay();
                boolean ok=dm!=null&&sendRate(dm,StreamRecoveryLogic.DISPLAY_CLUSTER,0);
                boolean takeover=logic.actionIsTakeover();
                logic.deactivateSent(ok,now);
                if(ok){
                    Stage.inc(Stage.REC_CYCLES);if(takeover)Stage.inc(Stage.REC_TAKEOVERS);
                    if(Stage.get(Stage.REC_CYCLES)==1)Stage.event("cluster stream recovery: first cycle (rate off, then on again)");
                }
                markDirty();
            }else if(action==StreamRecoveryLogic.ACT_REENABLE){
                DSIDisplayManagement dm=ensureDisplay();
                boolean ok=dm!=null&&sendRate(dm,StreamRecoveryLogic.DISPLAY_CLUSTER,logic.actionRate());
                logic.reenableSent(ok,now);
                if(ok)Stage.inc(Stage.REC_REENABLES);
                markDirty();
            }
            if(logic.syncDue(now)){
                if(writeSyncRequest()){logic.syncWritten(now);Stage.inc(Stage.REC_SYNC_REQUESTS);markDirty();}
            }
            Stage.set(Stage.REC_CARRIER_EPISODES,logic.carrierEpisodes());
            Stage.set(Stage.REC_GFX_STATE,logic.gfxStateValue());
            Stage.set(Stage.REC_DATA_RATE,logic.dataRateValue());
            Stage.set(Stage.REC_SYNC_STUCK,logic.syncStuckCycles());
            writeState(now,false);
        }catch(Throwable error){fail("tick",error);}
    }

    /** Method ids of the calls to watch; a failure counts once and leaves the id at -1 (that call is then simply not watched). */
    private void resolveIds(){
        boolean needDisplay,needSink;
        if(resolveFails>=MAX_RESOLVE_FAILS)return;   // the lookup keeps failing: stop trying (and throwing) at every tick
        synchronized(lock){
            needDisplay=setRateId<0||setRateResultId<0||getRateResultId<0;
            needSink=gfxStateId<0||requestSyncId<0||dataRateId<0;
        }
        Class[] two=new Class[]{Integer.TYPE,Integer.TYPE};
        if(needDisplay){
            try{
                int a=serviceTap.serviceId(DSIDisplayManagement.class,"setUpdateRate",two);
                int b=displayListenerTap.listenerId(DSIDisplayManagementListener.class,"setUpdateRateResult",two);
                int c=displayListenerTap.listenerId(DSIDisplayManagementListener.class,"getUpdateRateResult",two);
                if(a<0||b<0||c<0)throw new Exception("display method missing");
                synchronized(lock){setRateId=a;setRateResultId=b;getRateResultId=c;}
            }catch(Throwable error){resolveFails++;unavailable("display methods: "+error);}
        }
        if(needSink){
            try{
                int a=sinkListenerTap.listenerId(DSIKOMOGfxStreamSinkListener.class,"updateGfxState",two);
                int b=sinkListenerTap.listenerId(DSIKOMOGfxStreamSinkListener.class,"updateRequestSync",two);
                int c=sinkListenerTap.listenerId(DSIKOMOGfxStreamSinkListener.class,"updateDataRate",two);
                if(a<0||b<0||c<0)throw new Exception("sink method missing");
                synchronized(lock){gfxStateId=a;requestSyncId=b;dataRateId=c;}
            }catch(Throwable error){resolveFails++;unavailable("sink methods: "+error);}
        }
    }

    private DSIDisplayManagement ensureDisplay(){
        DSIDisplayManagement known;DSIProxy found;
        synchronized(lock){known=display;found=proxy;}
        if(known!=null||found==null)return known;
        try{
            known=(DSIDisplayManagement)found.getService(null,DSIDisplayManagement.class);
            synchronized(lock){if(proxy==found)display=known;}
        }catch(Throwable error){fail("display service",error);}
        return known;
    }

    private void ensureSubscriptions(){
        DSIProxy found;boolean subscribe,query;DSIKOMOGfxStreamSink known;
        synchronized(lock){
            found=proxy;if(found==null)return;
            subscribe=!sinkSubscribed;known=sink;
            if(logic.lastStockRate()>=0)queriedRate=true;
            query=!queriedRate;
        }
        if(subscribe){
            try{
                if(known==null)known=(DSIKOMOGfxStreamSink)found.getService(null,DSIKOMOGfxStreamSink.class);
                if(known!=null){
                    known.setNotification(SINK_ATTRS,this);
                    synchronized(lock){if(proxy==found){sink=known;sinkSubscribed=true;stateDirty=true;}}
                    Stage.set(Stage.REC_STATE,2);
                }
            }catch(Throwable error){fail("sink subscription",error);}
        }
        if(query){
            DSIDisplayManagement dm=ensureDisplay();
            if(dm!=null){
                try{dm.getUpdateRate(StreamRecoveryLogic.DISPLAY_CLUSTER);synchronized(lock){queriedRate=true;stateDirty=true;}}
                catch(Throwable error){fail("rate query",error);}
            }
        }
    }

    /** Our own call: marked, so the interceptor does not mistake it for a call of the stock code. */
    private boolean sendRate(DSIDisplayManagement dm,int displayId,int rate){
        Thread self=Thread.currentThread();
        synchronized(lock){sendingThread=self;ownRate=rate;ownRateAt=System.currentTimeMillis();}
        try{
            dm.setUpdateRate(displayId,rate);
            return true;
        }catch(Throwable error){
            synchronized(lock){ownRate=-1;}
            fail("set update rate",error);
            return false;
        }finally{
            synchronized(lock){if(sendingThread==self)sendingThread=null;}
        }
    }

    // ---- what the interceptors see ----

    private void onServiceCall(int method,int displayId,int rate){
        if(method!=setRateId||setRateId<0||displayId!=StreamRecoveryLogic.DISPLAY_CLUSTER)return;
        synchronized(lock){
            if(sendingThread==Thread.currentThread())return;
            if(ownRate==rate&&System.currentTimeMillis()-ownRateAt<OWN_SEND_WINDOW_MS&&System.currentTimeMillis()>=ownRateAt){ownRate=-1;return;}
            queriedRate=true;stateDirty=true;
        }
        Stage.inc(Stage.REC_RATE_SEEN);
        logic.stockRate(rate);
        syncNow();
    }

    private void onDisplayResult(int method,int displayId,int rate){
        if(displayId!=StreamRecoveryLogic.DISPLAY_CLUSTER)return;
        if(method!=setRateResultId&&method!=getRateResultId)return;
        if(setRateResultId<0||getRateResultId<0)return;
        synchronized(lock){queriedRate=true;stateDirty=true;}
        logic.confirmedRate(rate);
        syncNow();
    }

    private void onSinkNotification(int method,int value,int validity){
        if(validity!=ATTR_VALID)return;
        if(method==gfxStateId&&gfxStateId>=0){logic.gfxState(value);markDirty();syncNow();tickNow();}
        else if(method==dataRateId&&dataRateId>=0){logic.dataRate(value);markDirty();syncNow();}
        else if(method==requestSyncId&&requestSyncId>=0){logic.requestSync(value==SYNC_NEEDED);markDirty();if(value==SYNC_NEEDED)syncNow();}
    }

    private void markDirty(){synchronized(lock){stateDirty=true;}}

    /** Something happened that may make a sync point due: look at once on the ASL thread (one job at a time). The logic decides whether it IS due. */
    private void syncNow(){
        synchronized(lock){if(syncJobQueued||!enabled)return;syncJobQueued=true;}
        final int token=generation;
        if(!Asl.enqueue(new Runnable(){public void run(){INSTANCE.syncNowOnAsl(token);}}))synchronized(lock){syncJobQueued=false;}
    }

    private void syncNowOnAsl(int token){
        synchronized(lock){syncJobQueued=false;}
        try{
            if(!enabled||token!=generation)return;
            long now=System.currentTimeMillis();
            if(logic.syncDue(now)&&writeSyncRequest()){
                logic.syncWritten(now);
                Stage.inc(Stage.REC_SYNC_REQUESTS);Stage.inc(Stage.REC_SYNC_IMMEDIATE);
                markDirty();
                writeState(now,false);
            }
        }catch(Throwable error){fail("sync",error);}
    }

    /** The cluster stream or the display changed: one tick now with the inputs of the last round of the state reader (one job at a time). */
    private void tickNow(){
        synchronized(lock){if(tickJobQueued||!enabled||!qHave)return;tickJobQueued=true;}
        final int token=generation;
        if(!Asl.enqueue(new Runnable(){public void run(){INSTANCE.tickNowOnAsl(token);}}))synchronized(lock){tickJobQueued=false;}
    }

    private void tickNowOnAsl(int token){
        boolean sat,own,video,carrier,connected;
        synchronized(lock){
            tickJobQueued=false;
            if(!qHave)return;
            sat=qSat;own=qOwns;video=qVideo;carrier=qCarrier;connected=qConnected;
        }
        if(!enabled||token!=generation||!hooked)return;
        Stage.inc(Stage.REC_IMMEDIATE_TICKS);
        tickOnAsl(System.currentTimeMillis(),sat,own,video,carrier,connected);
    }

    // ---- DSIServiceStateListener (ASL thread) ----

    public void registered(String service,int instance){
        if(!enabled||instance!=0)return;
        boolean displayService=DSIDisplayManagement.class.getName().equals(service),sinkService=DSIKOMOGfxStreamSink.class.getName().equals(service);
        if(!displayService&&!sinkService)return;
        synchronized(lock){
            if(displayService)display=null;
            if(sinkService){sink=null;sinkSubscribed=false;}
        }
        logic.servicesChanged();
        final int token=generation;
        Asl.enqueue(new Runnable(){public void run(){if(enabled&&token==generation)INSTANCE.ensureSubscriptions();}});
        tickNow();
    }

    public void unregistered(String service,int instance){
        if(instance!=0)return;
        synchronized(lock){
            if(DSIDisplayManagement.class.getName().equals(service)){display=null;stateDirty=true;}
            else if(DSIKOMOGfxStreamSink.class.getName().equals(service)){sink=null;sinkSubscribed=false;stateDirty=true;}
        }
    }

    // ---- DSIKOMOGfxStreamSinkListener: registration target only, the interceptor does the watching ----

    public void updateGfxState(int value,int validity){}
    public void updateRequestSync(int value,int validity){}
    public void updateDataRate(int value,int validity){}
    public void setFGLayerResult(int result){}
    public void fadeInResult(){}
    public void fadeOutResult(){}
    public void asyncException(int code,String text,int request){}

    // ---- files ----

    private void writeState(long now,boolean force){
        String text;
        synchronized(lock){
            if(!force&&!stateDirty)return;
            long wall=System.currentTimeMillis();
            if(!force&&lastStateWrite!=0&&wall>=lastStateWrite&&wall-lastStateWrite<STATE_WRITE_MIN_MS)return;
            stateDirty=false;lastStateWrite=wall;
        }
        text=logic.describe(now);
        writeAtomic(STATE_FILE,text);
    }

    private boolean writeSyncRequest(){
        int next;
        synchronized(lock){next=syncSeq+1;}
        if(next<=0)next=1;
        if(!writeAtomic(SYNC_FILE,next+"\n"))return false;
        synchronized(lock){syncSeq=next;}
        return true;
    }

    /** The counter goes on from the value of an earlier run (a reader that compares the counter must not see it fall back to 1 after a restart of the bundle). */
    private void seedSyncSeq(){
        try{
            File file=new File(SYNC_FILE);
            long length=file.length();
            if(length<=0||length>16)return;
            byte[] bytes=new byte[(int)length];
            FileInputStream input=new FileInputStream(file);
            int used=0;
            try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
            long value=0;
            for(int i=0;i<used;i++){
                char c=(char)bytes[i];
                if(c>='0'&&c<='9')value=value*10+(c-'0');
                else if(c=='\n'||c=='\r'||c==' ')break;
                else return;
                if(value>Integer.MAX_VALUE-1)return;
            }
            synchronized(lock){if(value>syncSeq)syncSeq=(int)value;}
        }catch(Throwable ignored){}
    }

    /** Writes a small file through a temporary file and a rename (the reader never sees half of it); also used by the map owner. */
    static boolean writeAtomic(String path,String text){
        try{
            File file=new File(path);
            File parent=file.getParentFile();
            if(parent==null||!parent.isDirectory())return false;
            byte[] bytes=text.getBytes("US-ASCII");
            File tmp=new File(path+".tmp");
            FileOutputStream out=new FileOutputStream(tmp);
            try{out.write(bytes);}finally{out.close();}
            if(!tmp.renameTo(file)){
                FileOutputStream direct=new FileOutputStream(file);
                try{direct.write(bytes);}finally{direct.close();}
                tmp.delete();
            }
            return true;
        }catch(Throwable ignored){return false;}
    }

    // ---- errors ----

    private void unavailable(String why){
        Stage.inc(Stage.REC_UNAVAILABLE);
        if(Stage.get(Stage.REC_UNAVAILABLE)==1)System.out.println("[mst2-eu-rgi] cluster stream recovery unavailable: "+why);
    }

    private void fail(String where,Throwable error){
        Stage.inc(Stage.REC_ERRORS);
        if(Stage.get(Stage.REC_ERRORS)==1)System.out.println("[mst2-eu-rgi] cluster stream recovery ("+where+"): "+error);
    }
}
