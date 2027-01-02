package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;

/* Switchboard of the four cluster ownership parts: the navigation gate, the CarPlay guidance gate, the cluster stream recovery and the cluster map
 * renderer owner (see ClusterNavigation, ClusterCarPlay, KombiStreamRecovery, KombiMapOwner). The activator starts and stops it; the state reader
 * calls update() every 250 ms and poll() every 2 s. Nothing here blocks: the heavy work is queued to the ASL thread by the parts themselves.
 *
 * Kill switches (RAM files, like the one of the whole bundle): /dev/shmem/mst2-eu-navproxy.off, /dev/shmem/mst2-eu-cpproxy.off,
 * /dev/shmem/mst2-eu-recovery.off, /dev/shmem/mst2-eu-mapowner.off. A part is only installed while its file is absent AND the bundle kill switch /
 * boot-loop breaker is not set; a file that appears later puts the stock service back (or finishes a half done cluster cycle, or shows the cluster
 * map renderer again) within about 2 s; deleting the file installs the part again. /dev/shmem/mst2-eu-mapowner.events makes the map owner use the stock
 * events instead of the map DSI.
 *
 * "The phone owns the cluster" is the live phone video, except while the video output is saturated for 500 ms (then the factory cluster
 * content must show again until the output recovers).
 *
 * The navigation gate follows a wider mask than the ownership (beta.25): it also holds in the early window after CarPlay connected or the
 * phone video / the factory guidance started (ClusterRules.EarlyWindow), so the factory navigation cannot occupy the cluster before the phone
 * picture is there. The stock CarPlay service is sampled every 500 ms for that (ClusterCarPlay.sample).
 *
 * The owner's switch carplay.cluster ("off" as the first three characters, RAM file first, then the persistent copy: the same rule as the native
 * part) turns the early window off: the second display is not offered then, no phone picture will come.
 *
 * Optional input: /dev/shmem/mst2-eu-output.health, written by the native video part: a first word starting with "sat" says the output
 * is saturated. A missing or unreadable file means "not saturated". (The native video part writes it, see include/dcc_health.h: 16 bytes, "sat <n>" or
 * "ok", renewed every second while it holds; this class does not look at the age of the file.) */
final class ClusterGates {
    static final String NAV_OFF="/dev/shmem/mst2-eu-navproxy.off",CP_OFF="/dev/shmem/mst2-eu-cpproxy.off",REC_OFF="/dev/shmem/mst2-eu-recovery.off";
    static final String MAP_OFF="/dev/shmem/mst2-eu-mapowner.off",MAP_EVENTS="/dev/shmem/mst2-eu-mapowner.events";
    static final String CLUSTER_RAM="/dev/shmem/mst2-eu-carplay.cluster",CLUSTER_FILE="/extbin/apps/mst2-eu-carplay-maps/carplay.cluster";
    static final String ARROWS_SWITCH="/dev/shmem/mst2-eu-feat-arrows",VIEWS_SWITCH="/dev/shmem/mst2-eu-feat-views";
    static final String HEALTH="/dev/shmem/mst2-eu-output.health";
    static final long HEALTH_POLL_MS=1000,REFRESH_MS=1000,SAMPLE_MS=500;

    private static boolean started,navOn,cpOn,recOn,mapOn,recBroken,lastOwns,lastEarly,lastNav,lastWindow,haveOwns,lastSaturated,clusterOn=true;
    private static long satSince,healthRead,lastRefresh,lastSample;
    private static final ClusterRules.GuidanceShown ARROWS=new ClusterRules.GuidanceShown();
    private static boolean arrowsOn=true;
    private static boolean viewUsed,viewFailed;               // 0.5.2.16: the view of the cluster (ClusterView), on every radio
    private static int notes;
    private static final ClusterRules.EarlyWindow WINDOW=new ClusterRules.EarlyWindow();

    private ClusterGates(){}

    /** The activator started the bundle: the parts may be installed (unless a kill switch says no). */
    static synchronized void start(){
        started=true;
        apply(Guard.killed());
    }

    /** The bundle stops: everything is put back. */
    static synchronized void stop(){
        started=false;
        apply(true);
        try{ViewKey.stop();}catch(Throwable ignored){}
        if(viewUsed){viewUsed=false;try{ClusterView.stop();}catch(Throwable ignored){}}
        try{CarLight.stop();}catch(Throwable ignored){}
        try{ScreenGate.stop();}catch(Throwable ignored){}
        haveOwns=false;lastOwns=false;lastEarly=false;lastNav=false;lastWindow=false;
        WINDOW.reset();ARROWS.reset();
        MapSwitchOwner.shutdown();
    }

    /** Every 2 s from the state reader: kill switches, the switch of the owner. */
    static synchronized void poll(boolean bundleKilled){
        if(!started)return;
        if(bundleKilled)Stage.set(Stage.GATES_KILL_SEEN,1);
        boolean off=clusterSwitchOff();
        clusterOn=!off;
        String arrows=firstText(ARROWS_SWITCH);
        arrowsOn=arrows==null||!arrows.startsWith("0");
        Stage.set(Stage.CLUSTER_SWITCH_OFF,off?1:0);
        if(mapOn){try{KombiMapOwner.setForceEvents(exists(MAP_EVENTS));}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}}
        apply(bundleKilled);
        try{ViewKey.poll(bundleKilled);}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
        AutoView.poll(bundleKilled);   // 0.5.2.10: the choice "Automatic" of the map view; does nothing with another choice
        String views=firstText(VIEWS_SWITCH);
        boolean viewsOn=views==null||!views.startsWith("0");   // 0.5.2.16: menu switch "Follow the cluster view (test)", on unless the file says 0
        if(viewUsed&&(bundleKilled||!viewsOn)){viewUsed=false;try{ClusterView.stop();}catch(Throwable ignored){}}
        if(!bundleKilled&&!viewFailed&&viewsOn){       // 0.5.2.16: the view of the cluster for the CarPlay part, on every radio; the record of it only with the debug file (ClusterView)
            try{viewUsed=true;ClusterView.poll();}catch(Throwable error){viewFailed=true;Stage.inc(Stage.GATES_ERRORS);}
        }
        try{SettingsRecord.poll();}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}   // 0.5.3.12: all settings, a record only
        // 0.5.3.15: the low beam counts for the map colours, on every radio (0.5.3.11: a record only, with the debug file)
        if(bundleKilled){try{CarLight.stop();}catch(Throwable ignored){}}
        else{try{CarLight.poll();}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}}
        try{ScreenGate.poll(bundleKilled);}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
        try{
            if(navOn)ClusterNavigation.retry();   // the stock services are created by the stock code, maybe later than the first try; later they are looked at
            if(cpOn)ClusterCarPlay.retry();
        }catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
    }

    private static void apply(boolean killedAll){
        boolean wantNav=started&&!killedAll&&!exists(NAV_OFF);
        boolean wantCp=started&&!killedAll&&!exists(CP_OFF);
        boolean wantRec=started&&!killedAll&&!recBroken&&!exists(REC_OFF);
        boolean wantMap=started&&!killedAll&&!exists(MAP_OFF);
        if(wantNav&&!navOn){navOn=true;guard("navigation gate",0);}
        else if(!wantNav&&navOn){navOn=false;guard("navigation gate",1);}
        if(wantCp&&!cpOn){cpOn=true;guard("CarPlay gate",2);}
        else if(!wantCp&&cpOn){cpOn=false;guard("CarPlay gate",3);}
        if(wantRec&&!recOn){recOn=true;guard("stream recovery",4);}
        else if(!wantRec&&recOn){recOn=false;guard("stream recovery",5);}
        if(wantMap&&!mapOn){mapOn=true;guard("map renderer owner",6);}
        else if(!wantMap&&mapOn){mapOn=false;guard("map renderer owner",7);}
    }

    /* every call into a part is guarded: a part that cannot even be loaded counts and is left alone from then on */
    private static void guard(String what,int action){
        try{
            switch(action){
                case 0:ClusterNavigation.install();if(haveOwns)ClusterNavigation.setPhoneOwnsCluster(lastNav);break;
                case 1:ClusterNavigation.uninstall();break;
                case 2:ClusterCarPlay.install();ClusterCarPlay.setEarlyReady(haveOwns?lastEarly:true);if(haveOwns)ClusterCarPlay.setPhoneOwnsCluster(lastOwns);break;
                case 3:ClusterCarPlay.uninstall();break;
                case 4:KombiStreamRecovery.install();break;
                case 5:KombiStreamRecovery.uninstall();break;
                case 6:KombiMapOwner.install();break;
                default:KombiMapOwner.uninstall();break;
            }
        }catch(Throwable error){
            Stage.inc(Stage.GATES_ERRORS);
            if(action==4)recBroken=true;
            if(Stage.get(Stage.GATES_ERRORS)==1)System.out.println("[mst2-eu-rgi] cluster part ("+what+") failed: "+error);
        }
    }

    /**
     * Every 250 ms from the state reader. phoneVideo: the live phone video seen in the shared video slot.
     * Cheap: the parts only get a job when something changed (or once a second for time-driven changes).
     */
    static synchronized void update(boolean phoneVideo,long now){
        if(!started)return;
        try{
            boolean saturated=outputSaturated(now);
            if(saturated){if(satSince==0||now<satSince)satSince=now;}else satSince=0;
            lastSaturated=saturated;
            boolean owns=ClusterRules.ownsCluster(phoneVideo,saturated,satSince,now);
            // the early phase of the CarPlay guidance may be held back unless the live phone video is not owning the cluster (saturated output)
            boolean early=(clusterOn||arrowsOn)&&(!phoneVideo||owns);
            if(now<lastSample||now-lastSample>=SAMPLE_MS){lastSample=now;ClusterCarPlay.sample();}
            int connection=ClusterCarPlay.connectedState();
            boolean disconnected=connection==ClusterCarPlay.CONN_NO,connected=connection==ClusterCarPlay.CONN_YES;
            boolean video=phoneVideo&&!disconnected;
            boolean guidance=!disconnected&&ClusterCarPlay.stockGuidance();
            boolean window=WINDOW.inWindow(clusterOn,phoneVideo&&!owns,connected||video,video,guidance,owns,now);
            boolean navMask=ClusterRules.navigationMask(owns,window,disconnected);
            boolean early8=navMask&&!owns;
            if(early8&&!lastWindow)Stage.inc(Stage.NAV_EARLY_STARTS);
            lastWindow=early8;
            Stage.set(Stage.NAV_EARLY_NOW,early8?1:0);
            boolean cpHidden=owns||ARROWS.update(Publisher.shown()!=null,connected,now);      // arrows of the radio: the same as with the picture of the phone
            if(cpHidden&&!owns&&!lastOwns&&notes<10){notes++;Stage.event("arrows of the radio without a picture of the phone, map offered: "+clusterOn);}
            boolean cpChanged=!haveOwns||cpHidden!=lastOwns||early!=lastEarly;
            boolean navChanged=!haveOwns||navMask!=lastNav;
            haveOwns=true;lastOwns=cpHidden;lastEarly=early;lastNav=navMask;
            if(navChanged&&navOn)ClusterNavigation.setPhoneOwnsCluster(navMask);
            if(cpChanged&&cpOn){ClusterCarPlay.setPhoneOwnsCluster(cpHidden);ClusterCarPlay.setEarlyReady(early);}
            if(navChanged||cpChanged)lastRefresh=now;
            else if(cpOn&&(now<lastRefresh||now-lastRefresh>=REFRESH_MS)){
                lastRefresh=now;
                ClusterCarPlay.refresh();   // the early mask of the guidance flag may have run out
            }
            if(recOn)KombiStreamRecovery.tick(now,saturated,owns,phoneVideo,CarrierState.carrier(now),connected);
        }catch(Throwable error){
            Stage.inc(Stage.GATES_ERRORS);
            if(Stage.get(Stage.GATES_ERRORS)==1)System.out.println("[mst2-eu-rgi] cluster update failed: "+error);
        }
    }

    private static boolean outputSaturated(long now){
        if(healthRead!=0&&now>=healthRead&&now-healthRead<HEALTH_POLL_MS)return lastSaturated;
        healthRead=now;
        try{
            File file=new File(HEALTH);
            if(!file.exists())return false;
            byte[] bytes=new byte[8];
            FileInputStream input=new FileInputStream(file);
            int used=0;
            try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
            return used>=3&&bytes[0]=='s'&&bytes[1]=='a'&&bytes[2]=='t';
        }catch(Throwable ignored){return false;}
    }

    /** true: carplay.cluster says "off" (the RAM file wins even when it says something else, then the persistent copy). */
    private static boolean clusterSwitchOff(){
        String text=firstText(CLUSTER_RAM);
        if(text==null)text=firstText(CLUSTER_FILE);
        return text!=null&&ClusterRules.clusterOff(text);
    }

    /** The first 8 bytes of a file as text; null when it cannot be read. */
    private static String firstText(String path){
        try{
            File file=new File(path);
            if(!file.exists())return null;
            byte[] bytes=new byte[8];
            FileInputStream input=new FileInputStream(file);
            int used=0;
            try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
            return new String(bytes,0,used,"US-ASCII");
        }catch(Throwable ignored){return null;}
    }

    private static boolean exists(String path){try{return new File(path).exists();}catch(Throwable ignored){return false;}}
}
