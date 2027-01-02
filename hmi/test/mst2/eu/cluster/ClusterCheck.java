package mst2.eu.cluster;

/* Model tests of the cluster ownership rules and the stream recovery time machine (no firmware classes). */
public final class ClusterCheck {
    /** the real clock is never 0, which the machine uses as "not set" */
    private static final long B=1000000;
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}

    private static void rules(){
        ok(ClusterRules.navigationOperationState(true,7)==1&&ClusterRules.navigationOperationState(false,7)==7,"nav operation state");
        ok(ClusterRules.navigationStatus(true,5)==0&&ClusterRules.navigationStatus(false,5)==5,"nav status");
        ok(!ClusterRules.ownsCluster(false,false,0,1000),"no video, no ownership");
        ok(ClusterRules.ownsCluster(true,false,0,1000),"video owns");
        ok(ClusterRules.ownsCluster(true,true,1000,1499),"saturated for less than 500 ms keeps ownership");
        ok(!ClusterRules.ownsCluster(true,true,1000,1500),"saturated for 500 ms releases ownership");
        ok(ClusterRules.ownsCluster(true,true,5000,1000),"clock going back keeps ownership");

        ClusterRules.EarlyMask mask=new ClusterRules.EarlyMask();
        // stock guidance off: always off, nothing armed
        ok(!ClusterRules.carPlayGuidance(mask,false,false,true,100,true),"stock off reads off");
        // stock guidance on, early phase: held back for 8 s, then shows through
        ok(!ClusterRules.carPlayGuidance(mask,true,false,true,1000,true),"early phase starts held back");
        ok(!ClusterRules.carPlayGuidance(mask,true,false,true,8999,true),"still held back before 8 s");
        ok(ClusterRules.carPlayGuidance(mask,true,false,true,9000,true),"shows through after 8 s");
        ok(ClusterRules.carPlayGuidance(mask,true,false,true,60000,true),"keeps showing through");
        // the phone owns the cluster: off at any time, mask rearms afterwards
        ok(!ClusterRules.carPlayGuidance(mask,true,true,true,61000,true),"phone owns: off");
        ok(!ClusterRules.carPlayGuidance(mask,true,false,true,62000,true),"mask rearmed after ownership");
        ok(ClusterRules.carPlayGuidance(mask,true,false,true,70000,true),"and runs out again");
        // not ready (feature off, CarPlay not active): the stock value, never held back
        mask=new ClusterRules.EarlyMask();
        ok(ClusterRules.carPlayGuidance(mask,true,false,false,1000,true),"not ready reads the stock value");
        // guidance goes off and on again: new window
        ok(!ClusterRules.carPlayGuidance(mask,false,false,true,2000,true),"guidance off");
        ok(!ClusterRules.carPlayGuidance(mask,true,false,true,3000,true),"new window after guidance off/on");
        // a look (arm=false) does not start a window but reports what a read would
        mask=new ClusterRules.EarlyMask();
        ok(!ClusterRules.carPlayGuidance(mask,true,false,true,1000,false),"look: would be held back");
        ok(ClusterRules.carPlayGuidance(mask,true,false,false,1000,false),"look without early readiness");
        ok(!ClusterRules.carPlayGuidance(mask,true,false,true,50000,true),"the look armed nothing: the first real read starts the window");
        // clock going back: window treated as over
        mask=new ClusterRules.EarlyMask();
        ClusterRules.carPlayGuidance(mask,true,false,true,10000,true);
        ok(ClusterRules.carPlayGuidance(mask,true,false,true,5000,true),"clock going back ends the window");
    }

    private static StreamRecoveryLogic ready(int rate){
        StreamRecoveryLogic l=new StreamRecoveryLogic();
        l.gfxState(1);l.stockRate(rate);
        return l;
    }

    private static void recovery(){
        // --- saturation cycle ---
        StreamRecoveryLogic l=ready(10);
        long t=0;
        ok(l.tick(B+t,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"saturation starts the debounce");
        ok(l.tick(B+t+1999,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"not before 2000 ms");
        ok(l.tick(B+t+2000,true,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE&&l.actionRate()==10,"deactivate after 2000 ms");
        l.deactivateSent(true,B+2000);
        ok(l.phase()==StreamRecoveryLogic.PHASE_WAIT_REENABLE&&l.pendingRestoreRate()==10&&l.consecutive()==1,"waiting to re-enable");
        ok(l.currentCooldown()==30000,"cooldown doubled");
        ok(l.tick(B+2749,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"re-enable not before 750 ms");
        ok(l.tick(B+2750,true,true,false,true)==StreamRecoveryLogic.ACT_REENABLE&&l.actionRate()==10,"re-enable after 750 ms");
        ok(l.tick(B+3000,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"retry only after 500 ms");
        ok(l.tick(B+3250,true,true,false,true)==StreamRecoveryLogic.ACT_REENABLE,"retry after 500 ms when the send failed");
        l.reenableSent(true,B+3250);
        ok(l.phase()==StreamRecoveryLogic.PHASE_IDLE,"cycle finished");
        // cooldown: still saturated, no second cycle inside 30 s after completion
        t=3250;
        for(long at=t;at<t+30000;at+=250)ok(l.tick(B+at,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"cooldown blocks the next cycle at "+at);
        int second=StreamRecoveryLogic.ACT_NONE;long at=t+30000;
        for(;at<t+34000&&second==StreamRecoveryLogic.ACT_NONE;at+=250)second=l.tick(B+at,true,true,false,true);
        ok(second==StreamRecoveryLogic.ACT_DEACTIVATE,"second cycle after the cooldown");
        l.deactivateSent(true,B+at);
        ok(l.currentCooldown()==60000&&l.consecutive()==2,"cooldown doubled again");
        long done=at+800;l.tick(B+done,true,true,false,true);l.reenableSent(true,B+done);
        // third cycle, then the limit
        int third=StreamRecoveryLogic.ACT_NONE;long at3=done;
        for(;at3<done+70000&&third==StreamRecoveryLogic.ACT_NONE;at3+=250)third=l.tick(B+at3,true,true,false,true);
        ok(third==StreamRecoveryLogic.ACT_DEACTIVATE,"third cycle");
        l.deactivateSent(true,B+at3);long done3=at3+800;l.tick(B+done3,true,true,false,true);l.reenableSent(true,B+done3);
        ok(l.consecutive()==3&&l.currentCooldown()==60000,"cooldown capped at 60000");
        int fourth=StreamRecoveryLogic.ACT_NONE;
        for(long a4=done3;a4<done3+200000;a4+=250)fourth|=l.tick(B+a4,true,true,false,true);
        ok(fourth==StreamRecoveryLogic.ACT_NONE,"no more than 3 cycles in a row");
        // healthy again for 15 s: the counters reset
        long h=done3+200000;
        for(long a5=h;a5<=h+15250;a5+=250)l.tick(B+a5,false,true,false,true);
        ok(l.consecutive()==0&&l.currentCooldown()==15000,"healthy for 15 s resets the limit");

        // --- acknowledgement shortens the wait ---
        l=ready(10);
        l.tick(B+0,true,true,false,true);l.tick(B+2000,true,true,false,true);l.deactivateSent(true,B+2000);
        l.confirmedRate(0);
        ok(l.tick(B+2249,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"acknowledged: not before 250 ms");
        ok(l.tick(B+2250,true,true,false,true)==StreamRecoveryLogic.ACT_REENABLE,"acknowledged: re-enable after 250 ms");

        // --- sink not available: wait, then the safety net re-enables ---
        l=ready(10);
        l.tick(B+0,true,true,false,true);l.tick(B+2000,true,true,false,true);l.deactivateSent(true,B+2000);
        l.gfxState(0);
        ok(l.tick(B+3000,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"sink unavailable: wait");
        ok(l.tick(B+6999,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"still waiting before the safety net");
        ok(l.tick(B+7000,true,true,false,true)==StreamRecoveryLogic.ACT_REENABLE,"safety net re-enables after 5000 ms");
        l=ready(10);
        l.tick(B+0,true,true,false,true);l.tick(B+2000,true,true,false,true);l.deactivateSent(true,B+2000);
        l.gfxState(0);l.gfxState(1);
        ok(l.tick(B+2750,true,true,false,true)==StreamRecoveryLogic.ACT_REENABLE,"sink back: re-enable");

        // --- the stock code turns the cluster on or off meanwhile ---
        l=ready(10);
        l.tick(B+0,true,true,false,true);l.tick(B+2000,true,true,false,true);l.deactivateSent(true,B+2000);
        l.stockRate(5);
        ok(l.phase()==StreamRecoveryLogic.PHASE_IDLE,"stock sets a rate: cycle is over");
        l=ready(10);
        l.tick(B+0,true,true,false,true);l.tick(B+2000,true,true,false,true);l.deactivateSent(true,B+2000);
        l.stockRate(0);
        ok(l.phase()==StreamRecoveryLogic.PHASE_IDLE&&l.tick(B+5000,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"stock turns the cluster off: no re-enable");

        // --- a failed deactivation changes nothing ---
        l=ready(10);
        l.tick(B+0,true,true,false,true);
        ok(l.tick(B+2000,true,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE,"due");
        l.deactivateSent(false,B+2000);
        ok(l.phase()==StreamRecoveryLogic.PHASE_IDLE&&l.consecutive()==0,"failed send: nothing counted");
        ok(l.tick(B+2250,true,true,false,true)==StreamRecoveryLogic.ACT_NONE,"retry window 500 ms");
        ok(l.tick(B+2500,true,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE,"retry after 500 ms");

        // --- no known rate: no cycle ---
        l=new StreamRecoveryLogic();
        l.tick(B+0,true,true,false,true);
        ok(l.tick(B+2000,true,true,false,true)==StreamRecoveryLogic.ACT_NONE&&l.restoreRate()==0,"unknown rate: no cycle");
        l.dataRate(StreamRecoveryLogic.DATARATE_FULL);ok(l.restoreRate()==10,"full data rate falls back to 10");
        l=new StreamRecoveryLogic();l.dataRate(StreamRecoveryLogic.DATARATE_REDUCED);ok(l.restoreRate()==1,"reduced data rate falls back to 1");
        l=new StreamRecoveryLogic();l.dataRate(StreamRecoveryLogic.DATARATE_OFF);ok(l.restoreRate()==0,"data rate off: nothing to restore");
        l=new StreamRecoveryLogic();l.gfxState(1);ok(l.restoreRate()==10,"sink available only: 10");
        l=ready(0);ok(l.restoreRate()==0,"stock rate 0: nothing to restore");
        l=ready(7);l.gfxState(0);ok(l.restoreRate()==0,"sink unavailable: nothing to restore");

        // --- the phone video takes over a channel nobody started: resync after 250 ms ---
        l=ready(10);
        l.tick(B-500,false,false,false,false);   // the phone video was off before
        ok(l.tick(B+0,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"takeover: owned for 0 ms");
        ok(l.tick(B+249,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"takeover: not before 250 ms");
        ok(l.tick(B+250,false,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE&&l.actionIsTakeover(),"takeover: resync cycle after 250 ms");
        l.deactivateSent(true,B+250);
        ok(l.consecutive()==0&&l.currentCooldown()==15000&&l.takeoverResyncs()==1,"takeover does not use up the saturation limit");
        ok(l.tick(B+1000,false,true,false,true)==StreamRecoveryLogic.ACT_REENABLE,"takeover: re-enable");
        l.reenableSent(true,B+1000);
        for(long a=1250;a<30000;a+=250)ok(l.tick(B+a,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"takeover: one resync per episode");
        // the phone video ends and comes again much later: a new episode, resync again
        l.tick(B+30000,false,false,false,false);
        l.tick(B+31000,false,true,false,true);
        ok(l.tick(B+31250,false,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE,"new episode: resync again");
        l.deactivateSent(true,B+31250);
        ok(l.tick(B+32000,false,true,false,true)==StreamRecoveryLogic.ACT_REENABLE,"second takeover cycle: re-enable");
        l.reenableSent(true,B+32000);
        // another episode right after the cycle: the spacing of 3000 ms since the last completed cycle holds it back
        l.tick(B+32250,false,false,false,false);
        l.tick(B+32500,false,true,false,true);
        ok(l.tick(B+32750,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"spacing: held back");
        ok(l.tick(B+34999,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"spacing: still held back");
        ok(l.tick(B+35000,false,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE,"spacing over: resync");
        // a channel start during the episode is the evidence that the cluster picked the stream up: no resync
        l=ready(10);
        l.tick(B-500,false,false,false,false);
        ok(l.tick(B+0,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"evidence: video starts");
        l.stockRate(0);l.stockRate(10);
        ok(l.tick(B+250,false,true,false,true)==StreamRecoveryLogic.ACT_NONE&&l.describe(1).indexOf("takeover_evidenced=1")>0,"evidence: counted, no resync");
        // a channel started before the first video of the bundle (never off): evidence as well
        l=ready(10);
        ok(l.tick(B+0,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"evidence from before: no action");
        ok(l.tick(B+250,false,true,false,true)==StreamRecoveryLogic.ACT_NONE&&l.describe(1).indexOf("takeover_evidenced=1")>0,"evidence from before: counted");
        // gives up after 20 s without a usable rate
        l=new StreamRecoveryLogic();
        l.tick(B-500,false,false,false,false);
        l.tick(B+0,false,true,false,true);
        ok(l.tick(B+20000,false,true,false,true)==StreamRecoveryLogic.ACT_NONE&&l.describe(1).indexOf("takeover_skipped=1")>0,"take-over gives up after 20 s");

        // --- disconnected: counters reset after 3 s ---
        l=ready(10);
        l.tick(B+0,true,true,false,true);l.tick(B+2000,true,true,false,true);l.deactivateSent(true,B+2000);l.tick(B+2750,true,true,false,true);l.reenableSent(true,B+2750);
        ok(l.consecutive()==1,"one cycle counted");
        l.tick(B+10000,false,false,true,false);
        ok(l.consecutive()==1,"disconnected: reset not yet");
        l.tick(B+12999,false,false,true,false);
        ok(l.consecutive()==1,"disconnected for 2999 ms: reset not yet");
        l.tick(B+13000,false,false,true,false);
        ok(l.consecutive()==0&&l.currentCooldown()==15000,"disconnected for 3000 ms: reset");
        // disconnected while saturated: one flush cycle
        l=ready(10);
        l.tick(B+0,true,false,true,false);
        ok(l.tick(B+2000,true,false,true,false)==StreamRecoveryLogic.ACT_DEACTIVATE,"disconnected and saturated: one flush cycle");
        l.deactivateSent(true,B+2000);l.tick(B+2750,true,false,true,false);l.reenableSent(true,B+2750);
        int more=StreamRecoveryLogic.ACT_NONE;
        for(long a=3000;a<120000;a+=250)more|=l.tick(B+a,true,false,true,false);
        ok(more==StreamRecoveryLogic.ACT_NONE,"only one flush cycle while disconnected");

        // --- sync requests ---
        l=ready(10);
        l.tick(B+0,false,true,false,true);
        ok(!l.syncDue(B+0),"nothing requested");
        l.requestSync(true);
        ok(l.syncDue(B+100),"requested and owned: write a sync request");
        l.syncWritten(B+100);
        ok(!l.syncDue(B+150),"written: nothing pending");
        l.requestSync(true);
        ok(!l.syncDue(B+400)&&l.syncDue(B+600),"sync request debounce 500 ms");
        l.syncWritten(B+600);
        ok(l.syncRequests()==2,"two requests counted");
        // the cluster keeps asking for a sync point: counts like saturation after 2000 ms
        l=ready(10);
        l.tick(B+0,false,true,false,true);l.requestSync(true);
        ok(l.syncDue(B+100),"first request");l.syncWritten(B+100);
        ok(l.tick(B+2099,false,true,false,true)==StreamRecoveryLogic.ACT_NONE,"stuck sync: not yet");
        l.tick(B+2100,false,true,false,true);   // starts the debounce of the saturation rule
        ok(l.tick(B+4100,false,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE,"stuck sync: cycle");
        ok(l.syncStuckCycles()==1,"stuck sync cycle counted");
        l=ready(10);
        l.tick(B+0,false,true,false,true);l.requestSync(true);l.syncWritten(B+100);l.requestSync(false);
        for(long a=250;a<20000;a+=250)ok(l.tick(B+a,false,true,false,true)!=StreamRecoveryLogic.ACT_DEACTIVATE,"satisfied sync never cycles");
        // a sync need while saturated or disconnected is not written
        l=ready(10);
        l.tick(B+0,true,true,false,true);l.requestSync(true);
        ok(!l.syncDue(B+100),"saturated: no sync request");
        l=ready(10);
        l.tick(B+0,false,false,true,false);l.requestSync(true);
        ok(!l.syncDue(B+100),"disconnected: no sync request");
        // channel start wakes the encoder (tab wake) when something is owned
        l=ready(0);
        l.tick(B+0,false,true,false,true);
        l.stockRate(10);
        ok(l.syncDue(B+100),"cluster channel start asks for a sync point");
        l.syncWritten(B+100);
        l.stockRate(0);l.stockRate(10);
        ok(!l.syncDue(B+300),"tab wake debounce 500 ms");

        // --- bookkeeping ---
        l=ready(10);
        ok(!l.busy(),"idle: not busy");
        l.tick(B+0,true,true,false,true);
        ok(l.busy(),"saturated: busy (time matters)");
        l.reset();
        ok(l.restoreRate()==0&&!l.busy()&&l.phase()==StreamRecoveryLogic.PHASE_IDLE,"reset forgets everything");
        ok(l.describe(5).startsWith("# mst2-eu cluster stream recovery t=5\nphase=0\n"),"state text head");
    }

    // ---- beta.25 ----

    private static void carrierRecovery(){
        // carrier mode: a saturated output never cycles the display
        StreamRecoveryLogic l=ready(10);
        ok(l.tick(B+0,true,true,false,true,true,false)==StreamRecoveryLogic.ACT_NONE,"carrier: saturation starts no debounce");
        for(long a=250;a<30000;a+=250)ok(l.tick(B+a,true,true,false,true,true,false)==StreamRecoveryLogic.ACT_NONE,"carrier: saturated output is ignored at "+a);
        ok(l.carrierMode()&&l.describe(1).indexOf("carrier_mode=1")>0,"carrier mode reported");
        // carrier mode: the phone video take-over is counted, never cycled
        l=ready(10);
        l.tick(B-500,false,false,false,false,true,false);
        ok(l.tick(B+0,false,true,false,true,true,false)==StreamRecoveryLogic.ACT_NONE,"carrier take-over: owned for 0 ms");
        for(long a=250;a<30000;a+=250)ok(l.tick(B+a,false,true,false,true,true,false)==StreamRecoveryLogic.ACT_NONE,"carrier take-over: no cycle at "+a);
        ok(l.carrierEpisodes()==1&&l.takeoverResyncs()==0,"carrier take-over: one episode counted, no resync");
        ok(l.describe(1).indexOf("carrier_episodes=1")>0&&l.describe(1).indexOf("takeover_skipped=0")>0,"carrier take-over: state text");
        // a second phone video episode in carrier mode is counted as well
        l.tick(B+30000,false,false,false,false,true,false);
        l.tick(B+31000,false,true,false,true,true,false);
        ok(l.tick(B+31250,false,true,false,true,true,false)==StreamRecoveryLogic.ACT_NONE&&l.carrierEpisodes()==2,"carrier: new episode counted");
        // the stuck-sync rule is off in carrier mode as well
        l=ready(10);
        l.tick(B+0,false,true,false,true,true,false);l.requestSync(true);l.syncWritten(B+100);
        for(long a=250;a<20000;a+=250)ok(l.tick(B+a,false,true,false,true,true,false)==StreamRecoveryLogic.ACT_NONE,"carrier: stuck sync does not cycle at "+a);
        ok(l.syncStuckCycles()==0,"carrier: no stuck-sync cycle");
        // leaving carrier mode: the normal rules apply again, a saturated output cycles after 2000 ms
        l=ready(10);
        l.tick(B+0,true,true,false,true,true,false);l.tick(B+2000,true,true,false,true,true,false);
        ok(l.tick(B+2250,true,true,false,true,false,false)==StreamRecoveryLogic.ACT_NONE,"left carrier: debounce starts now");
        ok(l.tick(B+4250,true,true,false,true,false,false)==StreamRecoveryLogic.ACT_DEACTIVATE,"left carrier: cycle after 2000 ms");
        // the old five argument tick is the one without carrier mode
        l=ready(10);
        l.tick(B+0,true,true,false,true);
        ok(l.tick(B+2000,true,true,false,true)==StreamRecoveryLogic.ACT_DEACTIVATE&&!l.carrierMode(),"five argument tick: no carrier");

        // connected CarPlay: a channel start wakes the encoder before the phone video owns the cluster
        l=ready(0);
        l.tick(B+0,false,false,false,false,false,true);
        l.stockRate(10);
        ok(l.syncDue(B+100),"connected: cluster channel start asks for a sync point without ownership");
        l=ready(0);
        l.tick(B+0,false,false,false,false,false,false);
        l.stockRate(10);
        ok(!l.syncDue(B+100),"not connected and not owned: no sync point");
        l=ready(0);
        l.tick(B+0,false,false,true,false,false,true);   // disconnected wins
        l.stockRate(10);
        ok(!l.syncDue(B+100),"disconnected: no sync point");
        ok(l.describe(1).indexOf("connected=1")>0,"connected reported");
        l.reset();
        ok(!l.carrierMode()&&l.carrierEpisodes()==0,"reset forgets carrier mode");
    }

    private static void earlyWindow(){
        ClusterRules.EarlyWindow w=new ClusterRules.EarlyWindow();
        // CarPlay connects: the window opens for 8 s
        ok(!w.inWindow(true,false,false,false,false,false,1000),"nothing yet");
        ok(w.inWindow(true,false,true,false,false,false,2000),"connected: window opens");
        ok(w.inWindow(true,false,true,false,false,false,9999),"still open before 8 s");
        ok(!w.inWindow(true,false,true,false,false,false,10000),"closed after 8 s");
        ok(!w.inWindow(true,false,true,false,false,false,20000),"no new window without a new edge");
        // the video starts while connected: a new edge, a new window
        ok(w.inWindow(true,false,true,true,false,false,21000),"video edge opens a window");
        // the phone owns the cluster: no window (the mask is on anyway), and the edges are remembered
        ok(!w.inWindow(true,false,true,true,false,true,22000),"owns: no window");
        ok(!w.inWindow(true,false,true,true,false,false,23000),"owning ended, same evidence: no new window");
        // no evidence at all: reset, the next edge opens again
        ok(!w.inWindow(true,false,false,false,false,false,24000),"no evidence: closed");
        ok(w.inWindow(true,false,false,false,true,false,25000),"factory guidance edge opens a window");
        ok(!w.inWindow(true,false,false,false,true,false,33000),"and runs out");
        // released by saturation: closed
        ok(!w.inWindow(true,true,true,true,false,false,40000),"released by saturation: closed");
        // switched off by the owner
        ok(w.inWindow(true,false,true,false,false,false,50000),"window again");
        ok(!w.inWindow(false,false,true,false,false,false,50100)&&!w.armed(),"cluster switch off: closed");
        // the clock goes back: treated as over
        w.reset();
        w.inWindow(true,false,true,false,false,false,100000);
        ok(!w.inWindow(true,false,true,false,false,false,5000),"clock going back ends the window");
        // the mask
        ok(ClusterRules.navigationMask(true,false,false),"owns: masked");
        ok(ClusterRules.navigationMask(false,true,false),"window: masked");
        ok(!ClusterRules.navigationMask(false,true,true),"window but disconnected: not masked");
        ok(ClusterRules.navigationMask(true,false,true),"owns wins even when disconnected");
        ok(!ClusterRules.navigationMask(false,false,false),"nothing: not masked");
        // the switch file
        ok(ClusterRules.clusterOff("off")&&ClusterRules.clusterOff("OFF\n")&&ClusterRules.clusterOff("  Off x")&&ClusterRules.clusterOff("off\n1"),"carplay.cluster off");
        ok(!ClusterRules.clusterOff("on")&&!ClusterRules.clusterOff("of")&&!ClusterRules.clusterOff("")&&!ClusterRules.clusterOff(null)&&!ClusterRules.clusterOff("0ff"),"carplay.cluster not off");
    }

    private static void mapSwitch(){
        MapSwitchRules r=new MapSwitchRules();
        long t=B;
        // nothing live: never
        r.state(MapSwitchRules.IN_DISPLAY);
        ok(!r.mayTry(true,100,10,true,t),"no phone video: no try");
        // the phone video starts: the first try comes at once
        r.ownership(true);
        ok(r.gate(10,true,t)==0&&r.mayTry(true,100,10,true,t),"first try at once");
        ok(r.gate(10,true,t+1000)==8&&!r.mayTry(true,100,10,true,t+1000),"retry wait 2000 ms");
        ok(r.mayTry(true,100,10,true,t+2000),"retry after 2000 ms");
        // the single conditions
        ok(!r.mayTry(false,100,10,true,t+9000),"flag not set");
        ok(!r.mayTry(true,99,10,true,t+9000),"navigation not fully operable");
        ok(!r.mayTry(true,100,0,true,t+9000)&&r.gate(0,true,t+9000)==6,"cluster map service not ready");
        ok(!r.mayTry(true,100,10,false,t+9000)&&r.gate(10,false,t+9000)==7,"switch not available in the cluster");
        // the map is in the cluster: no try
        r.state(MapSwitchRules.IN_CLUSTER);
        ok(r.inCluster()&&r.gate(10,true,t+9000)==5&&!r.mayTry(true,100,10,true,t+9000),"map in the cluster: no try");
        // the driver takes it back: suppressed
        r.state(MapSwitchRules.BACK_REQUEST);r.state(MapSwitchRules.BACK_SHOW_MAP);
        ok(r.state(MapSwitchRules.IN_DISPLAY)&&r.suppressed()&&r.overrides()==1,"back to the display: suppressed");
        ok(r.gate(10,true,t+20000)==4&&!r.mayTry(true,100,10,true,t+20000),"suppressed: no try");
        r.state(MapSwitchRules.IN_DISPLAY);
        ok(r.suppressed()&&r.overrides()==1,"the same state again changes nothing");
        // the driver puts the map into the cluster himself: the suppression ends
        r.state(MapSwitchRules.IN_CLUSTER);
        ok(!r.suppressed(),"map in the cluster again: suppression ends");
        // new ownership: a fresh start, even after a suppression
        r.state(MapSwitchRules.BACK_REQUEST);r.state(MapSwitchRules.IN_DISPLAY);
        ok(r.suppressed()&&r.overrides()==2,"suppressed again");
        r.ownership(false);
        ok(!r.suppressed(),"phone video ended: suppression forgotten");
        r.ownership(true);
        ok(r.mayTry(true,100,10,true,t+30000),"new ownership: try at once");
        // state 1 without having seen the cluster is no override
        r=new MapSwitchRules();
        r.ownership(true);
        r.state(MapSwitchRules.IN_DISPLAY);
        ok(!r.suppressed()&&r.overrides()==0,"display state without a cluster state before: no override");
        // the map is already in the cluster when the video starts, then goes back: override
        r=new MapSwitchRules();
        r.state(MapSwitchRules.IN_CLUSTER);
        r.ownership(true);
        r.state(MapSwitchRules.IN_DISPLAY);
        ok(r.suppressed(),"in the cluster at the start of the video, then back: override");
        // going to the cluster (5) is not an override
        r=new MapSwitchRules();
        r.ownership(true);r.state(MapSwitchRules.IN_DISPLAY);r.state(MapSwitchRules.TO_CLUSTER);
        ok(!r.suppressed()&&r.gate(10,true,t)==5,"switching to the cluster: nothing suppressed, no new try");
        ok(!r.state(-1),"an unknown state is ignored");
    }

    private static void videoLease(){
        VideoLease v=new VideoLease();
        long t=B;
        v.sample(2,1,1000,false,false,t);
        ok(v.active()&&v.sequence()==2,"first picture: live");
        v.sample(2,1,1000,false,false,t+2500);
        ok(v.active(),"2500 ms without a new picture: still live");
        v.sample(2,1,1000,false,false,t+2501);
        ok(!v.active(),"after 2500 ms without a new picture: released");
        v.sample(4,1,1000,false,false,t+3000);
        ok(v.active(),"a new picture is live again");
        // a stop marker
        v.sample(6,8,0,false,false,t+3100);
        ok(!v.active(),"stop marker: not live");
        v.sample(8,1,0,false,false,t+3200);
        ok(!v.active(),"no length: not live");
        ok(VideoLease.STALE_MS==2500&&VideoLease.CARRIER_HOLD_MAX_MS==120000&&VideoLease.DISCONNECTED_STALE_MS==1500,"lease limits");

        // carrier alive: a still picture holds the lease up to the upper limit of 120000 ms (the old limit of 8000 ms is gone)
        int extended=Stage.get(Stage.VIDEO_LEASE_EXTENDED),stale=Stage.get(Stage.VIDEO_STALE_RESETS);
        v=new VideoLease();
        v.sample(2,1,1000,true,false,t);
        v.expire(true,false,t+7999);
        ok(v.active(),"carrier alive: still live after 7999 ms");
        v.expire(true,false,t+8001);
        ok(v.active(),"carrier alive: still live after 8001 ms (the old limit is gone)");
        v.expire(true,false,t+60000);
        ok(v.active(),"carrier alive: a still picture is live after 60000 ms");
        v.expire(true,false,t+120000);
        ok(v.active(),"carrier alive: live at 120000 ms");
        ok(Stage.get(Stage.VIDEO_LEASE_EXTENDED)==extended+1,"the extension is counted once per lease");
        v.expire(true,false,t+120001);
        ok(!v.active()&&Stage.get(Stage.VIDEO_STALE_RESETS)==stale+1,"carrier alive: released after 120000 ms without any sign of life");
        // the same through the real call (every 250 ms the same slot header again, no new picture)
        v=new VideoLease();
        v.sample(2,1,1000,true,false,t);
        for(long at=250;at<=120000;at+=250)v.sample(2,1,1000,true,false,t+at);
        ok(v.active(),"carrier alive: the same header again and again keeps the lease for 120000 ms");
        v.sample(2,1,1000,true,false,t+120250);
        ok(!v.active(),"carrier alive: and ends it after that");
        // a released lease does not come back without a new picture, but a new picture brings it back
        v.sample(2,1,1000,true,false,t+120500);
        ok(!v.active(),"released: the old picture does not revive it");
        v.sample(4,1,1000,true,false,t+120750);
        ok(v.active(),"released: a new picture revives it");
        // carrier alive, then gone: the normal limit applies at once
        v=new VideoLease();
        v.sample(2,1,1000,true,false,t);
        v.expire(true,false,t+5000);
        ok(v.active(),"carrier alive: live after 5000 ms");
        v.expire(false,false,t+5001);
        ok(!v.active(),"carrier no longer alive: the normal limit applies at once");

        // disconnected, no carrier: shorter
        stale=Stage.get(Stage.VIDEO_STALE_RESETS);
        int released=Stage.get(Stage.VIDEO_RELEASED_DISCONNECTED);
        v=new VideoLease();
        v.sample(2,1,1000,false,true,t);
        v.expire(false,true,t+1500);
        ok(v.active(),"disconnected: live after 1500 ms");
        v.expire(false,true,t+1501);
        ok(!v.active(),"disconnected: released after 1500 ms without a picture");
        ok(Stage.get(Stage.VIDEO_RELEASED_DISCONNECTED)==released+1&&Stage.get(Stage.VIDEO_STALE_RESETS)==stale+1,"disconnected: counted as released by the verdict");
        // disconnected, but pictures keep coming: never released
        v=new VideoLease();
        for(int i=0;i<20;i++)v.sample(2+2*i,1,1000,false,true,t+i*250L);
        ok(v.active(),"a wrong 'disconnected' cannot stop a lease while pictures arrive");
        // a new picture always wins: after a long standstill, and against 'disconnected' without a carrier
        v=new VideoLease();
        v.sample(2,1,1000,true,false,t);
        v.expire(true,false,t+119000);
        ok(v.active(),"carrier alive: live after 119000 ms");
        v.sample(4,1,1000,true,false,t+119500);
        v.expire(true,false,t+119500+120000);
        ok(v.active(),"a new picture sets the count back: live another 120000 ms");
        v.expire(true,false,t+119500+120001);
        ok(!v.active(),"and ends after that");
        v=new VideoLease();
        v.sample(2,1,1000,false,true,t);
        v.expire(false,true,t+1501);
        v.sample(4,1,1000,false,true,t+1600);
        ok(v.active(),"disconnected, released: a new picture is live at once");
        // a stop marker ends the lease whatever the carrier says
        v=new VideoLease();
        v.sample(2,1,1000,true,false,t);
        v.sample(4,8,0,true,false,t+100);
        ok(!v.active(),"a stop marker ends the lease although the carrier is alive");
        v.sample(4,1,1000,true,false,t+200);
        ok(!v.active(),"the stop marker stays until a new picture comes");

        // carrier alive wins over 'disconnected' (the native session is the stronger evidence): no shortening to 1500 ms
        stale=Stage.get(Stage.VIDEO_STALE_RESETS);
        released=Stage.get(Stage.VIDEO_RELEASED_DISCONNECTED);
        extended=Stage.get(Stage.VIDEO_LEASE_EXTENDED);
        v=new VideoLease();
        v.sample(2,1,1000,true,true,t);
        v.expire(true,true,t+1501);
        ok(v.active()&&Stage.get(Stage.VIDEO_LEASE_EXTENDED)==extended,"carrier alive and disconnected: not shortened after 1501 ms, not yet extended");
        v.expire(true,true,t+2501);
        ok(v.active()&&Stage.get(Stage.VIDEO_LEASE_EXTENDED)==extended+1,"carrier alive and disconnected: past the normal limit, the extension is counted");
        v.expire(true,true,t+1600);
        ok(v.active(),"carrier alive and disconnected: live after 1600 ms");
        v.expire(true,true,t+8001);
        ok(v.active(),"carrier alive and disconnected: live after 8001 ms");
        v.expire(true,true,t+119999);
        ok(v.active(),"carrier alive and disconnected: live after 119999 ms");
        v.expire(true,true,t+120001);
        ok(!v.active(),"carrier alive and disconnected: the upper limit still applies");
        ok(Stage.get(Stage.VIDEO_RELEASED_DISCONNECTED)==released&&Stage.get(Stage.VIDEO_STALE_RESETS)==stale+1,"released by the upper limit, not counted as released by the verdict");
        // the same through the real call
        v=new VideoLease();
        v.sample(2,1,1000,true,true,t);
        for(long at=250;at<=60000;at+=250)v.sample(2,1,1000,true,true,t+at);
        ok(v.active(),"carrier alive and disconnected: the same header again and again keeps the lease");
        // the carrier session ends while CarPlay says disconnected (phone pulled out): released at once by the disconnected limit
        v=new VideoLease();
        v.sample(2,1,1000,true,true,t);
        v.expire(true,true,t+10000);
        ok(v.active(),"carrier alive and disconnected: live after 10000 ms");
        v.expire(false,true,t+10001);
        ok(!v.active(),"the carrier session is over and CarPlay says disconnected: released at once");
        // no carrier and disconnected: 1500 ms, as before
        v=new VideoLease();
        v.sample(2,1,1000,false,true,t);
        v.expire(false,true,t+1501);
        ok(!v.active(),"no carrier and disconnected: 1500 ms");

        // keepalive counter in the upper 16 bits
        v=new VideoLease();
        v.sample(2,1|(5<<16),1000,false,false,t);
        v.sample(2,1|(6<<16),1000,false,false,t+2000);
        v.sample(2,1|(7<<16),1000,false,false,t+4000);
        ok(v.active(),"a running keepalive counter holds the lease");
        v.sample(2,1|(7<<16),1000,false,false,t+6501);
        ok(!v.active(),"a standing keepalive counter does not");
        v=new VideoLease();
        v.sample(2,1,1000,false,false,t);
        v.sample(2,1|(9<<16),1000,false,false,t+2400);
        v.sample(2,1|(10<<16),1000,false,false,t+4800);
        ok(v.active(),"the first counter value seen after a picture counts as a change");
        // keepalive bits set the count back, also against the upper limit of the carrier hold
        int bits=Stage.get(Stage.VIDEO_KEEPALIVE_BITS);
        v=new VideoLease();
        v.sample(2,1|(5<<16),1000,true,false,t);
        v.sample(2,1|(6<<16),1000,true,false,t+100000);
        ok(Stage.get(Stage.VIDEO_KEEPALIVE_BITS)==bits+1,"the keepalive change is counted");
        v.expire(true,false,t+100000+119999);
        ok(v.active(),"carrier alive: a keepalive change sets the count back (live 119999 ms later)");
        v.expire(true,false,t+100000+120001);
        ok(!v.active(),"carrier alive: and the new count runs out after 120000 ms");
        v=new VideoLease();
        v.sample(2,1|(5<<16),1000,true,true,t);
        v.sample(2,1|(6<<16),1000,true,true,t+110000);
        v.sample(2,1|(7<<16),1000,true,true,t+220000);
        ok(v.active(),"carrier alive and disconnected: keepalive changes keep the lease beyond 120000 ms");
        v.sample(2,1|(7<<16),1000,true,true,t+220000+120001);
        ok(!v.active(),"carrier alive and disconnected: a standing counter does not");
        // a counter without the active bit counts for nothing
        v=new VideoLease();
        v.sample(2,1|(5<<16),1000,true,false,t);
        v.sample(2,(6<<16),1000,true,false,t+110000);
        v.expire(true,false,t+120001);
        ok(!v.active(),"a counter change without the active bit is no sign of life");

        // the clock goes back: counts as just now
        v=new VideoLease();
        v.sample(2,1,1000,false,false,t);
        v.expire(false,false,t-5000);
        ok(v.active(),"clock going back: not released");
        v.reset();
        ok(!v.active()&&v.sequence()==0,"reset");
    }

    // ---- instructions file (the native part writes "native" or "carplay"; the HMI reads it every 2 s) ----

    private static void writeFile(java.io.File file,String text)throws Exception{
        java.io.FileOutputStream out=new java.io.FileOutputStream(file);
        try{out.write(text.getBytes("US-ASCII"));}finally{out.close();}
    }

    private static void instructions()throws Exception{
        ok("/dev/shmem/mst2-eu-instructions".equals(InstructionsFile.FILE)&&InstructionsFile.MAX_BYTES==16&&InstructionsFile.POLL_MS==2000,"instructions file constants");
        // the verdict: only a text that begins with "carplay" holds the guidance back
        ok(ClusterRules.instructionsCarplay("carplay\n")&&ClusterRules.instructionsCarplay("carplay")&&ClusterRules.instructionsCarplay("carplay\nnative\n"),"carplay: begins with carplay");
        ok(!ClusterRules.instructionsCarplay("native\n")&&!ClusterRules.instructionsCarplay("native"),"native: publish as before");
        ok(!ClusterRules.instructionsCarplay(null)&&!ClusterRules.instructionsCarplay("")&&!ClusterRules.instructionsCarplay("\n"),"missing or empty: publish as before");
        ok(!ClusterRules.instructionsCarplay("Carplay\n")&&!ClusterRules.instructionsCarplay(" carplay\n")&&!ClusterRules.instructionsCarplay("carpla")&&!ClusterRules.instructionsCarplay("xcarplay")
            &&!ClusterRules.instructionsCarplay("nativecarplay")&&!ClusterRules.instructionsCarplay("car play"),"anything else: publish as before");
        // the gate reports each change once
        ClusterRules.InstructionsGate g=new ClusterRules.InstructionsGate();
        ok(!g.carplay(),"gate starts at the default");
        ok(g.update(null)==ClusterRules.InstructionsGate.NONE&&!g.carplay(),"no file: no change");
        ok(g.update("native\n")==ClusterRules.InstructionsGate.NONE&&!g.carplay(),"native: no change from the default");
        ok(g.update("")==ClusterRules.InstructionsGate.NONE&&g.update("junk")==ClusterRules.InstructionsGate.NONE,"empty or other: no change");
        ok(g.update("carplay\n")==ClusterRules.InstructionsGate.ENTER_CARPLAY&&g.carplay(),"carplay: change reported");
        ok(g.update("carplay\n")==ClusterRules.InstructionsGate.NONE&&g.update("carplay\n")==ClusterRules.InstructionsGate.NONE&&g.carplay(),"carplay again: reported once only");
        ok(g.update("native\n")==ClusterRules.InstructionsGate.LEAVE_CARPLAY&&!g.carplay(),"native: change back reported");
        ok(g.update("native\n")==ClusterRules.InstructionsGate.NONE,"native again: once only");
        ok(g.update("carplay\n")==ClusterRules.InstructionsGate.ENTER_CARPLAY,"carplay again after native: a new change");
        ok(g.update(null)==ClusterRules.InstructionsGate.LEAVE_CARPLAY&&!g.carplay(),"the file is gone: back to the default");
        ok(g.update("carplay\n")==ClusterRules.InstructionsGate.ENTER_CARPLAY&&g.update("")==ClusterRules.InstructionsGate.LEAVE_CARPLAY,"the file is empty: back to the default");
        ok(g.update("carplay\n")==ClusterRules.InstructionsGate.ENTER_CARPLAY,"carplay once more");
        g.reset();
        ok(!g.carplay()&&g.update("carplay\n")==ClusterRules.InstructionsGate.ENTER_CARPLAY,"reset: the default again");
        // arrows without a picture of the phone: the factory flag "CarPlay guides" is off as long as they are shown, short gaps included
        ClusterRules.GuidanceShown shown=new ClusterRules.GuidanceShown();
        ok(!shown.update(false,true,B)&&shown.update(true,true,B+1000)&&shown.update(false,true,B+2000)&&shown.update(false,true,B+6999)&&!shown.update(false,true,B+7000)&&!shown.update(false,true,B+7001),"shown, a gap, gone");
        ok(shown.update(true,true,B+8000)&&!shown.update(true,false,B+8100)&&!shown.update(false,true,B+8200),"phone gone: at once");
        ok(shown.update(true,true,B+9000)&&!shown.update(false,true,B),"a clock that went back");shown.update(true,true,B);shown.reset();ok(!shown.update(false,true,B+1),"reset");
        // the poll interval: first look at once, then every 2000 ms, a clock that went back looks again
        ok(InstructionsFile.due(0,1)&&InstructionsFile.due(0,B),"the first look is due at once");
        ok(!InstructionsFile.due(B,B)&&!InstructionsFile.due(B,B+1999)&&InstructionsFile.due(B,B+2000)&&InstructionsFile.due(B,B+5000),"every 2000 ms");
        ok(InstructionsFile.due(B,B-1),"a clock that went back looks again");
        // real file I/O with temporary files
        java.io.File file=java.io.File.createTempFile("mst2-eu-instr",".txt");
        try{
            writeFile(file,"carplay\n");
            ok("carplay\n".equals(InstructionsFile.read(file.getPath())),"read: carplay");
            writeFile(file,"native\n");
            ok("native\n".equals(InstructionsFile.read(file.getPath())),"read: native");
            writeFile(file,"");
            ok("".equals(InstructionsFile.read(file.getPath())),"read: an empty file is empty text, not missing");
            writeFile(file,"carplay\nxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx");
            String longText=InstructionsFile.read(file.getPath());
            ok(longText!=null&&longText.length()==16&&longText.startsWith("carplay\nxxxxxxxx"),"read: at most 16 bytes");
            ok(ClusterRules.instructionsCarplay(longText),"a long file that begins with carplay holds the guidance back");
            writeFile(file,"nat");
            ok("nat".equals(InstructionsFile.read(file.getPath())),"read: a cut text");
            ok(InstructionsFile.read(file.getParent())==null,"read: a directory is no file");
        }finally{file.delete();}
        ok(InstructionsFile.read(file.getPath())==null,"read: a missing file is null");
        ok(InstructionsFile.read("/nonexistent-dir-mst2/mst2-eu-instructions")==null,"read: a missing directory is null");
        ok(InstructionsFile.read(null)==null,"read: no path is null");
    }

    private static String carrierText(long time,int enabled,int session,int state){
        return "# mst2-eu stage v1 carrier t="+time+"\nenabled="+enabled+"\nengaged=1\nstate="+state+"\nsession_now="+session+"\nsessions=3\n";
    }

    private static void carrierFile(){
        long[] v=CarrierState.parse(carrierText(5000,1,1,2));
        ok(v!=null&&v[CarrierState.P_TIME]==5000&&v[CarrierState.P_ENABLED]==1&&v[CarrierState.P_SESSION]==1&&v[CarrierState.P_STATE]==2,"carrier file parsed");
        ok(CarrierState.parse("")==null&&CarrierState.parse(null)==null&&CarrierState.parse("enabled=1\n")==null,"not a carrier file");
        ok(CarrierState.parse("# mst2-eu stage v1 gate t=5\nenabled=1\n")==null,"another part's file refused");
        ok(CarrierState.parse("# mst2-eu stage v1 carrier t=\n")==null&&CarrierState.parse("# mst2-eu stage v1 carrier t=x1\n")==null,"no time: refused");
        v=CarrierState.parse("# mst2-eu stage v1 carrier t=7\nenabled=1\nsession_now=1xx\n");
        ok(v!=null&&v[CarrierState.P_SESSION]==-1&&v[CarrierState.P_STATE]==-1,"a bad number counts as missing");
        v=CarrierState.parse("# mst2-eu stage v1 carrier t=7");
        ok(v!=null&&v[CarrierState.P_ENABLED]==-1,"a cut file with only the head");
        // the carrier verdict
        CarrierState.reset();
        long t=B;
        ok(!CarrierState.carrier(t)&&!CarrierState.alive(t),"nothing read: no carrier");
        CarrierState.accept(CarrierState.parse(carrierText(1000,1,0,0)),t);
        ok(CarrierState.carrier(t)&&!CarrierState.alive(t),"enabled, no session yet: carrier mode, not alive");
        CarrierState.accept(CarrierState.parse(carrierText(2000,1,1,2)),t+1000);
        ok(CarrierState.carrier(t+1000)&&CarrierState.alive(t+1000),"session in takeover: alive");
        CarrierState.accept(CarrierState.parse(carrierText(3000,1,1,3)),t+2000);
        ok(CarrierState.carrier(t+2000)&&!CarrierState.alive(t+2000),"hold phone: carrier, not alive");
        CarrierState.accept(CarrierState.parse(carrierText(4000,0,0,0)),t+3000);
        ok(!CarrierState.carrier(t+3000),"carrier switched off: own stream");
        CarrierState.accept(CarrierState.parse(carrierText(5000,0,1,2)),t+4000);
        ok(CarrierState.carrier(t+4000),"a running carrier session is carrier mode even when the switch reads off");
        // a file that stopped changing goes stale
        CarrierState.accept(CarrierState.parse(carrierText(6000,1,1,2)),t+5000);
        CarrierState.accept(CarrierState.parse(carrierText(6000,1,1,2)),t+8000);
        ok(CarrierState.alive(t+9000),"same time value: still fresh 4000 ms after the last change");
        ok(!CarrierState.carrier(t+9001)&&!CarrierState.alive(t+9001),"stale after 4000 ms without a new time value");
        CarrierState.accept(CarrierState.parse(carrierText(7000,1,1,2)),t+9500);
        ok(CarrierState.carrier(t+9500),"a new time value is fresh again");
        CarrierState.reset();
        ok(!CarrierState.carrier(t+9500),"reset");
    }

    private static void stageNames(){
        ok(Stage.NAMES.length==Stage.TRACK_RESENT+1&&Stage.END_HELD>Stage.PARADE_ERRORS&&Stage.PARADE_ERRORS>Stage.PROTECTION_TRIPPED_SEEN,"stage counter list ends at the last constant");
        ok("map_switch_available".equals(Stage.NAMES[Stage.SWITCH_AVAILABLE])&&"carrier_file_ok".equals(Stage.NAMES[Stage.CARRIER_READ_OK]),"stage names at the old/new border");
        ok("carrier_mode_now".equals(Stage.NAMES[Stage.CARRIER_MODE_NOW])&&"carrier_alive_now".equals(Stage.NAMES[Stage.CARRIER_ALIVE_NOW]),"carrier names");
        ok("video_lease_extended".equals(Stage.NAMES[Stage.VIDEO_LEASE_EXTENDED])&&"video_released_disconnected".equals(Stage.NAMES[Stage.VIDEO_RELEASED_DISCONNECTED]),"lease names");
        ok("recovery_carrier_episodes".equals(Stage.NAMES[Stage.REC_CARRIER_EPISODES])&&"recovery_sync_immediate".equals(Stage.NAMES[Stage.REC_SYNC_IMMEDIATE])&&"recovery_immediate_ticks".equals(Stage.NAMES[Stage.REC_IMMEDIATE_TICKS]),"recovery names");
        ok("nav_early_mask_now".equals(Stage.NAMES[Stage.NAV_EARLY_NOW])&&"nav_early_mask_starts".equals(Stage.NAMES[Stage.NAV_EARLY_STARTS])&&"nav_proxy_repairs".equals(Stage.NAMES[Stage.NAV_PROXY_REPAIRS])&&"cp_proxy_repairs".equals(Stage.NAMES[Stage.CP_PROXY_REPAIRS]),"gate names");
        ok("cp_connected_state".equals(Stage.NAMES[Stage.CP_CONNECTED_STATE])&&"cluster_switch_off".equals(Stage.NAMES[Stage.CLUSTER_SWITCH_OFF])&&"rgi_mtime_refreshes".equals(Stage.NAMES[Stage.RGI_MTIME_REFRESHES]),"connection names");
        ok("publish_empty_skipped".equals(Stage.NAMES[Stage.PUBLISH_EMPTY_SKIPPED])&&"publish_clears".equals(Stage.NAMES[Stage.PUBLISH_CLEARS]),"publisher names");
        ok("map_owner_mode".equals(Stage.NAMES[Stage.OWNER_MODE])&&"map_owner_hidden_now".equals(Stage.NAMES[Stage.OWNER_HIDDEN_NOW])&&"map_owner_masked".equals(Stage.NAMES[Stage.OWNER_MASKED])
            &&"map_owner_passed".equals(Stage.NAMES[Stage.OWNER_PASSED])&&"map_owner_acks".equals(Stage.NAMES[Stage.OWNER_ACKS])&&"map_owner_errors".equals(Stage.NAMES[Stage.OWNER_ERRORS])
            &&"map_owner_fallbacks".equals(Stage.NAMES[Stage.OWNER_FALLBACKS])&&"map_owner_restores".equals(Stage.NAMES[Stage.OWNER_RESTORES]),"map owner names");
        ok("map_switch_suppressed".equals(Stage.NAMES[Stage.SWITCH_SUPPRESSED])&&"map_switch_wakes".equals(Stage.NAMES[Stage.SWITCH_WAKES])
            &&"map_switch_suppress_cleared".equals(Stage.NAMES[Stage.SWITCH_SUPPRESS_CLEARED])&&"video_keepalive_bits".equals(Stage.NAMES[Stage.VIDEO_KEEPALIVE_BITS]),"switch names");
        ok(Stage.VIDEO_KEEPALIVE_BITS==81&&Stage.INSTRUCTIONS_READS==82&&Stage.INSTRUCTIONS_CARPLAY_NOW==83&&Stage.INSTRUCTIONS_CLEARS==84,"the instructions counters are appended after the old last one");
        ok("instructions_reads".equals(Stage.NAMES[Stage.INSTRUCTIONS_READS])&&"instructions_carplay_now".equals(Stage.NAMES[Stage.INSTRUCTIONS_CARPLAY_NOW])
            &&"instructions_clears".equals(Stage.NAMES[Stage.INSTRUCTIONS_CLEARS]),"instructions names");
        ok(Stage.INSTRUCTIONS_CLEARS==84&&Stage.BOOT_CONFIRM_TRIES==85&&Stage.BOOT_CONFIRM_GAVE_UP==86&&Stage.PROTECTION_TRIPPED_SEEN==87,"the boot protection counters are appended after the instructions counters");
        ok("boot_confirm_tries".equals(Stage.NAMES[Stage.BOOT_CONFIRM_TRIES])&&"boot_confirm_gave_up".equals(Stage.NAMES[Stage.BOOT_CONFIRM_GAVE_UP])
            &&"protection_tripped_seen".equals(Stage.NAMES[Stage.PROTECTION_TRIPPED_SEEN]),"boot protection names");
    }

    public static void main(String[] ignored)throws Exception{
        rules();
        recovery();
        carrierRecovery();
        earlyWindow();
        mapSwitch();
        videoLease();
        instructions();
        carrierFile();
        stageNames();
        System.out.println("CLUSTER MODEL TESTS PASSED");
    }
}
