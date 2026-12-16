package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.dsiproxy.DSIProxy;
import de.vw.mib.asl.framework.api.dsiproxy.DSIProxyFactory;
import de.vw.mib.asl.framework.internal.framework.ServiceManager;
import de.vw.mib.asl.framework.internal.framework.dsi.DSIInterceptor;
import de.vw.mib.asl.internal.navigation.map.dsi.factories.DSIMapViewerControlFactoryVW;
import org.dsi.ifc.map.DSIMapViewerControl;
import org.dsi.ifc.map.DSIMapViewerControlListener;

/* Keeps the stock map renderer of the instrument cluster hidden while the phone picture is live (written from the measured behaviour of the
 * working Delphi system, own code; this variant replaces the event-only one of the first beta.25 build, which stays as the fall back).
 *
 * The cluster map renderer is the DSIMapViewerControl instance of the cluster (DSIMapViewerControlFactoryVW.getMapViewerInstanceIdCurrentKombi()).
 * As soon as the phone video is live, update(true) hides it with viewSetVisible(false) and remembers what the stock code wanted (the datapool of the
 * cluster map says whether it is visible). Two interceptors watch the stock code from then on and always let the call through:
 *   - viewSetVisible of the cluster instance: when the stock code asks for "visible" again while we want it hidden, the argument is changed to false
 *     (masked). The first request of a new transition (hidden before, visible now, or still waiting for the acknowledgement) is let through, because
 *     the cluster has to start its renderer once; we then wait for the acknowledgement (at most 4 s),
 *   - updateViewVisible(true, valid) of the cluster instance: the acknowledgement; the renderer is hidden again at once.
 * When the phone video ends (or the kill file appears, or the bundle stops) the renderer gets what the stock code last wanted.
 *
 * Fall back: when the method ids cannot be resolved, the interceptors cannot be registered or the cluster map service does not exist (three
 * failures), or the file /dev/shmem/mst2-eu-mapowner.events exists, the stock events of the map adapter are sent instead (the beta.25 behaviour:
 * only while the radio shows the map in the cluster, refreshed every 2 s). /dev/shmem/mst2-eu-mapowner.off switches the whole part off (ClusterGates).
 *
 * Everything that touches DSI runs on the ASL thread (jobs are queued, the stock calls arrive there as well). Errors count and never leave this class.
 * State file for the diagnosis: /dev/shmem/mst2-eu-map-owner.state (at most once a second, atomic). */
final class KombiMapOwner {
    static final String STATE_FILE="/dev/shmem/mst2-eu-map-owner.state";
    private static final int VISIBLE=1074841845,INVISIBLE=1074841846;
    private static final long REFRESH_MS=2000,ACK_TIMEOUT_MS=4000,JOB_MIN_MS=500,STATE_MIN_MS=1000;
    private static final int MODE_IDLE=0,MODE_DSI=1,MODE_EVENTS=2,MAX_STRUCT_FAILS=3,MAX_TRANSIENT_FAILS=40;

    private static final Object LOCK=new Object();
    private static volatile boolean enabled,forceEvents;
    private static volatile int generation;
    private static boolean desired,registered,listenerRegistered,applying,haveRequested,requested,awaitingAck,jobQueued,dirty,eventOwned;
    /* structFails: ids or interceptors could not be set up (3 in a row = the DSI variant is given up); transFails: the calls themselves failed in a row
     * (the cluster map service is not there yet: 40 jobs = about 20 s before it is given up); both start again at 0 after a success */
    private static int applied=-1,visibleMethod=-1,updateVisibleMethod=-1,structFails,transFails,listenerTries,mode=MODE_IDLE,masked,passed,acks;
    private static long awaitingSince,lastJob,lastState,eventSent;
    private static final Tap SERVICE_TAP=new Tap(0),LISTENER_TAP=new Tap(1);

    private KombiMapOwner(){}

    /** The interceptors only look (and, for the stock request "visible", change the argument); the method ids come from the DSIInterceptor helpers. */
    private static final class Tap extends DSIInterceptor {
        private final int kind;
        Tap(int kind){this.kind=kind;}
        int serviceId(Class type,String name,Class[] params){return getDSIServiceMethodId(type,name,params);}
        int listenerId(Class type,String name,Class[] params){return getDSIListenerMethodId(type,name,params);}
        public boolean before(String service,int instance,int method,Object[] args){
            try{
                if(kind==0)onStockRequest(instance,method,args);
                else onAcknowledgement(instance,method,args);
            }catch(Throwable error){fail("interceptor",error);}
            return true;
        }
    }

    // ---- control ----

    /** Allowed from now on. */
    static void install(){
        synchronized(LOCK){enabled=true;++generation;}
    }

    /** Not wanted any more (kill file, bundle stop): the renderer gets back what the stock code wanted, the interceptors are removed. */
    static void uninstall(){
        final int token;
        synchronized(LOCK){enabled=false;desired=false;token=++generation;}
        Asl.enqueue(new Runnable(){public void run(){stopOnAsl(token);}});
    }

    /** The file /dev/shmem/mst2-eu-mapowner.events (checked every 2 s by ClusterGates) forces the event variant. */
    static void setForceEvents(boolean value){
        boolean changed;
        synchronized(LOCK){changed=forceEvents!=value;forceEvents=value;}
        if(changed&&value&&enabled){
            Stage.event("map owner: forced to the event variant by a switch file");
            Asl.enqueue(new Runnable(){public void run(){restoreOnAsl();}});
        }
    }

    /**
     * Every 250 ms from the state reader. phoneVideo: the phone video is live. inKombi: the radio shows the map in the cluster (only the event
     * variant needs it: it must not hide the renderer before the switch to the cluster, which needs the map in the display).
     */
    static void update(boolean phoneVideo,boolean inKombi){
        if(!enabled)return;
        long now=System.currentTimeMillis();
        boolean events;final int token;
        synchronized(LOCK){
            events=useEvents();
            token=generation;
            if(!events){
                boolean changed=desired!=phoneVideo;
                desired=phoneVideo;
                if(mode!=MODE_DSI){mode=MODE_DSI;Stage.set(Stage.OWNER_MODE,MODE_DSI);}
                if(!phoneVideo&&!registered&&applied<0)return;   // nothing hidden, nothing set up: nothing to give back
                if(!changed&&(jobQueued||now>=lastJob&&now-lastJob<JOB_MIN_MS))return;
                jobQueued=true;lastJob=now;
            }else if(mode!=MODE_EVENTS){mode=MODE_EVENTS;Stage.set(Stage.OWNER_MODE,MODE_EVENTS);}
        }
        if(events){
            boolean leftHidden;
            synchronized(LOCK){leftHidden=applied>=0&&!jobQueued&&(now<lastJob||now-lastJob>=JOB_MIN_MS);if(leftHidden){jobQueued=true;lastJob=now;}}
            if(leftHidden&&!Asl.enqueue(new Runnable(){public void run(){synchronized(LOCK){jobQueued=false;}restoreOnAsl();}}))synchronized(LOCK){jobQueued=false;}   // the DSI variant was given up while the renderer was hidden
            updateEvents(phoneVideo&&inKombi,now);
            return;
        }
        if(!Asl.enqueue(new Runnable(){public void run(){applyOnAsl(token);}}))synchronized(LOCK){jobQueued=false;}
    }

    // ---- DSI variant (ASL thread) ----

    private static boolean useEvents(){return forceEvents||structFails>=MAX_STRUCT_FAILS||transFails>=MAX_TRANSIENT_FAILS;}

    private static int kombiInstance(){return DSIMapViewerControlFactoryVW.getMapViewerInstanceIdCurrentKombi();}

    private static boolean ensureRegistered(){
        boolean needService,needListener;
        synchronized(LOCK){needService=!registered;needListener=!listenerRegistered;}
        if(needService){
            Stage.event("map owner: registering the interceptors of the cluster map renderer");
            try{
                int id=SERVICE_TAP.serviceId(DSIMapViewerControl.class,"viewSetVisible",new Class[]{Boolean.TYPE});
                if(id<0)throw new Exception("viewSetVisible not found");
                DSIProxyFactory.getDSIProxyAPI().getDSIProxy().addServiceInterceptor(DSIMapViewerControl.class,SERVICE_TAP);
                synchronized(LOCK){visibleMethod=id;registered=true;dirty=true;}
            }catch(Throwable error){dsiFailed("service interceptor",error,true);return false;}
        }
        if(needListener&&listenerTries<3){
            listenerTries++;
            try{
                int id=LISTENER_TAP.listenerId(DSIMapViewerControlListener.class,"updateViewVisible",new Class[]{Boolean.TYPE,Integer.TYPE});
                if(id<0)throw new Exception("updateViewVisible not found");
                DSIProxyFactory.getDSIProxyAPI().getDSIProxy().addListenerInterceptor(DSIMapViewerControlListener.class,LISTENER_TAP);
                synchronized(LOCK){updateVisibleMethod=id;listenerRegistered=true;dirty=true;}
            }catch(Throwable error){fail("acknowledgement interceptor",error);}   // not fatal: without the acknowledgement the 4 s timeout ends the wait
        }
        return true;
    }

    private static void applyOnAsl(int token){
        try{
            boolean want,known;
            synchronized(LOCK){jobQueued=false;if(!enabled||token!=generation||useEvents())return;want=desired;known=registered;}
            if(!want){if(known){restoreOnAsl();flushState(false);}return;}   // the interceptors are set up when the phone video is first live, not at boot
            if(!ensureRegistered())return;
            int instance=kombiInstance();
            int have;boolean waiting;long since;
            synchronized(LOCK){have=applied;waiting=awaitingAck;since=awaitingSince;}
            if(instance<0||have==instance)return;
            if(waiting){
                long now=System.currentTimeMillis();
                if(since>0&&now>=since&&now-since<ACK_TIMEOUT_MS)return;
                synchronized(LOCK){awaitingAck=false;awaitingSince=0;dirty=true;}
            }
            if(have>=0){
                restoreOnAsl();
                synchronized(LOCK){if(applied>=0)return;}
            }
            boolean first;
            synchronized(LOCK){first=!haveRequested;}
            if(first){
                boolean visible=DSIMapViewerControlFactoryVW.getMapDatapoolKombi().isViewVisible();
                synchronized(LOCK){if(!haveRequested){requested=visible;haveRequested=true;dirty=true;}}
            }
            boolean stockWants;
            synchronized(LOCK){stockWants=requested;}
            if(!stockWants){flushState(false);return;}   // nothing to hide: the stock code has the cluster renderer off
            setVisible(instance,false);
            synchronized(LOCK){applied=instance;transFails=0;structFails=0;dirty=true;}
            Stage.inc(Stage.MAP_HIDE_SENT);Stage.set(Stage.OWNER_HIDDEN_NOW,1);
            if(Stage.get(Stage.MAP_HIDE_SENT)==1)Stage.event("stock map renderer of the cluster hidden (DSI): phone video is live");
            flushState(false);
        }catch(Throwable error){dsiFailed("hide",error,false);}
    }

    private static void restoreOnAsl(){
        int instance;boolean have,want;
        synchronized(LOCK){if(applied<0){awaitingAck=false;awaitingSince=0;return;}instance=applied;have=haveRequested;want=requested;}
        try{
            if(have)setVisible(instance,want);
            synchronized(LOCK){if(applied==instance){applied=-1;haveRequested=false;}awaitingAck=false;awaitingSince=0;transFails=0;dirty=true;}
            Stage.inc(Stage.MAP_SHOW_SENT);Stage.inc(Stage.OWNER_RESTORES);Stage.set(Stage.OWNER_HIDDEN_NOW,0);
            if(Stage.get(Stage.OWNER_RESTORES)==1)Stage.event("stock map renderer of the cluster given back (DSI)");
        }catch(Throwable error){dsiFailed("restore",error,false);}
    }

    private static void setVisible(int instance,boolean visible)throws Exception{
        synchronized(LOCK){applying=true;}
        try{
            DSIProxy proxy=DSIProxyFactory.getDSIProxyAPI().getDSIProxy();
            DSIMapViewerControl control=(DSIMapViewerControl)proxy.getService(null,DSIMapViewerControl.class,instance);
            if(control==null)throw new IllegalStateException("cluster map service unavailable");
            control.viewSetVisible(visible);
        }finally{synchronized(LOCK){applying=false;}}
    }

    private static void rehideAfterAck(int token,int instance){
        try{
            synchronized(LOCK){if(!enabled||token!=generation||!desired||awaitingAck||!requested||applied==instance)return;}
            if(kombiInstance()!=instance)return;
            setVisible(instance,false);
            synchronized(LOCK){applied=instance;transFails=0;dirty=true;}
            Stage.set(Stage.OWNER_HIDDEN_NOW,1);
            flushState(false);
        }catch(Throwable error){dsiFailed("hide again",error,false);}
    }

    // ---- what the interceptors see ----

    /** viewSetVisible(boolean) of any map viewer instance (ASL thread, inside the stock call). */
    private static void onStockRequest(int instance,int method,Object[] args){
        synchronized(LOCK){
            if(!enabled||applying||visibleMethod<0||method!=visibleMethod)return;
            if(args==null||args.length!=1||!(args[0] instanceof Boolean))return;
        }
        if(instance!=kombiInstance())return;
        boolean visible=((Boolean)args[0]).booleanValue();
        long now=System.currentTimeMillis();
        synchronized(LOCK){
            if(!enabled||applying||method!=visibleMethod)return;
            boolean hadRequest=haveRequested,wasVisible=requested;
            requested=visible;haveRequested=true;dirty=true;
            if(!visible){
                if(awaitingAck){awaitingAck=false;awaitingSince=0;}
            }else if(!hadRequest||!wasVisible||awaitingAck){
                // a new transition to "visible": let it through, the cluster starts its renderer; hide it again when the acknowledgement arrives
                awaitingAck=true;awaitingSince=now;
                if(desired){applied=-1;passed++;Stage.inc(Stage.OWNER_PASSED);}
            }else if(desired){
                applied=instance;args[0]=Boolean.FALSE;masked++;Stage.inc(Stage.OWNER_MASKED);
            }
        }
    }

    /** updateViewVisible(boolean,int) of any map viewer instance: the acknowledgement of a transition we let through. */
    private static void onAcknowledgement(int instance,int method,Object[] args){
        synchronized(LOCK){if(!enabled||!awaitingAck||updateVisibleMethod<0||method!=updateVisibleMethod)return;}
        if(args==null||args.length<2||!(args[0] instanceof Boolean)||!(args[1] instanceof Integer))return;
        if(!((Boolean)args[0]).booleanValue()||((Integer)args[1]).intValue()!=1)return;
        if(instance!=kombiInstance())return;
        boolean rehide;final int token,inst=instance;
        synchronized(LOCK){
            if(!enabled||!awaitingAck||method!=updateVisibleMethod)return;
            awaitingAck=false;awaitingSince=0;acks++;dirty=true;
            rehide=desired;token=generation;
        }
        Stage.inc(Stage.OWNER_ACKS);
        if(rehide)Asl.enqueue(new Runnable(){public void run(){rehideAfterAck(token,inst);}});
    }

    // ---- stop ----

    private static void stopOnAsl(int token){
        try{
            synchronized(LOCK){if(enabled||token!=generation)return;}
            restoreOnAsl();
            boolean service,listener;
            synchronized(LOCK){service=registered;listener=listenerRegistered;}
            DSIProxy proxy=(service||listener)?DSIProxyFactory.getDSIProxyAPI().getDSIProxy():null;
            if(service&&proxy!=null){try{proxy.removeServiceInterceptor(DSIMapViewerControl.class,SERVICE_TAP);}catch(Throwable ignored){}}
            if(listener&&proxy!=null){try{proxy.removeListenerInterceptor(DSIMapViewerControlListener.class,LISTENER_TAP);}catch(Throwable ignored){}}
            listenerTries=0;
            synchronized(LOCK){registered=false;listenerRegistered=false;awaitingAck=false;awaitingSince=0;haveRequested=false;requested=false;applied=-1;visibleMethod=-1;updateVisibleMethod=-1;jobQueued=false;dirty=true;}
            if(eventOwned){eventOwned=false;eventSent=System.currentTimeMillis();Stage.inc(Stage.MAP_SHOW_SENT);dispatch(VISIBLE);}
            Stage.set(Stage.OWNER_MODE,MODE_IDLE);Stage.set(Stage.OWNER_HIDDEN_NOW,0);
            synchronized(LOCK){mode=MODE_IDLE;}
            flushState(true);
        }catch(Throwable error){fail("stop",error);}
    }

    // ---- events variant (the beta.25 behaviour) ----

    private static synchronized void updateEvents(boolean phoneVideo,long now){
        if(phoneVideo&&(!eventOwned||now-eventSent>=REFRESH_MS)){
            if(!eventOwned)Stage.event("stock map renderer hidden (events): phone video is live");
            eventOwned=true;eventSent=now;Stage.inc(Stage.MAP_HIDE_SENT);Stage.set(Stage.OWNER_HIDDEN_NOW,1);dispatch(INVISIBLE);
        }else if(!phoneVideo&&eventOwned){
            Stage.event("stock map renderer shown again (events): no phone video");
            eventOwned=false;eventSent=now;Stage.inc(Stage.MAP_SHOW_SENT);Stage.set(Stage.OWNER_HIDDEN_NOW,0);dispatch(VISIBLE);
        }
    }

    private static void dispatch(final int event){
        try{
            Asl.enqueue(new Runnable(){public void run(){
                try{
                    ServiceManager.eventMain.getEventDispatcher().sendSafe(ServiceManager.mGenericEventFactory.newEvent(event));
                }catch(Throwable error){
                    Stage.inc(Stage.MAP_DISPATCH_ERRORS);System.out.println("[mst2-eu-rgi] map ownership event failed: "+error);
                }
            }});
        }catch(Throwable error){
            Stage.inc(Stage.MAP_DISPATCH_ERRORS);System.out.println("[mst2-eu-rgi] map ownership ASL unavailable: "+error);
        }
    }

    // ---- errors and the state file ----

    /** A failure of the DSI variant; when too many come in a row the event variant takes over for good (until the bundle starts again). */
    private static void dsiFailed(String where,Throwable error,boolean structural){
        boolean gaveUp;
        synchronized(LOCK){
            boolean before=useEvents();
            if(structural)structFails++;else transFails++;
            jobQueued=false;
            gaveUp=!before&&useEvents();
        }
        fail(where,error);
        if(gaveUp){
            Stage.inc(Stage.OWNER_FALLBACKS);
            Stage.event("map owner: the DSI variant failed too often, the event variant takes over");
            System.out.println("[mst2-eu-rgi] map owner: DSI variant given up ("+where+"): "+error);
        }
    }

    private static void fail(String where,Throwable error){
        Stage.inc(Stage.OWNER_ERRORS);
        if(Stage.get(Stage.OWNER_ERRORS)==1)System.out.println("[mst2-eu-rgi] map owner ("+where+"): "+error);
    }

    private static void flushState(boolean force){
        String text;
        synchronized(LOCK){
            long now=System.currentTimeMillis();
            if(!force&&(!dirty||lastState!=0&&now>=lastState&&now-lastState<STATE_MIN_MS))return;
            dirty=false;lastState=now;
            StringBuffer out=new StringBuffer(300);
            out.append("# mst2-eu map owner t=").append(now).append('\n');
            out.append("mode=").append(mode).append('\n');
            out.append("desired=").append(desired?1:0).append('\n');
            out.append("registered=").append(registered?1:0).append('\n');
            out.append("listener_registered=").append(listenerRegistered?1:0).append('\n');
            out.append("instance=").append(applied).append('\n');
            out.append("method=").append(visibleMethod).append('\n');
            out.append("update_method=").append(updateVisibleMethod).append('\n');
            out.append("stock_visible=").append(haveRequested?(requested?1:0):-1).append('\n');
            out.append("awaiting_ack=").append(awaitingAck?1:0).append('\n');
            out.append("masked_calls=").append(masked).append('\n');
            out.append("passed_transitions=").append(passed).append('\n');
            out.append("visible_acks=").append(acks).append('\n');
            out.append("setup_failures=").append(structFails).append('\n');
            out.append("call_failures=").append(transFails).append('\n');
            text=out.toString();
        }
        KombiStreamRecovery.writeAtomic(STATE_FILE,text);
    }
}
