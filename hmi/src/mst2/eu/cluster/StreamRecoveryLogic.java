package mst2.eu.cluster;

/* Time machine of the cluster stream recovery (no firmware classes, no I/O: unit tested on the host).
 *
 * Problem: the cluster picture can freeze or stay black when the cluster stream sink is saturated or lost its sync, or when the phone video
 * takes over a cluster channel that was started before. The cure measured on the working Delphi system is a cycle on the cluster display:
 * set its update rate to 0 (deactivate), wait, set the previous rate again (re-enable). This class only decides WHEN; the caller does the
 * DSI calls and reports the result (deactivateSent / reenableSent). All times are milliseconds of one monotonic caller clock.
 *
 * Facts (measured, see README of the bundle): debounce 2000, re-enable delay 750 (or the acknowledgement of the deactivation after 250),
 * re-enable retry 500, cooldown 15000 doubling up to 60000, at most 3 cycles in a row, disconnect reset 3000, take-over resync after 250
 * (give up 20000, minimum spacing 3000), sync request debounce 500. Rate values are those of DSIDisplayManagement.setUpdateRate.
 *
 * Carrier mode (beta.25): when the native video part carries the phone picture inside the factory stream (see CarrierState), the factory
 * pipeline keeps writing its constant stream and only the content is exchanged. A cycle on the cluster display would then be a visible dropout
 * exactly when the picture starts, so in carrier mode a saturated output and a sync request that stays open are ignored and the phone video
 * take-over is only counted, never cycled. */
final class StreamRecoveryLogic {
    static final int DISPLAY_CLUSTER=4;
    static final int GFX_UNAVAILABLE=0,GFX_AVAILABLE=1;
    static final int DATARATE_OFF=0,DATARATE_REDUCED=1,DATARATE_FULL=2;
    static final int RATE_FULL_FALLBACK=10,RATE_REDUCED_FALLBACK=1;

    static final int PHASE_IDLE=0,PHASE_WAIT_REENABLE=1;
    static final int ACT_NONE=0,ACT_DEACTIVATE=1,ACT_REENABLE=2;

    static final long SATURATED_DEBOUNCE_MS=2000,REENABLE_DELAY_MS=750,DEACTIVATE_ACK_MIN_MS=250,REENABLE_RETRY_MS=500,
        RECOVERY_COOLDOWN_MS=15000,MAX_COOLDOWN_MS=60000,DISCONNECT_RESET_MS=3000,SYNC_REQ_DEBOUNCE_MS=500,TAB_WAKE_DEBOUNCE_MS=500,
        TAKEOVER_RESYNC_DELAY_MS=250,TAKEOVER_GIVE_UP_MS=20000,TAKEOVER_MIN_SPACING_MS=3000,
        /** safety net of this implementation: a deactivated cluster is re-enabled after this time even if the sink never reported "available" */
        REENABLE_FORCE_MS=5000;
    static final int MAX_CONSECUTIVE=3;

    // what the cluster told us
    private int lastStockRate=-1,lastConfirmedRate=-1,gfxState=-1,dataRate=-1;
    private boolean sawGfxUnavailable,syncNeeded;
    // cycle
    private int phase=PHASE_IDLE,pendingRestoreRate,actionRate;
    private boolean deactivateAcked,actionIsTakeover,actionIsDisconnected;
    private long phaseStarted,lastReenableAttempt,lastDeactivateAttempt,saturatedSince,disconnectedSince,lastRecoveryCompleted,healthySince,lastTick;
    private long currentCooldown=RECOVERY_COOLDOWN_MS;
    private int consecutive,attempts;
    private boolean disconnectedRecoveryDone;
    // phone video episodes
    private boolean lastPhoneVideo,seenPhoneVideoOff,anyChannelStartSeen,episodeHasChannelStart,episodeHandled=true;
    private long ownedSince;
    private int takeoverResyncs,takeoverEvidenced,takeoverSkipped;
    // sync requests
    private boolean pendingSync,pendingTabWake;
    private long lastSyncReq,lastTabWakeSync,syncRequestedAt;
    private int syncRequests,tabWakeSyncs,syncStuckCycles;
    private boolean lastSaturated,lastOwns,lastDisconnected,lastCarrier,lastConnected;
    private int carrierEpisodes;

    // ---- events from the cluster (any thread) ----

    /** The factory code set the update rate of the cluster display (not our own call). */
    synchronized void stockRate(int rate){
        int before=lastStockRate,confirmed=lastConfirmedRate;
        lastStockRate=rate;
        if(phase==PHASE_WAIT_REENABLE){
            if(rate==0){clearCycle();}
            else if(rate>0){lastRecoveryCompleted=lastTick>0?lastTick:phaseStarted;clearCycle();}
        }
        if((before==0||before<0&&confirmed==0)&&rate>0&&wakeSyncWanted())pendingTabWake=true;
        if(before<=0&&rate>0)noteChannelStart();
    }

    /** The answer of setUpdateRate / getUpdateRate for the cluster display. */
    synchronized void confirmedRate(int rate){
        int before=lastConfirmedRate;
        lastConfirmedRate=rate;
        if(phase==PHASE_WAIT_REENABLE&&rate==0)deactivateAcked=true;
        if(before==0&&rate>0){if(wakeSyncWanted())pendingTabWake=true;noteChannelStart();}
    }

    synchronized void gfxState(int state){
        int before=gfxState;
        gfxState=state;
        if(state==GFX_UNAVAILABLE)sawGfxUnavailable=true;
        if(state!=GFX_UNAVAILABLE&&phase==PHASE_WAIT_REENABLE&&pendingRestoreRate>0)lastReenableAttempt=0;
        if(state==GFX_AVAILABLE&&(before==GFX_UNAVAILABLE||sawGfxUnavailable)){
            noteChannelStart();
            if(wakeSyncWanted())pendingTabWake=true;
            sawGfxUnavailable=false;
        }else if(state==GFX_AVAILABLE)sawGfxUnavailable=false;
    }

    synchronized void dataRate(int rate){
        int before=dataRate;
        dataRate=rate;
        boolean stockOff=lastStockRate==0||lastStockRate<0&&lastConfirmedRate==0;
        if(before==DATARATE_OFF&&rate>DATARATE_OFF){
            if(!stockOff&&wakeSyncWanted())pendingTabWake=true;
            noteChannelStart();
        }
    }

    /** The cluster asks for a new sync point (true) or says it has one (false). */
    synchronized void requestSync(boolean needed){
        if(needed){
            noteChannelStart();
            syncNeeded=true;
            if(!lastDisconnected&&!lastSaturated)pendingSync=true;
        }else{
            syncNeeded=false;
            syncRequestedAt=0;
        }
    }

    /** The DSI services went away or came back: a pending re-enable may be tried again at once. */
    synchronized void servicesChanged(){lastReenableAttempt=0;lastDeactivateAttempt=0;}

    // ---- the clock ----

    /** One step without carrier mode and without a known connection. Returns ACT_*; for ACT_REENABLE and ACT_DEACTIVATE take the rate from actionRate(). */
    synchronized int tick(long now,boolean saturated,boolean owns,boolean disconnected,boolean phoneVideo){
        return tick(now,saturated,owns,disconnected,phoneVideo,false,false);
    }

    /**
     * One step. carrier: the native video part carries the phone picture inside the factory stream (no display cycle then, see the class comment).
     * connected: CarPlay is known to be connected (a channel start then wakes the encoder even before the phone video owns the cluster).
     */
    synchronized int tick(long now,boolean saturated,boolean owns,boolean disconnected,boolean phoneVideo,boolean carrier,boolean connected){
        int action=ACT_NONE;
        actionIsTakeover=false;actionIsDisconnected=false;
        lastCarrier=carrier;lastConnected=connected;
        // a sync request that stays open although we asked for a new sync point counts like saturation (this implementation only)
        boolean stuck=syncNeeded&&syncRequestedAt!=0&&now>=syncRequestedAt&&now-syncRequestedAt>=SATURATED_DEBOUNCE_MS&&owns&&!disconnected;
        boolean sat=(saturated||stuck)&&!carrier;
        if(phoneVideo&&!lastPhoneVideo){
            episodeHasChannelStart=!seenPhoneVideoOff&&anyChannelStartSeen;
            episodeHandled=false;
        }else if(!phoneVideo){seenPhoneVideoOff=true;episodeHandled=true;}
        lastPhoneVideo=phoneVideo;
        if(owns&&!sat&&!disconnected){if(ownedSince==0||now<ownedSince)ownedSince=now;}else ownedSince=0;
        if(disconnected){pendingSync=false;pendingTabWake=false;syncNeeded=false;syncRequestedAt=0;}
        else if(sat)pendingSync=false;
        lastTick=now;lastSaturated=sat;lastOwns=owns;lastDisconnected=disconnected;

        if(phase==PHASE_WAIT_REENABLE){
            long elapsed=now>=phaseStarted?now-phaseStarted:REENABLE_DELAY_MS;
            if(lastStockRate==0||pendingRestoreRate<=0){
                lastRecoveryCompleted=now;clearCycle();
            }else if((elapsed>=REENABLE_DELAY_MS||deactivateAcked&&elapsed>=DEACTIVATE_ACK_MIN_MS)
                &&(gfxState!=GFX_UNAVAILABLE||elapsed>=REENABLE_FORCE_MS)
                &&(lastReenableAttempt==0||now<lastReenableAttempt||now-lastReenableAttempt>=REENABLE_RETRY_MS)){
                action=ACT_REENABLE;actionRate=pendingRestoreRate;lastReenableAttempt=now;
            }
        }else if(disconnected){
            healthySince=0;
            if(!sat){
                disconnectedRecoveryDone=false;
                if(saturatedSince!=0)saturatedSince=0;
                if(consecutive>0||currentCooldown!=RECOVERY_COOLDOWN_MS){
                    if(disconnectedSince==0||now<disconnectedSince)disconnectedSince=now;
                    else if(now-disconnectedSince>=DISCONNECT_RESET_MS){consecutive=0;currentCooldown=RECOVERY_COOLDOWN_MS;disconnectedSince=0;}
                }
            }else{
                disconnectedSince=0;
                if(!disconnectedRecoveryDone){
                    if(saturatedSince==0||now<saturatedSince)saturatedSince=now;
                    else if(saturationCycleAllowed(now)&&(actionRate=restoreRate())>0){lastDeactivateAttempt=now;action=ACT_DEACTIVATE;actionIsDisconnected=true;}
                }else saturatedSince=0;
            }
        }else{
            disconnectedSince=0;disconnectedRecoveryDone=false;
            if(owns&&!sat){
                saturatedSince=0;
                if(consecutive>0||currentCooldown!=RECOVERY_COOLDOWN_MS){
                    if(healthySince==0||now<healthySince)healthySince=now;
                    else if(now-healthySince>=RECOVERY_COOLDOWN_MS){consecutive=0;currentCooldown=RECOVERY_COOLDOWN_MS;healthySince=0;}
                }
                if(lastPhoneVideo&&!episodeHandled){
                    long ownedFor=ownedSince!=0&&now>=ownedSince?now-ownedSince:0;
                    if(carrier){episodeHandled=true;carrierEpisodes++;}
                    else if(episodeHasChannelStart){episodeHandled=true;takeoverEvidenced++;}
                    else if(ownedFor>=TAKEOVER_GIVE_UP_MS){episodeHandled=true;takeoverSkipped++;}
                    else if(ownedFor>=TAKEOVER_RESYNC_DELAY_MS&&!recent(lastRecoveryCompleted,now,TAKEOVER_MIN_SPACING_MS)
                        &&!recent(lastDeactivateAttempt,now,REENABLE_RETRY_MS)&&(actionRate=restoreRate())>0){
                        lastDeactivateAttempt=now;action=ACT_DEACTIVATE;actionIsTakeover=true;
                    }
                }
            }else{
                healthySince=0;
                if(!sat){saturatedSince=0;}
                else if(saturatedSince==0||now<saturatedSince)saturatedSince=now;
                else if(saturationCycleAllowed(now)&&(actionRate=restoreRate())>0){
                    lastDeactivateAttempt=now;action=ACT_DEACTIVATE;
                    if(stuck&&!saturated)syncStuckCycles++;
                }
            }
        }
        return action;
    }

    private boolean saturationCycleAllowed(long now){
        return now-saturatedSince>=SATURATED_DEBOUNCE_MS&&consecutive<MAX_CONSECUTIVE
            &&!recent(lastRecoveryCompleted,now,currentCooldown)&&!recent(lastDeactivateAttempt,now,REENABLE_RETRY_MS);
    }

    private static boolean recent(long then,long now,long window){return then!=0&&now>=then&&now-then<window;}

    /** The rate a deactivated cluster display goes back to (0: nothing known, do not cycle). */
    int restoreRate(){
        if(lastStockRate==0||gfxState==GFX_UNAVAILABLE)return 0;
        if(lastStockRate>0)return lastStockRate;
        if(lastConfirmedRate==0)return 0;
        if(lastConfirmedRate>0)return lastConfirmedRate;
        if(dataRate==DATARATE_FULL)return RATE_FULL_FALLBACK;
        if(dataRate==DATARATE_REDUCED)return RATE_REDUCED_FALLBACK;
        if(dataRate==DATARATE_OFF)return 0;
        return gfxState==GFX_AVAILABLE?RATE_FULL_FALLBACK:0;
    }

    synchronized int actionRate(){return actionRate;}
    synchronized boolean actionIsTakeover(){return actionIsTakeover;}

    /** The caller sent set-rate(cluster, 0). ok=false: nothing changes, the next tick may try again. */
    synchronized void deactivateSent(boolean ok,long now){
        if(!ok)return;
        if(phase==PHASE_IDLE&&lastStockRate!=0){
            pendingRestoreRate=lastStockRate>0?lastStockRate:actionRate;
            deactivateAcked=false;phase=PHASE_WAIT_REENABLE;phaseStarted=now;lastReenableAttempt=0;lastDeactivateAttempt=0;
            saturatedSince=0;healthySince=0;attempts++;
            if(actionIsDisconnected)disconnectedRecoveryDone=true;
            if(actionIsTakeover){episodeHandled=true;takeoverResyncs++;}
            else{consecutive++;long next=currentCooldown*2;currentCooldown=next>MAX_COOLDOWN_MS?MAX_COOLDOWN_MS:next;}
        }
    }

    /** The caller sent set-rate(cluster, restore rate). */
    synchronized void reenableSent(boolean ok,long now){
        if(phase!=PHASE_WAIT_REENABLE)return;
        if(ok||lastStockRate==0){lastRecoveryCompleted=now;clearCycle();}
    }

    private void clearCycle(){
        phase=PHASE_IDLE;pendingRestoreRate=0;deactivateAcked=false;phaseStarted=0;lastReenableAttempt=0;saturatedSince=0;
    }

    private void noteChannelStart(){anyChannelStartSeen=true;if(lastPhoneVideo&&!episodeHasChannelStart)episodeHasChannelStart=true;}

    private boolean wakeSyncWanted(){return !lastDisconnected&&(lastOwns||lastSaturated||phase==PHASE_WAIT_REENABLE||lastConnected);}

    // ---- sync requests (a request file for the video encoder) ----

    /** true: write a sync request now (then call syncWritten). */
    synchronized boolean syncDue(long now){
        if(lastDisconnected){pendingSync=false;pendingTabWake=false;return false;}
        boolean wake=pendingTabWake;
        if(wake&&lastTabWakeSync>0&&now>=lastTabWakeSync&&now-lastTabWakeSync<TAB_WAKE_DEBOUNCE_MS){pendingTabWake=false;wake=false;}
        if(!(wake||pendingSync&&lastOwns&&!lastSaturated))return false;
        if(!wake&&lastSyncReq>0&&now>=lastSyncReq&&now-lastSyncReq<SYNC_REQ_DEBOUNCE_MS)return false;
        return true;
    }

    synchronized void syncWritten(long now){
        boolean wake=pendingTabWake;
        lastSyncReq=now;syncRequests++;syncRequestedAt=now;
        if(wake){lastTabWakeSync=now;pendingTabWake=false;tabWakeSyncs++;}
        if(lastOwns&&!lastSaturated)pendingSync=false;
    }

    // ---- bookkeeping ----

    /** true while time alone can change the outcome: the caller must keep ticking. */
    synchronized boolean busy(){
        return phase!=PHASE_IDLE||consecutive>0||currentCooldown!=RECOVERY_COOLDOWN_MS||saturatedSince!=0||disconnectedSince!=0||!episodeHandled
            ||pendingSync||pendingTabWake||syncNeeded;
    }

    synchronized int phase(){return phase;}
    synchronized int pendingRestoreRate(){return phase==PHASE_WAIT_REENABLE?pendingRestoreRate:0;}
    synchronized boolean stockRateOff(){return lastStockRate==0;}
    synchronized int attempts(){return attempts;}
    synchronized int takeoverResyncs(){return takeoverResyncs;}
    synchronized int syncRequests(){return syncRequests;}
    synchronized int syncStuckCycles(){return syncStuckCycles;}
    synchronized int carrierEpisodes(){return carrierEpisodes;}
    synchronized boolean carrierMode(){return lastCarrier;}
    synchronized int gfxStateValue(){return gfxState;}
    synchronized int dataRateValue(){return dataRate;}
    synchronized int consecutive(){return consecutive;}
    synchronized long currentCooldown(){return currentCooldown;}
    synchronized int lastStockRate(){return lastStockRate;}

    /** Everything forgotten (services stopped). */
    synchronized void reset(){
        lastStockRate=-1;lastConfirmedRate=-1;gfxState=-1;dataRate=-1;sawGfxUnavailable=false;syncNeeded=false;
        phase=PHASE_IDLE;pendingRestoreRate=0;actionRate=0;actionIsTakeover=false;actionIsDisconnected=false;deactivateAcked=false;
        phaseStarted=0;lastReenableAttempt=0;lastDeactivateAttempt=0;saturatedSince=0;disconnectedSince=0;lastRecoveryCompleted=0;healthySince=0;lastTick=0;
        currentCooldown=RECOVERY_COOLDOWN_MS;consecutive=0;attempts=0;disconnectedRecoveryDone=false;
        lastPhoneVideo=false;seenPhoneVideoOff=false;anyChannelStartSeen=false;episodeHasChannelStart=false;episodeHandled=true;ownedSince=0;
        takeoverResyncs=0;takeoverEvidenced=0;takeoverSkipped=0;
        pendingSync=false;pendingTabWake=false;lastSyncReq=0;lastTabWakeSync=0;syncRequestedAt=0;syncRequests=0;tabWakeSyncs=0;syncStuckCycles=0;
        lastSaturated=false;lastOwns=false;lastDisconnected=false;lastCarrier=false;lastConnected=false;carrierEpisodes=0;
    }

    /** The state file text (counts and fixed words only). */
    synchronized String describe(long now){
        StringBuffer text=new StringBuffer(400);
        text.append("# mst2-eu cluster stream recovery t=").append(now).append('\n');
        text.append("phase=").append(phase).append('\n');
        text.append("saturated=").append(lastSaturated?1:0).append('\n');
        text.append("owned=").append(lastOwns?1:0).append('\n');
        text.append("disconnected=").append(lastDisconnected?1:0).append('\n');
        text.append("stock_rate=").append(lastStockRate).append('\n');
        text.append("confirmed_rate=").append(lastConfirmedRate).append('\n');
        text.append("restore_rate=").append(pendingRestoreRate).append('\n');
        text.append("gfx_state=").append(gfxState).append('\n');
        text.append("data_rate=").append(dataRate).append('\n');
        text.append("cycles=").append(attempts).append('\n');
        text.append("consecutive=").append(consecutive).append('\n');
        text.append("cooldown_ms=").append(currentCooldown).append('\n');
        text.append("takeover_resyncs=").append(takeoverResyncs).append('\n');
        text.append("takeover_evidenced=").append(takeoverEvidenced).append('\n');
        text.append("takeover_skipped=").append(takeoverSkipped).append('\n');
        text.append("sync_requests=").append(syncRequests).append('\n');
        text.append("tab_wake_syncs=").append(tabWakeSyncs).append('\n');
        text.append("sync_stuck_cycles=").append(syncStuckCycles).append('\n');
        text.append("carrier_mode=").append(lastCarrier?1:0).append('\n');
        text.append("carrier_episodes=").append(carrierEpisodes).append('\n');
        text.append("connected=").append(lastConnected?1:0).append('\n');
        return text.toString();
    }
}
