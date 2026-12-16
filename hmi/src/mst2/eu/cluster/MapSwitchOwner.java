package mst2.eu.cluster;

import de.vw.mib.asl.api.navigation.ASLNavigationFactory;
import de.vw.mib.asl.api.navigation.INavServiceStateListener;
import de.vw.mib.asl.api.navigation.map.ASLNavigationMapFactory;
import de.vw.mib.asl.api.navigation.map.instrumentcluster.ICMapListenerAdapter;
import de.vw.mib.asl.api.navigation.map.instrumentcluster.ICMapService;
import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;

/* beta.22: asks the radio to put its map into the instrument cluster while the phone video is live (own code, written from the measured behaviour of the
 * working Delphi system). Without the map in the cluster the factory video stream, into which the phone picture is put, may never run. beta.25: the
 * decisions are in MapSwitchRules (host tested), the cluster map service stays held for the life of the bundle, and the events of the radio wake the
 * state reader at once instead of waiting for its next 250 ms round.
 *
 * It sends the stock event "map view to cluster" (ASLNavigationMapAPI.sendEvMapViewSwitchToKombi) only when ALL of this holds:
 *   - the phone video is live (the caller says so), the feature flag "isNAV_MapSwitch" (index 140 in the P0879D table; looked up by its name, 139 is another flag there) is set, the navigation service is fully operable (state 100),
 *   - the instrument cluster map service is ready (10), the switch is available in the cluster, and the map is shown in the DISPLAY at the moment
 *     (switch state 1), and the last try is at least 2 s ago (the first try of a new phone video comes at once);
 *   - the driver has not switched back by himself since: when the map was in the cluster (states 2, 3, 4) and returns to the display, no new try is made until
 *     the map is in the cluster again or the phone video has started a new ownership.
 * Everything is guarded: an error counts and never leaves this class. */
final class MapSwitchOwner {
    private static final int FEATURE_FLAG_FALLBACK=140;
    private static final String FEATURE_FLAG_NAME="isNAV_MapSwitch";
    private static int featureFlag;
    private static ICMapService service;
    private static boolean navListening,wasLive;
    private static int lastOverrides;
    private static volatile boolean live,wake;
    private static final MapSwitchRules RULES=new MapSwitchRules();
    private static final INavServiceStateListener NAV_LISTENER=new INavServiceStateListener(){public void navServiceStateChanged(){if(live)wake=true;}};
    /* the radio tells the state of the cluster map service: look at it now (the callbacks come on the ASL thread, so they only set a flag) */
    private static final ICMapListenerAdapter IC_LISTENER=new ICMapListenerAdapter(){
        public void updateMapSwitchState(int state){if(live)wake=true;}
        public void updateICMapServiceState(int state){if(live)wake=true;}
    };

    private MapSwitchOwner(){}

    /* true while the radio reports the map as shown in the cluster: the event variant of the map owner hides the stock map renderer only then, not before the
     * switch, because the switch needs the map to be shown in the display (state 1) */
    static synchronized boolean inKombi(){return wasLive&&RULES.inCluster();}

    /** true once after the radio told something that may change the decision (the state reader then does not wait for its next round). */
    static boolean takeWake(){
        if(!wake)return false;
        wake=false;
        Stage.inc(Stage.SWITCH_WAKES);
        return true;
    }

    /** The bundle stops: the cluster map service and the listener are given back. */
    static synchronized void shutdown(){
        wasLive=false;live=false;wake=false;
        RULES.reset();
        release();
    }

    static synchronized void update(boolean phoneVideo){
        try{
            if(!phoneVideo){
                if(wasLive)Stage.event("map switch: phone video ended, state reset");
                wasLive=false;live=false;
                RULES.ownership(false);
                Stage.set(Stage.SWITCH_SUPPRESSED,0);
                return;   // the cluster map service and the listeners stay held: the next video starts without setting them up again
            }
            if(!wasLive){wasLive=true;live=true;Stage.event("map switch: phone video live, watching the cluster map state");}
            RULES.ownership(true);   // a new ownership starts without suppression and may try at once
            if(featureFlag==0){featureFlag=findFeatureFlag();Stage.set(Stage.SWITCH_FLAG,featureFlag);Stage.event("map switch: feature flag number used "+featureFlag);}
            boolean flagSet=ASLFrameworkFactory.getASLFrameworkAPI().getServices().getConfigurationManagerDiag().isFeatureFlagSet(featureFlag);
            Stage.set(Stage.SWITCH_FLAG_SET,flagSet?1:0);
            if(!flagSet){gate(1);return;}
            if(!navListening){ASLNavigationFactory.getNavigationApi().registerNavServiceStateListener(NAV_LISTENER);navListening=true;}
            int navState=ASLNavigationFactory.getNavigationApi().getNavigationServiceState();
            Stage.set(Stage.SWITCH_NAV_STATE,navState);
            if(navState!=MapSwitchRules.NAV_FULL){gate(2);return;}
            if(service==null)service=ASLNavigationFactory.getNavigationApi().getICMapService(IC_LISTENER);
            if(service==null){gate(3);return;}
            int state=service.getMapSwitchState();
            Stage.set(Stage.SWITCH_STATE,state);
            RULES.state(state);
            int icState=service.getICMapServiceState();
            boolean available=service.isMapSwitchFunctionAvailableInKombi();
            Stage.set(Stage.SWITCH_IC_STATE,icState);Stage.set(Stage.SWITCH_AVAILABLE,available?1:0);
            int overrides=RULES.overrides();
            if(overrides!=lastOverrides){lastOverrides=overrides;Stage.inc(Stage.SWITCH_OVERRIDE);Stage.event("map switch: the map went back to the display by itself, no more tries until it is in the cluster again or the phone video starts anew");}
            boolean suppressed=RULES.suppressed();
            if(Stage.get(Stage.SWITCH_SUPPRESSED)==1&&!suppressed)Stage.inc(Stage.SWITCH_SUPPRESS_CLEARED);
            Stage.set(Stage.SWITCH_SUPPRESSED,suppressed?1:0);
            long now=System.currentTimeMillis();
            int blocked=RULES.gate(icState,available,now);
            if(blocked!=0){gate(blocked);return;}
            if(!RULES.mayTry(true,navState,icState,available,now)){gate(8);return;}
            gate(0);
            Stage.inc(Stage.SWITCH_SENT);
            if(Stage.get(Stage.SWITCH_SENT)==1)Stage.event("map switch: map view switched to the cluster (first try)");
            dispatch();
        }catch(Throwable error){
            Stage.inc(Stage.SWITCH_ERRORS);
            if(Stage.get(Stage.SWITCH_ERRORS)==1)System.out.println("[mst2-eu-rgi] map switch error: "+error);
        }
    }

    /* which condition held the switch back at the last look (0 = none, the event is sent): 1 flag not set, 2 navigation service not fully operable, 3 no cluster map
     * service, 4 driver switched back, 5 map not in the display, 6 cluster map service not ready, 7 switch not available in the cluster, 8 waiting for the retry time */
    private static void gate(int code){Stage.set(Stage.SWITCH_GATE,code);}

    /* the flag is looked up by its name in the firmware's own table (index 140 on P0879D, 139 on other firmware builds); 140 when the table cannot be read */
    private static int findFeatureFlag(){
        try{
            String[] names=de.vw.mib.configuration.internal.generated.FeatureFlags.getAllFeatureFlagNames();
            for(int i=0;names!=null&&i<names.length;i++)if(FEATURE_FLAG_NAME.equals(names[i]))return i;
        }catch(Throwable error){Stage.inc(Stage.SWITCH_ERRORS);}
        return FEATURE_FLAG_FALLBACK;
    }

    private static void release(){
        try{
            if(service!=null){service.freeService();service=null;}
            if(navListening){ASLNavigationFactory.getNavigationApi().unregisterNavServiceStateListener(NAV_LISTENER);navListening=false;}
        }catch(Throwable error){service=null;navListening=false;Stage.inc(Stage.SWITCH_ERRORS);}
    }

    /* the event is sent on the ASL thread, as the stock code does */
    private static void dispatch(){
        Asl.enqueue(new Runnable(){public void run(){
            try{ASLNavigationMapFactory.getNavigationMapApi().sendEvMapViewSwitchToKombi();}
            catch(Throwable error){Stage.inc(Stage.SWITCH_ERRORS);}
        }});
    }
}
