package mst2.eu.cluster;

/* Pure decision rules for the instrument-cluster ownership gates (no firmware classes, no I/O: unit tested on the host).
 *
 * While the phone picture is shown in the cluster the factory navigation must look "fully operable but idle" to the cluster
 * protocol (otherwise the cluster keeps drawing its own map or turn arrows over the phone picture), and the factory CarPlay
 * route guidance flag must be reported as off. Written from the measured behaviour of the working Delphi system. */
final class ClusterRules {
    static final int OP_STATE_FULLY_OPERABLE=1,STATUS_IDLE=0;
    /** how long the CarPlay guidance flag is held back before the phone owns the cluster (measured: 8 s) */
    static final long EARLY_MASK_MS=8000;

    /** the video output must be saturated this long before the factory cluster content is given back */
    static final long SATURATED_RELEASE_MS=500;

    private ClusterRules(){}

    /** "The phone owns the cluster": the live phone video, except while the video output has been saturated for SATURATED_RELEASE_MS. */
    static boolean ownsCluster(boolean phoneVideo,boolean saturated,long saturatedSince,long now){
        if(!phoneVideo)return false;
        return !(saturated&&saturatedSince>0&&now>=saturatedSince&&now-saturatedSince>=SATURATED_RELEASE_MS);
    }

    static int navigationOperationState(boolean phoneOwns,int stockValue){return phoneOwns?OP_STATE_FULLY_OPERABLE:stockValue;}
    static int navigationStatus(boolean phoneOwns,int stockValue){return phoneOwns?STATUS_IDLE:stockValue;}

    /**
     * Early-phase mask of the CarPlay route guidance flag. The factory flag turns on a moment before the phone video owns the cluster;
     * for at most EARLY_MASK_MS after the first such moment the flag is held off, so the cluster does not start its own guidance picture
     * that the phone picture would have to replace. Later the stock value shows through again (a long guidance without phone video must
     * not stay hidden). The mask rearms when the guidance flag goes off or the phone owns the cluster.
     */
    static final class EarlyMask {
        private boolean armed;
        private long armedAt;

        /** Test hook and reset: forget the current window. */
        synchronized void reset(){armed=false;armedAt=0;}

        /**
         * @param phoneOwns   the phone video owns the cluster now
         * @param earlyReady  the early phase may be masked (feature on, CarPlay active)
         * @param stockActive the stock guidance flag
         * @param arm         false: look only, do not start a window (periodic re-check)
         * @return true: the flag must be reported as OFF
         */
        synchronized boolean suppressed(boolean phoneOwns,boolean earlyReady,boolean stockActive,long now,boolean arm){
            if(phoneOwns||!stockActive){armed=false;armedAt=0;return phoneOwns;}
            if(!earlyReady)return false;
            if(!armed){
                if(arm){armed=true;armedAt=now;}
                return true;
            }
            return now>=armedAt&&now-armedAt<EARLY_MASK_MS;
        }
    }

    /** The value the CarPlay gate reports for isCarPlayRouteGuidanceActive(). */
    static boolean carPlayGuidance(EarlyMask mask,boolean stockActive,boolean phoneOwns,boolean earlyReady,long now,boolean arm){
        if(!stockActive){mask.reset();return false;}
        return !mask.suppressed(phoneOwns,earlyReady,stockActive,now,arm);
    }

    /**
     * Early window of the navigation gate (beta.25). The phone video needs a moment after CarPlay connected (or the factory guidance started)
     * before it owns the cluster. During that moment the factory navigation must already look "fully operable but idle", otherwise it draws its
     * own map or arrows into the cluster first and the phone picture has to push them out. The window opens on a rising edge of "CarPlay
     * connected or phone video live", of "phone video live" or of "factory guidance active", lasts EARLY_MASK_MS, is not opened while the phone
     * owns the cluster (the mask is on anyway), and is closed without any of the three or after the phone video was given up (saturated output).
     * Measured on the working Delphi system; the facts are the same ones as for the CarPlay guidance flag above.
     */
    static final class EarlyWindow {
        private boolean armed,sessionSeen,videoSeen,guidanceSeen;
        private long armedAt;

        synchronized void reset(){armed=false;armedAt=0;sessionSeen=false;videoSeen=false;guidanceSeen=false;}

        /**
         * @param enabled  the cluster feature is on (the owner did not switch it off)
         * @param released the phone video was given up because the output is saturated (the factory content must show)
         * @param session  CarPlay is connected or the phone video is live
         * @param video    the phone video is live (and CarPlay not known to be disconnected)
         * @param guidance the factory guidance is active (and CarPlay not known to be disconnected)
         * @param owns     the phone video owns the cluster now
         * @return true: inside the window
         */
        synchronized boolean inWindow(boolean enabled,boolean released,boolean session,boolean video,boolean guidance,boolean owns,long now){
            if(!enabled){reset();return false;}
            if(owns){armed=false;armedAt=0;sessionSeen=session;videoSeen=video;guidanceSeen=guidance;return false;}
            if(!(session||video||guidance)||released){reset();return false;}
            if(session&&!sessionSeen||video&&!videoSeen||guidance&&!guidanceSeen){armed=true;armedAt=now;}
            sessionSeen=session;videoSeen=video;guidanceSeen=guidance;
            if(armed&&now>=armedAt&&now-armedAt<EARLY_MASK_MS)return true;
            armed=false;
            return false;
        }

        synchronized boolean armed(){return armed;}
    }

    /**
     * The guidance of the phone is shown as arrows and texts of the radio. The factory flag "CarPlay guides" makes the cluster say that the navigation runs on the
     * phone (InfoStates of the navigation, value 6), so it must be off then as well, also without a picture of the phone. Short gaps between two maneuvers count
     * as shown.
     */
    static final class GuidanceShown {
        static final long HOLD_MS=6000;
        private boolean seen;
        private long last;
        synchronized boolean update(boolean shown,boolean connected,long now){
            if(!connected){seen=false;return false;}
            if(shown){seen=true;last=now;return true;}
            if(seen&&(now<last||now-last>=HOLD_MS))seen=false;
            return seen;
        }
        synchronized void reset(){seen=false;}
    }

    /** The switch file carplay.cluster: the first three characters (after blanks, any case) are "off" = the second display is not offered, no phone picture will come. */
    static boolean clusterOff(String text){
        if(text==null)return false;
        int i=0;
        while(i<text.length()&&(text.charAt(i)==' '||text.charAt(i)=='\t'||text.charAt(i)=='\r'||text.charAt(i)=='\n'))i++;
        return i+3<=text.length()&&Character.toLowerCase(text.charAt(i))=='o'&&Character.toLowerCase(text.charAt(i+1))=='f'&&Character.toLowerCase(text.charAt(i+2))=='f';
    }

    /** The mask of the navigation gate: the phone owns the cluster, or the early window is open and CarPlay is not known to be disconnected. */
    static boolean navigationMask(boolean owns,boolean inWindow,boolean disconnected){return owns||inWindow&&!disconnected;}

    /**
     * The RAM file /dev/shmem/mst2-eu-instructions (written by the native video part when it builds the answer to /info and when the URL offered to
     * the phone changes): "native" when the offered URL is the map form (the cluster map is drawn by the phone itself), "carplay" for every other
     * URL (the phone draws instruction cards). The first characters decide, case sensitive, nothing is skipped: "carplay" = the phone shows the
     * guidance itself and the guidance data must not be published to the cluster as well. A missing file, an empty file or any other content
     * (above all "native") is the safe default: publish as before.
     */
    /** 0.5.2.22: are the values for the cluster held back while the phone draws its own cards (carplay)? No - never any more. Until 0.5.2.21 they were,
     *  so that nothing stood twice; the owner wants the values in the cluster always, whatever the map shows (2027-01-02). The one place that decides it. */
    static boolean holdBack(boolean carplay){return false;}
    static boolean instructionsCarplay(String text){return text!=null&&text.startsWith("carplay");}

    /** Reports the changes of the verdict of the instructions file, once per change (the caller acts on a change only). */
    static final class InstructionsGate {
        static final int NONE=0,ENTER_CARPLAY=1,LEAVE_CARPLAY=2;
        private boolean carplay;

        /** @param text the text read from the file, null when the file is missing or unreadable */
        synchronized int update(String text){
            boolean now=instructionsCarplay(text);
            if(now==carplay)return NONE;
            carplay=now;
            return now?ENTER_CARPLAY:LEAVE_CARPLAY;
        }

        /** true: the last text read began with "carplay" (the guidance of the phone is held back) */
        synchronized boolean carplay(){return carplay;}

        synchronized void reset(){carplay=false;}
    }
}
