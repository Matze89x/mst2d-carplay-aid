package mst2.eu.cluster;

/* Pure decision rules of MapSwitchOwner (no firmware classes, no I/O: unit tested on the host; written from the measured behaviour of the
 * working Delphi system).
 *
 * The radio shows its map in the display (state 1) or in the cluster (2); between the two come the states 3 and 4 (going back to the display) and
 * 5 (going to the cluster). While the phone video is live the map is sent to the cluster once, as soon as everything is ready. The driver may
 * take it back: when the state goes to 1 after it was 2, 3 or 4, no new try is made. That suppression ends when the map is in the cluster again
 * (the driver put it there himself) or when the phone video starts a new ownership. */
final class MapSwitchRules {
    static final int NOT_AVAILABLE=0,IN_DISPLAY=1,IN_CLUSTER=2,BACK_REQUEST=3,BACK_SHOW_MAP=4,TO_CLUSTER=5;
    static final int NAV_FULL=100,IC_READY=10;
    static final long RETRY_MS=2000;

    private boolean desired,suppressed,sawCluster;
    private int state=-1,overrides;
    private long lastTry;

    /** The phone video ownership changed (or is seen again): desired = live. A new ownership starts without suppression and may try at once. */
    synchronized void ownership(boolean live){
        boolean fresh=live&&!desired;
        if(!live||fresh){suppressed=false;sawCluster=false;}
        if(fresh)lastTry=0;
        desired=live;
        if(desired&&(state==IN_CLUSTER||state==BACK_REQUEST||state==BACK_SHOW_MAP))sawCluster=true;
    }

    /** The switch state read from the cluster map service. Returns true when it changed. */
    synchronized boolean state(int next){
        if(next<0)return false;
        int before=state;
        boolean changed=before!=next;
        state=next;
        if(next==IN_CLUSTER){
            suppressed=false;
            if(desired)sawCluster=true;
        }else if(desired&&(next==BACK_REQUEST||next==BACK_SHOW_MAP)){
            sawCluster=true;
        }else if(desired&&next==IN_DISPLAY&&(before==IN_CLUSTER||before==BACK_REQUEST||before==BACK_SHOW_MAP||sawCluster)){
            if(!suppressed)overrides++;
            suppressed=true;sawCluster=false;
        }
        return changed;
    }

    /** true: the map may be sent to the cluster now (and the attempt is counted at now). */
    synchronized boolean mayTry(boolean supported,int navState,int icState,boolean availableInCluster,long now){
        if(!supported||!desired||navState!=NAV_FULL||gate(icState,availableInCluster,now)!=0)return false;
        lastTry=now;
        return true;
    }

    /**
     * The first condition that holds the switch back (0 = none): 4 the driver switched back, 5 the map is not in the display, 6 the cluster map service
     * is not ready, 7 the switch is not available in the cluster, 8 waiting for the retry time. (1 to 3 are decided by the caller: flag, navigation, service.)
     */
    synchronized int gate(int icState,boolean availableInCluster,long now){
        if(suppressed)return 4;
        if(state!=IN_DISPLAY)return 5;
        if(icState!=IC_READY)return 6;
        if(!availableInCluster)return 7;
        if(lastTry!=0&&now>=lastTry&&now-lastTry<RETRY_MS)return 8;
        return 0;
    }

    synchronized boolean suppressed(){return suppressed;}
    synchronized boolean inCluster(){return state==IN_CLUSTER;}
    synchronized int overrides(){return overrides;}
    synchronized void reset(){desired=false;suppressed=false;sawCluster=false;state=-1;lastTry=0;}
}
