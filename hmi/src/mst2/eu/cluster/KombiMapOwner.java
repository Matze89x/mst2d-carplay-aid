package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.framework.internal.framework.ServiceManager;

/* Keeps the stock map renderer hidden only while the phone video is live.
 * The cluster remains the authority for OFF/REDUCED/FULL data rate; these are
 * the exact events used by the stock NavigationMapAdapter for renderer
 * visibility, and are always dispatched on the ASL thread. */
final class KombiMapOwner {
    private static final int VISIBLE=1074841845;
    private static final int INVISIBLE=1074841846;
    private static final long REFRESH_MS=2000;
    private static boolean owned;
    private static long sent;

    private KombiMapOwner() {}

    static synchronized void update(boolean phoneVideo) {
        long now=System.currentTimeMillis();
        if(phoneVideo&&(!owned||now-sent>=REFRESH_MS)){
            if(!owned)Stage.event("stock map renderer hidden: phone video is live");
            owned=true;sent=now;Stage.inc(Stage.MAP_HIDE_SENT);dispatch(INVISIBLE);
        } else if(!phoneVideo&&owned){
            Stage.event("stock map renderer shown again: no phone video");
            owned=false;sent=now;Stage.inc(Stage.MAP_SHOW_SENT);dispatch(VISIBLE);
        }
    }

    private static void dispatch(final int event) {
        try {
            ASLFrameworkFactory.getASLFrameworkAPI().getServices().getASLThreadSwitch().enqueue(
                new Runnable(){public void run(){
                    try {
                        ServiceManager.eventMain.getEventDispatcher().sendSafe(
                            ServiceManager.mGenericEventFactory.newEvent(event));
                    } catch(Throwable error){
                        Stage.inc(Stage.MAP_DISPATCH_ERRORS);System.out.println("[mst2-eu-rgi] map ownership event failed: "+error);
                    }
                }});
        } catch(Throwable error){
            Stage.inc(Stage.MAP_DISPATCH_ERRORS);System.out.println("[mst2-eu-rgi] map ownership ASL unavailable: "+error);
        }
    }
}
