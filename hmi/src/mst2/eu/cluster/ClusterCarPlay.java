package mst2.eu.cluster;

import de.vw.mib.asl.api.carplay.ASLCarplayServicesListener;
import de.vw.mib.bap.mqbab2.common.api.carplay.CarPlayService;

/* Reports the factory CarPlay route guidance as OFF to the BAP cluster protocol while the phone owns the cluster, and in the short early phase
 * just before (written from the measured behaviour of the working Delphi system, own code). Same rules as ClusterNavigation: the stock
 * CarPlayService in the APIFactory slot is replaced by a CarPlayGate; the stock adapter is told when the reported value changes; nothing is
 * installed when the stock service is not the real adapter (the dummy service of a unit without CarPlay has no listener interface); the
 * stock service is put back on uninstall, kill file and bundle stop; errors count. Everything runs on the ASL thread. */
final class ClusterCarPlay {
    private static final int MAX_INSTALL_TRIES=8;
    private static final ServiceSwap swap=new ServiceSwap(CarPlayService.class);
    private static CarPlayGate gate;
    private static volatile boolean wanted;
    private static boolean owns,earlyReady,lastReported;
    /** 0.5.2.19: what the radio was told last, for the yes/no record of the reader thread: y, n, - (this part is not in place). */
    private static volatile char toldMark='-';
    static char told(){return toldMark;}
    private static volatile int tries;
    private static volatile int generation;
    private static volatile boolean installedFlag;
    private static boolean conflictSeen;
    /** what the stock service said at the last sample (ASL thread writes, any thread reads) */
    static final int CONN_UNKNOWN=0,CONN_NO=1,CONN_YES=2;
    private static volatile int connection=CONN_UNKNOWN;
    private static volatile boolean stockGuidanceFlag,sampleQueued;

    private ClusterCarPlay(){}

    static void install(){
        wanted=true;
        final int token=++generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)installOnAsl();}});
    }

    static void uninstall(){
        wanted=false;
        final int token=++generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)removeOnAsl();}});
    }

    static void setPhoneOwnsCluster(final boolean value){
        final int token=generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)ownsOnAsl(value);}});
    }

    /** The early phase may be masked (false: e.g. the output is saturated and the factory guidance must show). */
    static void setEarlyReady(final boolean value){
        final int token=generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)earlyOnAsl(value);}});
    }

    /** Periodic look: the early mask may have run out, which is a change the BAP functions must be told about. */
    static void refresh(){
        final int token=generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)refreshOnAsl();}});
    }

    /**
     * Every 2 s from ClusterGates: the stock service may not have existed yet at the last look (the stock code creates it, never this class); once the
     * gate is in, the slot is looked at (the stock code may put its own service back).
     */
    static void retry(){
        if(!wanted)return;
        final int token=generation;
        if(gate!=null){
            Asl.enqueue(new Runnable(){public void run(){if(token==generation)repairOnAsl();}});
            return;
        }
        if(tries>=MAX_INSTALL_TRIES)return;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)installOnAsl();}});
    }

    /** CONN_UNKNOWN / CONN_NO / CONN_YES as of the last sample: the stock service says CarPlay is (not) active. */
    static int connectedState(){return connection;}

    /** true: CarPlay is connected and the stock service reports route guidance (the value BEFORE our gate changes it). */
    static boolean stockGuidance(){return stockGuidanceFlag;}

    /**
     * Every 500 ms from ClusterGates: reads the two stock values on the ASL thread (the stock service may only be touched there) and keeps them for the
     * state reader. One job at a time; reading never creates the service.
     */
    static void sample(){
        if(sampleQueued)return;
        sampleQueued=true;
        if(!Asl.enqueue(new Runnable(){public void run(){sampleOnAsl();}}))sampleQueued=false;
    }

    private static void sampleOnAsl(){
        try{
            CarPlayGate g=gate;
            Object service=g!=null?g.stock:swap.current();
            if(!(service instanceof CarPlayService)){connection=CONN_UNKNOWN;stockGuidanceFlag=false;}
            else{
                CarPlayService stock=(CarPlayService)service;
                boolean active=stock.isCarPlayActive();
                connection=active?CONN_YES:CONN_NO;
                stockGuidanceFlag=active&&stock.isCarPlayRouteGuidanceActive();
            }
        }catch(Throwable error){connection=CONN_UNKNOWN;stockGuidanceFlag=false;fail("sample: "+error);}
        finally{sampleQueued=false;}
        Stage.set(Stage.CP_CONNECTED_STATE,connection);
    }

    /** The slot holds our gate (fine), the stock service again (put the gate back, not counted against the install tries) or something else (left alone, counted once). */
    private static void repairOnAsl(){
        try{
            CarPlayGate mine=gate;
            if(!wanted||mine==null)return;
            Object now=swap.current();
            if(now==mine){conflictSeen=false;return;}
            if(now==mine.stock){
                if(swap.install(mine.stock,mine)){
                    conflictSeen=false;
                    Stage.inc(Stage.CP_PROXY_REPAIRS);
                    if(Stage.get(Stage.CP_PROXY_REPAIRS)==1)Stage.event("CarPlay gate put back: the stock service was in the slot again");
                    reportIfChanged();
                }
            }else if(!conflictSeen){conflictSeen=true;fail("slot taken by another party");}
        }catch(Throwable error){fail(error.toString());}
    }

    static boolean installed(){return installedFlag;}

    /** -1 unknown, 0 not active, 1 active (ASL thread). */
    static int carPlayActive(){
        try{
            Object service=swap.current();   // never creates the service
            if(!(service instanceof CarPlayService))return -1;
            return ((CarPlayService)service).isCarPlayActive()?1:0;
        }catch(Throwable ignored){return -1;}
    }

    private static void installOnAsl(){
        boolean counted=false;
        try{
            if(!wanted||gate!=null)return;
            if(tries>=MAX_INSTALL_TRIES)return;
            // the slot as it is: the getter of the factory would CREATE the service if the stock code has not yet (and a dummy for good, if the feature is not known yet)
            Object current=swap.current();
            if(current==null)return;   // not created yet: retry() looks again, no try is used
            tries++;counted=true;
            if(!(current instanceof ASLCarplayServicesListener)){fail("CarPlay service is not the stock adapter");return;}
            CarPlayGate candidate=new CarPlayGate((CarPlayService)current);
            candidate.phoneOwnsCluster=owns;candidate.earlyReady=earlyReady;
            if(!swap.install(current,candidate)){fail("slot changed by another party");return;}
            gate=candidate;installedFlag=true;
            lastReported=readStock(candidate);toldMark=lastReported?'y':'n';   // what the BAP functions saw until now
            Stage.set(Stage.CP_PROXY_STATE,1);Stage.inc(Stage.CP_PROXY_INSTALLS);
            if(Stage.get(Stage.CP_PROXY_INSTALLS)==1)Stage.event("CarPlay gate installed");
            reportIfChanged();
        }catch(Throwable error){if(!counted)tries++;fail(error.toString());}
    }

    private static void removeOnAsl(){
        try{
            CarPlayGate old=gate;
            if(old==null||swap==null)return;
            boolean changed=lastReported!=readStock(old);
            old.phoneOwnsCluster=false;old.earlyReady=false;
            boolean back=swap.remove(old.stock,old);
            gate=null;installedFlag=false;toldMark='-';
            Stage.set(Stage.CP_PROXY_STATE,0);
            if(!back)fail("stock service not restored");
            else if(changed)notifyStock(old.stock,readStock(old));
            tries=0;
        }catch(Throwable error){gate=null;installedFlag=false;Stage.set(Stage.CP_PROXY_STATE,0);fail(error.toString());}
    }

    private static boolean readStock(CarPlayGate g){try{return g.stock.isCarPlayRouteGuidanceActive();}catch(Throwable ignored){return false;}}

    private static void ownsOnAsl(boolean value){
        try{
            boolean changed=owns!=value;
            owns=value;
            if(gate==null){if(wanted&&value)installOnAsl();return;}
            gate.phoneOwnsCluster=value;
            if(changed)reportIfChanged();
        }catch(Throwable error){fail(error.toString());}
    }

    private static void earlyOnAsl(boolean value){
        try{
            earlyReady=value;
            if(gate!=null){gate.earlyReady=value;if(!value)gate.mask.reset();reportIfChanged();}
        }catch(Throwable error){fail(error.toString());}
    }

    private static void refreshOnAsl(){
        try{if(gate!=null)reportIfChanged();}catch(Throwable error){fail(error.toString());}
    }

    private static void reportIfChanged(){
        CarPlayGate g=gate;
        if(g==null)return;
        boolean value=g.evaluate(readStock(g),false);
        if(value==lastReported)return;
        lastReported=value;toldMark=value?'y':'n';
        notifyStock(g.stock,value);
    }

    private static void notifyStock(Object stock,boolean value){
        try{
            if(!(stock instanceof ASLCarplayServicesListener))return;
            ((ASLCarplayServicesListener)stock).updateCarPlayRouteGuidanceActive(value);
            Stage.inc(Stage.CP_PROXY_NOTIFIES);
        }catch(Throwable error){fail(error.toString());}
    }

    private static void fail(String why){
        Stage.inc(Stage.CP_PROXY_ERRORS);
        if(Stage.get(Stage.CP_PROXY_ERRORS)==1)System.out.println("[mst2-eu-rgi] CarPlay gate: "+why);
    }
}
