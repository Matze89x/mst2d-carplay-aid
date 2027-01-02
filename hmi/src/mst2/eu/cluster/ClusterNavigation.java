package mst2.eu.cluster;

import de.vw.mib.bap.mqbab2.common.api.navigation.NavigationService;
import de.vw.mib.bap.mqbab2.common.api.navigation.NavigationServiceListener;
import de.vw.mib.datapool.ASLDatapoolObserver;

/* Makes the factory navigation look "fully operable, idle" to the BAP cluster protocol while the phone owns the cluster (written from the
 * measured behaviour of the working Delphi system, own code).
 *
 * The stock NavigationService in the APIFactory slot is replaced by a NavigationGate (see ServiceSwap). The BAP functions read the two values
 * through the slot on every use; when the ownership changes the stock adapter is told that both datapool values changed, so the functions
 * read again. Without the stock adapter being an ASLDatapoolObserver nothing is installed. Everything runs on the ASL thread; a kill file
 * (ClusterGates), uninstall() and the end of the bundle put the stock service back. Errors count and leave the stock service in place.
 *
 * Why a hand-written wrapper and not java.lang.reflect.Proxy: the HMI of the radio brings its own proxy generator (de.vw.mib.reflection) and
 * never uses the standard one, so the standard one may be missing on the target JVM; a plain wrapper class needs nothing special. */
final class ClusterNavigation {
    private static final int MAX_INSTALL_TRIES=8;
    private static ServiceSwap swap;
    private static NavigationGate gate;
    private static volatile boolean wanted;
    /** 0.5.2.19: the phone owns the map place of the cluster, for the yes/no record of the reader thread: y, n, - (never said). */
    private static volatile char ownedMark='-';
    static char owned(){return ownedMark;}
    private static boolean owns;
    private static volatile int tries;
    private static volatile int generation;
    private static boolean conflictSeen;

    private ClusterNavigation(){}

    /** Allowed from now on (the slot is taken at the next chance on the ASL thread). */
    static void install(){
        wanted=true;
        final int token=++generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)installOnAsl();}});
    }

    /** Not wanted any more: the stock service is put back. */
    static void uninstall(){
        wanted=false;
        final int token=++generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)removeOnAsl();}});
    }

    static void setPhoneOwnsCluster(final boolean value){
        final int token=generation;
        Asl.enqueue(new Runnable(){public void run(){if(token==generation)ownsOnAsl(value);}});
    }

    /**
     * Every 2 s from ClusterGates: the stock service may not have existed yet at the last look (the stock code creates it, never this class); once the
     * gate is in, the slot is looked at (the stock code may put its own service back, e.g. when it starts the CarPlay or navigation part again).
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

    static boolean installed(){return gate!=null;}

    private static void installOnAsl(){
        boolean counted=false;
        try{
            if(!wanted||gate!=null)return;
            if(tries>=MAX_INSTALL_TRIES)return;
            if(swap==null)swap=new ServiceSwap(NavigationService.class);
            // the slot as it is: the getter of the factory would CREATE the service if the stock code has not yet, with whatever is ready by now
            Object current=swap.current();
            if(current==null)return;   // not created yet: retry() looks again, no try is used
            tries++;counted=true;
            if(!(current instanceof ASLDatapoolObserver)){fail("navigation service without datapool observer");return;}
            NavigationGate candidate=new NavigationGate((NavigationService)current);
            candidate.phoneOwnsCluster=owns;
            if(!swap.install(current,candidate)){fail("slot changed by another party");return;}
            gate=candidate;
            Stage.set(Stage.NAV_PROXY_STATE,1);Stage.inc(Stage.NAV_PROXY_INSTALLS);
            if(Stage.get(Stage.NAV_PROXY_INSTALLS)==1)Stage.event("navigation gate installed");
            if(owns)notifyChanged();
        }catch(Throwable error){if(!counted)tries++;fail(error.toString());}
    }

    /** The slot holds our gate (fine), the stock service again (put the gate back, not counted against the install tries) or something else (left alone, counted once). */
    private static void repairOnAsl(){
        try{
            NavigationGate mine=gate;
            if(!wanted||mine==null||swap==null)return;
            Object now=swap.current();
            if(now==mine){conflictSeen=false;return;}
            if(now==mine.stock){
                if(swap.install(mine.stock,mine)){
                    conflictSeen=false;
                    Stage.inc(Stage.NAV_PROXY_REPAIRS);
                    if(Stage.get(Stage.NAV_PROXY_REPAIRS)==1)Stage.event("navigation gate put back: the stock service was in the slot again");
                    if(owns)notifyChanged();
                }
            }else if(!conflictSeen){conflictSeen=true;fail("slot taken by another party");}
        }catch(Throwable error){fail(error.toString());}
    }

    private static void removeOnAsl(){
        try{
            NavigationGate old=gate;
            if(old==null||swap==null)return;
            boolean was=old.phoneOwnsCluster;
            old.phoneOwnsCluster=false;
            boolean back=swap.remove(old.stock,old);
            gate=null;
            Stage.set(Stage.NAV_PROXY_STATE,0);
            if(!back)fail("stock service not restored");
            else if(was)notifyStock(old.stock);
            tries=0;
        }catch(Throwable error){gate=null;Stage.set(Stage.NAV_PROXY_STATE,0);fail(error.toString());}
    }

    private static void ownsOnAsl(boolean value){
        try{
            boolean changed=owns!=value;
            owns=value;ownedMark=value?'y':'n';
            if(gate==null){if(wanted&&value)installOnAsl();return;}
            gate.phoneOwnsCluster=value;
            if(changed)notifyChanged();
        }catch(Throwable error){fail(error.toString());}
    }

    private static void notifyChanged(){if(gate!=null)notifyStock(gate.stock);}

    private static void notifyStock(Object stock){
        try{
            if(!(stock instanceof ASLDatapoolObserver))return;
            ASLDatapoolObserver observer=(ASLDatapoolObserver)stock;
            observer.datapoolValueChanged(NavigationServiceListener.NAVIGATION_SERVICE__NAVIGATION_OPERATION_STATE);
            observer.datapoolValueChanged(NavigationServiceListener.NAVIGATION_SERVICE__NAVIGATION_STATUS);
            Stage.inc(Stage.NAV_PROXY_NOTIFIES);
        }catch(Throwable error){fail(error.toString());}
    }

    private static void fail(String why){
        Stage.inc(Stage.NAV_PROXY_ERRORS);
        if(Stage.get(Stage.NAV_PROXY_ERRORS)==1)System.out.println("[mst2-eu-rgi] navigation gate: "+why);
    }
}
