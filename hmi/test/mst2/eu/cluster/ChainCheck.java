package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.util.Hashtable;
import java.util.TimeZone;

/**
 * Host checks of the arrow chain of the HMI reader (ArrowChain, HmiTrace) with a fake clock, fake files and a fake outside world: switches, street rule, CarPlay not
 * connected, the reasons of the withdrawals, the own error window, the number trace. All data are synthetic (test streets, test numbers).
 */
public final class ChainCheck {
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    private static void is(String expected,String actual,String message){if(!expected.equals(actual))throw new RuntimeException(message+": expected <"+expected+"> got <"+actual+">");}

    /** a state file of the relay: route set, a maneuver 150 m ahead (street and after are test names) */
    private static String live(int dist){return "active=1\nstate=1\ntype=2\nangle=90\nlht=0\nroads=-90,0\ndist="+dist+"\nstep=1000\nstreet=Teststrasse\nafter=Beispielweg\nrtt=900\ndest=12000\neta=-1\nmstate=3\njunction=-1\nlanes=0\n";}
    private static String state(int state,boolean active){return "active="+(active?1:0)+"\nstate="+state+"\n"+(active?"type=2\nangle=90\ndist=150\nstreet=Teststrasse\nrtt=900\ndest=12000\nlanes=0\n":"");}

    /** The outside world of the chain, with a log of what was asked of it. */
    private static final class Fake implements ArrowChain.Env {
        String state;
        long modified=1;
        final Hashtable files=new Hashtable();
        boolean disconnected,suppressed;
        RuntimeException failRead,failSend;
        int reads,sends,clears,turnCalls,lastTurnTo=-1;
        final StringBuffer log=new StringBuffer();
        Snapshot.Frame shown;int shownWhy;
        public String stateText()throws Exception{reads++;if(failRead!=null)throw failRead;if(state==null)throw new Exception("refused");return state;}
        public long stateModified(){return modified;}
        public String firstText(String path){return (String)files.get(path);}
        public boolean disconnected(){return disconnected;}
        public boolean suppressed(){return suppressed;}
        public void send(Snapshot s,int why){if(failSend!=null)throw failSend;sends++;log.append(s.publishable()?"S":"s").append(why).append(' ');}
        public void clear(int why){clears++;log.append('C').append(why).append(' ');}
        public void turnTo(boolean currentFirst){turnCalls++;lastTurnTo=currentFirst?1:0;}
        int fullCalls;boolean lastFull=true;
        public void fullText(boolean on){fullCalls++;lastFull=on;}
        String ways="";
        public void lines(char way){ways+=way;}
        String gates="";
        public void gate(char when,int followMetres){gates+=when+""+followMetres+" ";}
        String extra="cp=y map=n";
        public String extra(){return extra;}
        public Snapshot.Frame shown(){return shown;}
        public int shownWhy(){return shownWhy;}
        String take(){String text=log.toString().trim();log.setLength(0);return text;}
    }

    private static final class NullSink implements Snapshot.Sink {
        public void maneuverRow(int main,int direction,String sides){}
        public void distanceToNextManeuver(int distance,boolean barOn,int bar){}
        public void turnToInfo(String street,String sign){}
        public void remainingTime(long seconds){}
        public void remainingTimeUnknown(){}
        public void distanceToDestination(int meters){}
        public void laneGuidance(LaneData[] lanes,boolean on){}
        public void routeState(int value){}
    }

    private static String read(File file)throws Exception{
        byte[] bytes=new byte[(int)file.length()];FileInputStream in=new FileInputStream(file);int used=0;
        try{while(used<bytes.length){int n=in.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{in.close();}
        return new String(bytes,0,used,"US-ASCII");
    }
    private static void write(File file,String text)throws Exception{FileOutputStream out=new FileOutputStream(file);try{out.write(text.getBytes("US-ASCII"));}finally{out.close();}}
    /** the trace files of this run: removed at the end, also when a check failed */
    private static final java.util.Vector TEMP=new java.util.Vector();
    private static File fresh(){
        try{File f=File.createTempFile("mst2hmitrace","");f.delete();TEMP.add(f);return f;}
        catch(Exception e){throw new RuntimeException(e.toString());}
    }

    public static void main(String[] ignored)throws Exception{
        try{
            switchFiles();
            errorWindow();
            chainSwitch();
            chainTurnTo();
            chainDisconnect();
            chainReasons();
            chainRefusals();
            chainSelfOff();
            slotBuiltAtFirstUse();
            slotBuildFails();
            roundCatcher();
            wiring();
            traceFile();
            traceFailure();
            chainTrace();flagRecord();
        }finally{
            for(int i=0;i<TEMP.size();i++)((File)TEMP.get(i)).delete();
        }
        System.out.println("ARROW CHAIN TESTS PASSED");
    }

    // ---- the first character of the two switch files ----
    private static void switchFiles(){
        ok(!ArrowChain.arrowsOff(null)&&!ArrowChain.arrowsOff("")&&!ArrowChain.arrowsOff("1")&&!ArrowChain.arrowsOff("1\n")&&!ArrowChain.arrowsOff("x")&&!ArrowChain.arrowsOff(" 0")&&!ArrowChain.arrowsOff("\n0")&&!ArrowChain.arrowsOff("O"),"on: no file, empty, 1, other text, a 0 that is not the first character");
        ok(ArrowChain.arrowsOff("0")&&ArrowChain.arrowsOff("0\n")&&ArrowChain.arrowsOff("00")&&ArrowChain.arrowsOff("01")&&ArrowChain.arrowsOff("0 off"),"off: the first character is 0");
        ok(!ArrowChain.currentFirst(null)&&!ArrowChain.currentFirst("")&&!ArrowChain.currentFirst("C")&&!ArrowChain.currentFirst("x")&&!ArrowChain.currentFirst(" c")&&!ArrowChain.currentFirst("0")&&!ArrowChain.currentFirst("1"),"target street: no file, empty, anything but a lower case c first");
        ok(ArrowChain.currentFirst("c")&&ArrowChain.currentFirst("c\n")&&ArrowChain.currentFirst("current"),"current street first: the first character is c");
        ok(ArrowChain.ARROWS_SWITCH.equals("/dev/shmem/mst2-eu-feat-arrows")&&ArrowChain.TURNTO_SWITCH.equals("/dev/shmem/mst2-eu-feat-turnto"),"the names of the two files");
        ok(ArrowChain.FEATURE_POLL_MS==2000,"looked at every 2 s");
        for(int why=0;why<=9;why++)ok(ArrowChain.whyName(why).length()>0,"a word for every reason");
        ok(ArrowChain.whyName(-1).equals("other")&&ArrowChain.whyName(99).equals("other"),"an unknown reason is 'other'");
    }

    // ---- 5 errors in 60 s ----
    private static void errorWindow(){
        ArrowChain.ErrorWindow w=new ArrowChain.ErrorWindow();
        ok(!w.record(0)&&!w.record(1000)&&!w.record(2000)&&!w.record(3000),"four errors: no");
        ok(w.record(4000),"the fifth within 60 s: yes");
        w=new ArrowChain.ErrorWindow();
        ok(!w.record(0)&&!w.record(15000)&&!w.record(30000)&&!w.record(45000)&&w.record(60000),"exactly 60 s from the first to the fifth still counts as inside");
        w=new ArrowChain.ErrorWindow();
        ok(!w.record(0)&&!w.record(15000)&&!w.record(30000)&&!w.record(45000)&&!w.record(60001),"one millisecond more: outside");
        // the window slides: four errors, a long quiet time, then four more are still not five in 60 s
        w=new ArrowChain.ErrorWindow();
        ok(!w.record(0)&&!w.record(1000)&&!w.record(2000)&&!w.record(3000),"four");
        ok(!w.record(100000)&&!w.record(101000)&&!w.record(102000)&&!w.record(103000),"four more after a quiet time: the first four are gone, these are four");
        ok(w.record(130000),"and the fifth of these within 60 s trips");
        w=new ArrowChain.ErrorWindow();w.record(0);w.record(1000);w.record(2000);w.record(3000);
        ok(!w.record(100000)&&!w.record(101000)&&!w.record(102000)&&!w.record(103000)&&!w.record(170000),"the fifth only after another quiet time: never five in 60 s");
        w=new ArrowChain.ErrorWindow();boolean tripped=false;
        for(int i=0;i<40;i++)if(w.record(i*15100L))tripped=true;
        ok(!tripped,"an error every 15.1 s (four in 45.3 s, the fifth 60.4 s after the first) never makes five in 60 s");
        w=new ArrowChain.ErrorWindow();tripped=false;
        for(int i=0;i<40;i++)if(w.record(i*15000L))tripped=true;
        ok(tripped,"an error every 15 s: the fifth is exactly 60 s after the first, inside");
        // five at once are caught from the sixth too (once tripped the caller stops asking, but the window itself stays correct)
        w=new ArrowChain.ErrorWindow();for(int i=0;i<5;i++)w.record(i);ok(w.record(10),"the sixth within the window: yes as well");
        // the clock went back: the older errors cannot be dated any more and are forgotten
        w=new ArrowChain.ErrorWindow();
        ok(!w.record(500000)&&!w.record(500100)&&!w.record(500200)&&!w.record(500300),"four");
        ok(!w.record(100),"the clock went back: forgotten, this is the first again");
        ok(!w.record(200)&&!w.record(300)&&!w.record(400)&&w.record(500),"and five after that trip");
    }

    // ---- the switch for the arrow chain ----
    private static void chainSwitch()throws Exception{
        Fake e=new Fake();ArrowChain c=new ArrowChain(e,null);e.state=live(150);
        int sw=Stage.get(Stage.CLEARS_SWITCH),sent=Stage.get(Stage.ARROWS_SENT);
        c.round(0);is("S0",e.take(),"no switch file: the state is published");ok(Stage.get(Stage.SWITCH_OFF_ACTIVE)==0&&Stage.get(Stage.ARROWS_SENT)==sent+1,"switch counter 0");
        e.files.put(ArrowChain.ARROWS_SWITCH,"0\n");
        c.round(500);c.round(1000);c.round(1999);ok(e.take().indexOf("C")<0,"the file is looked at every 2 s: not yet");
        ok(c.active(),"still publishing before the next look");
        c.round(2000);is("C3",e.take(),"2 s after the first look: off, what was shown is taken back once (reason switch)");
        ok(Stage.get(Stage.SWITCH_OFF_ACTIVE)==1&&Stage.get(Stage.CLEARS_SWITCH)==sw+1,"switch counted");
        ok(!c.active(),"off: no active route for the parade");
        int reads=e.reads;e.state=live(100);
        for(int t=2250;t<10000;t+=250)c.round(t);
        ok(e.reads==reads&&e.take().length()==0&&Stage.get(Stage.CLEARS_SWITCH)==sw+1,"off: the state file is not even read, nothing is published, no second withdrawal");
        // on again: whatever the file says now is published at once (also an old equal text)
        e.files.put(ArrowChain.ARROWS_SWITCH,"1");
        c.round(10000);is("S0",e.take(),"on again: the state is read as new and published at the next look");ok(Stage.get(Stage.SWITCH_OFF_ACTIVE)==0,"switch counter back to 0");
        e.files.remove(ArrowChain.ARROWS_SWITCH);c.round(12000);ok(e.take().indexOf("C")<0,"no file: still on");
        // an empty file and any other text are on
        e.files.put(ArrowChain.ARROWS_SWITCH,"");c.round(14000);e.files.put(ArrowChain.ARROWS_SWITCH,"x");c.round(16000);e.files.put(ArrowChain.ARROWS_SWITCH," 0");c.round(18000);ok(e.take().indexOf("C")<0&&Stage.get(Stage.SWITCH_OFF_ACTIVE)==0,"empty, 'x' and ' 0' do not switch off");
        // the parade keeps out of the way while the switch is off (the reader hands this to ParadeSwitch as "locked")
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);ok(!c.switchedOff(),"switch accessor: not off at the start");
        c.round(0);ok(!c.switchedOff(),"on");e.files.put(ArrowChain.ARROWS_SWITCH,"0");c.round(2000);ok(c.switchedOff(),"off: the parade is locked");
        e.disconnected=true;e.files.put(ArrowChain.ARROWS_SWITCH,"1");c.round(4000);ok(!c.switchedOff(),"on again (not connected): the parade is not locked by this switch");
        // something on the cluster that came from no state (a parade symbol): the switch takes it back, too
        e=new Fake();c=new ArrowChain(e,null);e.state=state(0,false);e.files.put(ArrowChain.ARROWS_SWITCH,"1");sw=Stage.get(Stage.CLEARS_SWITCH);
        c.round(0);e.take();Snapshot.Plan pp=new Snapshot.Plan();pp.parade(13,64,"#13 L",false,0,new NullSink());e.shown=pp.last();ok(e.shown!=null,"a parade symbol is on the cluster");
        e.files.put(ArrowChain.ARROWS_SWITCH,"0");c.round(2000);ok(e.take().equals("C3")&&Stage.get(Stage.CLEARS_SWITCH)==sw+1,"the switch takes the parade symbol back (nothing was handed over by a state)");
        // off with nothing shown: nothing to take back, no counter
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);e.files.put(ArrowChain.ARROWS_SWITCH,"0");sw=Stage.get(Stage.CLEARS_SWITCH);
        c.round(0);c.round(2000);ok(e.sends==0&&e.clears==0&&e.reads==0&&Stage.get(Stage.CLEARS_SWITCH)==sw,"off from the start: nothing read, nothing sent, nothing to take back");
        // the clock going back: the files are looked at again
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(100000);e.files.put(ArrowChain.ARROWS_SWITCH,"0");c.round(50000);ok(e.take().indexOf("C3")>=0,"the clock went back: looked at again at once");
        // only the arrows: the chain never asks anything about the video (the Env has no such call), and the clock of the chain is the only input
        ok(ArrowChain.Env.class.getMethods().length==14,"the seam to the outside has fourteen calls (0.5.2.19: the two marks of the yes/no record), none for the video path");
        // 0.5.2.13: the two rows of the menu for the arrows are handed on once at the start and again only when a file changes
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);ok("s-1 ".equals(e.gates),"no files: as before, told once");
        c.round(2000);c.round(4000);ok("s-1 ".equals(e.gates),"nothing changed: not told again");
        e.files.put(ArrowChain.TURNWHEN_SWITCH,"early\n");e.files.put(ArrowChain.FOLLOW_SWITCH,"3km\n");c.round(6000);ok("s-1 e3000 ".equals(e.gates),"the files changed: told with the next look");
        e.files.put(ArrowChain.TURNWHEN_SWITCH,"next\n");e.files.put(ArrowChain.FOLLOW_SWITCH,"never\n");c.round(8000);ok("s-1 e3000 n0 ".equals(e.gates),"always and never");
    }

    // ---- the street line switch ----
    private static void chainTurnTo()throws Exception{
        Fake e=new Fake();ArrowChain c=new ArrowChain(e,null);e.state=live(150);
        c.round(0);ok(e.turnCalls==1&&e.lastTurnTo==0&&Stage.get(Stage.TURNTO_MODE)==0,"first look: the default, the street the maneuver leads into");
        c.round(2000);c.round(4000);ok(e.turnCalls==1,"unchanged: not told again");
        e.files.put(ArrowChain.TURNTO_SWITCH,"c");c.round(5000);ok(e.turnCalls==1,"changed, but looked at every 2 s only");
        c.round(6000);ok(e.turnCalls==2&&e.lastTurnTo==1&&Stage.get(Stage.TURNTO_MODE)==1,"c: the current street first");
        c.round(8000);ok(e.turnCalls==2,"unchanged again");
        e.files.put(ArrowChain.TURNTO_SWITCH,"x");c.round(10000);ok(e.turnCalls==3&&e.lastTurnTo==0&&Stage.get(Stage.TURNTO_MODE)==0,"anything else: back to the default");
        e.files.put(ArrowChain.TURNTO_SWITCH,"C");c.round(12000);ok(e.turnCalls==3,"upper case C is not c");
        e.files.put(ArrowChain.TURNTO_SWITCH,"c");c.round(14000);e.files.remove(ArrowChain.TURNTO_SWITCH);c.round(16000);ok(e.lastTurnTo==0,"the file gone: the default");
        // the street switch does not depend on the arrow switch: with the arrows off the file is still followed (nothing is published, but the rule is ready)
        e.files.put(ArrowChain.ARROWS_SWITCH,"0");e.files.put(ArrowChain.TURNTO_SWITCH,"c");c.round(18000);ok(e.lastTurnTo==1,"the rule follows the file also while the arrows are off");
        ok(e.fullCalls==0,"whole instruction: on without a file, nothing to tell");
        e.files.put(ArrowChain.FULLTEXT_SWITCH,"0");c.round(20000);ok(e.fullCalls==1&&!e.lastFull,"0: the street name only");
        e.files.put(ArrowChain.FULLTEXT_SWITCH,"1\n");c.round(22000);ok(e.fullCalls==2&&e.lastFull,"1: the whole instruction again");
        ok(e.ways.length()==0,"parts in turn without a file");
        e.files.put(ArrowChain.LINES_SWITCH,"e\n");c.round(24000);c.round(26000);e.files.put(ArrowChain.LINES_SWITCH,"a");c.round(28000);e.files.put(ArrowChain.LINES_SWITCH,"f");c.round(30000);ok(e.ways.equals("ea"),"the way of long texts: "+e.ways);
    }

    // ---- CarPlay not connected ----
    private static void chainDisconnect()throws Exception{
        Fake e=new Fake();ArrowChain c=new ArrowChain(e,null);e.state=live(150);
        int dc=Stage.get(Stage.CLEARS_DISCONNECT);
        c.round(0);is("S0",e.take(),"connected: published");
        e.disconnected=true;c.round(250);is("C5",e.take(),"CarPlay gone: taken back once, reason disconnect");ok(Stage.get(Stage.CLEARS_DISCONNECT)==dc+1&&!c.active(),"counted, no route active");
        int reads=e.reads;
        for(int t=500;t<20000;t+=250){e.state=live(100+t%7);e.modified++;c.round(t);}
        ok(e.reads==reads&&e.take().length()==0&&Stage.get(Stage.CLEARS_DISCONNECT)==dc+1,"not connected: nothing read, nothing published, taken back only once");
        e.disconnected=false;e.state=live(150);c.round(20000);is("S0",e.take(),"connected again: the state file is read as new and published");
        e.disconnected=true;c.round(20250);is("C5",e.take(),"gone again: taken back again");ok(Stage.get(Stage.CLEARS_DISCONNECT)==dc+2,"counted again");
        // not connected from the start: nothing was shown, nothing to take back
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);e.disconnected=true;dc=Stage.get(Stage.CLEARS_DISCONNECT);
        c.round(0);c.round(250);ok(e.sends==0&&e.clears==0&&e.reads==0&&Stage.get(Stage.CLEARS_DISCONNECT)==dc,"no CarPlay from the start: nothing read, sent or taken back");
        e.disconnected=false;c.round(500);is("S0",e.take(),"and it is published when it connects");
        // switch off wins over disconnected (the reason of the withdrawal is the switch), and both end independently
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();
        e.files.put(ArrowChain.ARROWS_SWITCH,"0");e.disconnected=true;c.round(2000);is("C3",e.take(),"both: the switch is the reason");
        e.disconnected=false;c.round(2250);ok(e.sends==1&&e.clears==1,"disconnected ends, the switch still holds: nothing");
        e.files.put(ArrowChain.ARROWS_SWITCH,"");c.round(4250);is("S0",e.take(),"the switch ends: published");
        // a state that is withheld while not connected is not a "stale" one when it comes back: the freshness starts over
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();e.disconnected=true;c.round(250);e.take();
        e.disconnected=false;c.round(500000);is("S0",e.take(),"a long time not connected: the first look after is a normal publish, not a stale reset");
    }

    // ---- why something is taken back ----
    private static void chainReasons()throws Exception{
        Fake e=new Fake();ArrowChain c=new ArrowChain(e,null);
        int s0=Stage.get(Stage.CLEARS_STATE0),si=Stage.get(Stage.CLEARS_SILENCE),ot=Stage.get(Stage.CLEARS_OTHER),in=Stage.get(Stage.CLEARS_INSTRUCTIONS);
        // 1 -> 0 (kept active by the relay: held, nothing taken back) -> 0 not active: state0
        e.state=live(150);c.round(0);is("S0",e.take(),"route");
        e.state=state(0,true);e.modified++;c.round(250);is("S0",e.take(),"state 0 still active: handed over as a state that may be drawn (the plan holds the frame)");
        ok(Stage.get(Stage.CLEARS_STATE0)==s0,"no withdrawal yet");
        e.state=state(0,false);e.modified++;c.round(500);is("s1",e.take(),"the relay says not active in state 0: reason state0");ok(Stage.get(Stage.CLEARS_STATE0)==s0+1,"clears_state0");
        e.state=state(0,false);e.modified++;e.state=state(0,false)+"x=1\n";c.round(750);ok(Stage.get(Stage.CLEARS_STATE0)==s0+1,"a second not-drawn state counts nothing (nothing was shown)");e.take();
        // silence: not active but state 1 (the hold of the relay is over)
        e.state=live(120);c.round(1000);e.take();e.state=state(1,false);e.modified++;c.round(1250);is("s2",e.take(),"not active in state 1: the relay hid it after the silence of the phone");ok(Stage.get(Stage.CLEARS_SILENCE)==si+1,"clears_silence");
        // the hold times of 5 and 2 are time limits, too
        e.state=live(110);c.round(1500);e.take();e.state=state(5,false);e.modified++;c.round(1750);is("s2",e.take(),"not active in state 5: the 20 s hold is over");ok(Stage.get(Stage.CLEARS_SILENCE)==si+2,"counted as silence");
        // 3, 4, 6: the phone calculates, locates or drives to the route
        e.state=live(100);c.round(2000);e.take();e.state=state(3,false);e.modified++;c.round(2250);is("s8",e.take(),"state 3: other");ok(Stage.get(Stage.CLEARS_OTHER)==ot+1,"clears_other");
        e.state=live(90);c.round(2500);e.take();e.state=state(6,true);e.modified++;c.round(2750);is("s8",e.take(),"state 6 with a route flag: also other");ok(Stage.get(Stage.CLEARS_OTHER)==ot+2,"counted");
        // the display offer says carplay: the caller took everything back
        e.state=live(80);c.round(3000);e.take();c.instructionsCleared();ok(Stage.get(Stage.CLEARS_INSTRUCTIONS)==in+1,"clears_instructions");
        e.state=state(0,false);e.modified++;c.round(3250);e.take();ok(Stage.get(Stage.CLEARS_STATE0)==s0+1,"after that nothing is left to take back: no second count");
        // the bundle went idle (kill switch) and came back: the caller took everything back at idle, so a later "not drawn" state has nothing of ours to take back
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();c.idle(250);s0=Stage.get(Stage.CLEARS_STATE0);
        e.state=state(0,false);e.modified++;c.round(500);ok(Stage.get(Stage.CLEARS_STATE0)==s0&&e.take().equals("s1"),"after idle nothing is counted as taken back");
        e.state=live(120);e.modified++;c.round(750);is("S0",e.take(),"and the chain publishes again after idle");
        // stale: nothing of the file changes for more than 60 s while a route is shown
        e=new Fake();c=new ArrowChain(e,null);si=Stage.get(Stage.CLEARS_SILENCE);int stale=Stage.get(Stage.STATE_STALE_RESETS);
        e.state=live(150);c.round(0);e.take();
        c.round(30000);c.round(59999);c.round(60000);ok(!e.take().startsWith("C"),"inside 60 s nothing");
        c.round(60001);String log=e.take();ok(log.indexOf("C2")>=0&&Stage.get(Stage.CLEARS_SILENCE)==si+1&&Stage.get(Stage.STATE_STALE_RESETS)==stale+1,"60 s without a sign of life: taken back (silence), counted");
        c.round(61000);c.round(90000);ok(e.take().indexOf("C")<0&&Stage.get(Stage.CLEARS_SILENCE)==si+1,"and not again, not published again either");
        e.modified++;c.round(91000);ok(e.take().startsWith("S")&&true,"a new modification time is a sign of life: published again");
        // a sign of life by the modification time alone keeps it (a car standing still: the relay rewrites the same text)
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();si=Stage.get(Stage.CLEARS_SILENCE);
        for(int t=5000;t<=300000;t+=5000){e.modified++;c.round(t);}
        ok(Stage.get(Stage.CLEARS_SILENCE)==si&&e.take().indexOf("C")<0,"the same text with a new modification time every 5 s: never stale in 5 minutes");
        // the 1 s refresh hands the state to the Publisher again
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);c.round(250);c.round(750);ok(e.sends==1,"no refresh inside the second");
        c.round(1000);ok(e.sends==2,"refresh after a second");c.round(1500);ok(e.sends==2,"and not before the next");c.round(2000);ok(e.sends==3,"every second");
        // a suppressed display ("carplay") hands the state over, but nothing could be taken back later
        e=new Fake();c=new ArrowChain(e,null);e.suppressed=true;e.state=live(150);s0=Stage.get(Stage.CLEARS_STATE0);
        c.round(0);e.take();e.state=state(0,false);e.modified++;c.round(250);e.take();ok(Stage.get(Stage.CLEARS_STATE0)==s0,"while the phone draws it itself nothing of ours was shown: no withdrawal counted");
    }

    // ---- a refused read or parse is no error ----
    private static void chainRefusals()throws Exception{
        Fake e=new Fake();ArrowChain c=new ArrowChain(e,null);
        int errors=Stage.get(Stage.GUIDANCE_ERRORS),failed=Stage.get(Stage.STATE_READ_FAILED),off=Stage.get(Stage.GUIDANCE_SELFOFF);
        e.state=null;for(int i=0;i<200;i++)c.round(i*250L);
        ok(Stage.get(Stage.STATE_READ_FAILED)==failed+200&&Stage.get(Stage.GUIDANCE_ERRORS)==errors&&Stage.get(Stage.GUIDANCE_SELFOFF)==off,"200 refused reads: counted as failed reads, no error, never switched off");
        e.state="active=1\nstate=1\ntype=2\nlanes=1\n";failed=Stage.get(Stage.STATE_READ_FAILED);e.modified++;c.round(60000);   // a torn lane block: refused
        ok(Stage.get(Stage.STATE_READ_FAILED)==failed+1&&Stage.get(Stage.GUIDANCE_ERRORS)==errors,"a torn file (parse refused) is a failed read, no error");
        e.state=live(150);e.modified++;c.round(60250);ok(e.take().equals("S0"),"and the next good file is used at once");
        // a long run of refusals after a route was shown: the state goes stale after 60 s, taken back once
        failed=Stage.get(Stage.STATE_READ_FAILED);int si=Stage.get(Stage.CLEARS_SILENCE);e.state=null;
        for(long t=61000;t<=120000;t+=1000)c.round(t);
        ok(e.take().indexOf("C")<0&&Stage.get(Stage.CLEARS_SILENCE)==si,"60 s of refusals: not yet");
        c.round(120251);ok(e.take().indexOf("C2")>=0&&Stage.get(Stage.CLEARS_SILENCE)==si+1,"after 60 s of refusals the shown state is taken back (silence)");
        // a bug (a runtime exception) in the read is an error, not a refusal
        e=new Fake();c=new ArrowChain(e,null);e.failRead=new IllegalStateException("test");errors=Stage.get(Stage.GUIDANCE_ERRORS);failed=Stage.get(Stage.STATE_READ_FAILED);
        c.round(0);ok(Stage.get(Stage.GUIDANCE_ERRORS)==errors+1&&Stage.get(Stage.STATE_READ_FAILED)==failed,"a runtime exception is an error and no failed read");
    }

    // ---- 5 errors in 60 s switch only the arrow part off ----
    private static void chainSelfOff()throws Exception{
        // four errors: still on; the part works in between; the fifth within 60 s (they need not follow each other): off, taken back once
        Fake e=new Fake();ArrowChain c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();
        int errors=Stage.get(Stage.GUIDANCE_ERRORS),off=Stage.get(Stage.GUIDANCE_SELFOFF);
        e.failRead=new IllegalStateException("test error");
        for(int i=1;i<=4;i++){c.round(i*100L);ok(Stage.get(Stage.GUIDANCE_SELFOFF)==off&&e.clears==0,"error "+i+": still on");}
        ok(Stage.get(Stage.GUIDANCE_ERRORS)==errors+4,"four errors counted");
        e.failRead=null;c.round(500);c.round(5000);ok(e.take().indexOf("C")<0&&Stage.get(Stage.GUIDANCE_SELFOFF)==off,"the part works again after four errors, nothing taken back");
        e.failRead=new IllegalStateException("test error");c.round(10000);
        ok(Stage.get(Stage.GUIDANCE_SELFOFF)==1&&Stage.get(Stage.GUIDANCE_ERRORS)==errors+5,"the fifth within 60 s: this part is off for the rest of the run");
        ok(e.clears==1&&e.take().equals("C6"),"taken back once, reason selfoff");
        // from now on the chain touches nothing: no read, no send, no clear, whatever the switches and the connection do
        int reads=e.reads,sends=e.sends;e.failRead=null;e.state=live(100);e.files.put(ArrowChain.ARROWS_SWITCH,"1");
        for(int t=11000;t<60000;t+=250){e.modified++;c.round(t);}
        e.disconnected=true;c.round(61000);e.disconnected=false;e.files.put(ArrowChain.ARROWS_SWITCH,"0");c.round(65000);
        ok(e.reads==reads&&e.sends==sends&&e.clears==1&&Stage.get(Stage.GUIDANCE_ERRORS)==errors+5&&Stage.get(Stage.GUIDANCE_SELFOFF)==1,"after the self switch-off: nothing is read, sent or taken back, no more errors");
        ok(!c.active(),"no route active for the parade");
        c.idle(70000);c.round(70250);ok(e.clears==1,"also not after idle and a new round");
        // exactly 60 s from the first to the fifth is inside, one millisecond more is outside
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();off=Stage.get(Stage.GUIDANCE_SELFOFF);
        e.failRead=new IllegalStateException("test error");
        c.round(100000);c.round(115000);c.round(130000);c.round(145000);ok(e.clears==0,"four errors");
        c.round(160000);ok(e.clears==1,"the fifth exactly 60000 ms after the first: off");
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();
        e.failRead=new IllegalStateException("test error");
        c.round(100000);c.round(115000);c.round(130000);c.round(145000);c.round(160001);ok(e.clears==0,"the fifth 60001 ms after the first: still on");
        // four errors, a quiet minute, four more: not five inside 60 s; the fifth of the second group is
        e=new Fake();c=new ArrowChain(e,null);e.state=live(150);c.round(0);e.take();
        e.failRead=new IllegalStateException("test error");
        for(int i=0;i<4;i++)c.round(1000L+i*1000);
        e.failRead=null;for(long t=5000;t<80000;t+=1000){e.modified++;c.round(t);}   // alive: a new modification time every second, so the silence rule stays out of it
        e.failRead=new IllegalStateException("test error");for(int i=0;i<4;i++)c.round(80000L+i*1000);
        ok(e.clears==0,"4 + a quiet minute + 4: the part stays on");
        c.round(84000);ok(e.clears==1,"the fifth of the second group: off");
        // an exception from the Publisher (send) is an error of the part, too
        e=new Fake();c=new ArrowChain(e,null);e.failSend=new IllegalStateException("send");errors=Stage.get(Stage.GUIDANCE_ERRORS);
        e.state=live(150);c.round(0);ok(Stage.get(Stage.GUIDANCE_ERRORS)==errors+1,"an exception in send is counted");
        // the chain never raises: not even when the withdrawal at the self switch-off fails
        e=new Fake();c=new ArrowChain(e,null);e.failRead=new IllegalStateException("test error");
        for(int i=0;i<10;i++)c.round(i*10L);
        // the other parts of the reader loop are not in the chain at all: its code mentions no video, gate, map or boot-protection class
        String[] banned={"VideoLease","KombiMapOwner","ClusterGates","ClusterCarPlay","MapSwitch","KombiStreamRecovery","CarrierState","StreamRecovery","Guard"};
        String[] files={"ArrowChain.java","HmiTrace.java"};
        for(int k=0;k<files.length;k++){
            String text=read(new File(sourceDir(),files[k]));
            for(int i=0;i<banned.length;i++){
                int at=text.indexOf(banned[i]);
                while(at>=0){
                    int lineStart=text.lastIndexOf('\n',at)+1,lineEnd=text.indexOf('\n',at);String line=text.substring(lineStart,lineEnd<0?text.length():lineEnd).trim();
                    ok(line.startsWith("*")||line.startsWith("//")||line.startsWith("/*"),files[k]+" uses "+banned[i]+" in code: "+line);
                    at=text.indexOf(banned[i],at+1);
                }
            }
        }
    }

    // ---- the chain is built at its first use, not with the reader ----
    private static ArrowChain.Maker maker(final Fake env,final int[] made){
        return new ArrowChain.Maker(){public ArrowChain make(){made[0]++;return new ArrowChain(env,null);}};
    }

    private static void slotBuiltAtFirstUse()throws Exception{
        Fake e=new Fake();int[] made={0};
        ArrowChain.Slot slot=new ArrowChain.Slot(maker(e,made));
        ok(made[0]==0&&e.reads==0&&e.sends==0&&e.clears==0,"making the slot builds nothing and touches nothing");
        int errors=Stage.get(Stage.GUIDANCE_ERRORS),off=Stage.get(Stage.GUIDANCE_SELFOFF);
        e.state=live(150);
        slot.round(0);
        ok(made[0]==1&&e.reads==1&&e.sends==1,"the first round builds the chain once and runs it");
        slot.round(250);slot.round(500);ok(made[0]==1&&e.reads==3,"later rounds use the same chain");
        ok(slot.chain()!=null&&slot.chain()==slot.chain()&&made[0]==1,"the slot hands out one chain");
        ok(Stage.get(Stage.GUIDANCE_ERRORS)==errors&&Stage.get(Stage.GUIDANCE_SELFOFF)==off,"a chain that was built is no error");
        ok(slot.active()&&!slot.switchedOff(),"the questions of the parade go to the chain: a route is active, the switch is not off");
        e.files.put(ArrowChain.ARROWS_SWITCH,"0");e.modified++;slot.round(3000);
        ok(slot.switchedOff()&&!slot.active(),"switched off by the file: the parade is told");
        e.files.put(ArrowChain.ARROWS_SWITCH,"1");
        e.take();slot.instructionsCleared();ok(Stage.get(Stage.CLEARS_INSTRUCTIONS)>0,"instructionsCleared reaches the chain");
        // the first use can be an idle (kill switch at the start) or a question: built then, once
        made[0]=0;slot=new ArrowChain.Slot(maker(new Fake(),made));slot.idle(0);ok(made[0]==1,"idle is a first use");
        made[0]=0;slot=new ArrowChain.Slot(maker(new Fake(),made));ok(!slot.switchedOff()&&made[0]==1,"a question is a first use");
        made[0]=0;slot=new ArrowChain.Slot(maker(new Fake(),made));slot.instructionsCleared();ok(made[0]==1,"instructionsCleared is a first use");
    }

    /** the arrow part that cannot be built: ONLY it is off, nothing escapes, nothing is retried, nothing is touched */
    private static void slotBuildFails()throws Exception{
        Throwable[] failures={new NoClassDefFoundError("test class"),new ExceptionInInitializerError("test init"),new IllegalStateException("test state"),new Exception("test checked"),new OutOfMemoryError("test memory")};
        java.io.PrintStream console=System.out;
        try{
            for(int k=0;k<failures.length;k++){
                final Throwable failure=failures[k];final int[] tries={0};
                java.io.ByteArrayOutputStream captured=new java.io.ByteArrayOutputStream();
                System.setOut(new java.io.PrintStream(captured));
                Stage.set(Stage.GUIDANCE_SELFOFF,0);int errors=Stage.get(Stage.GUIDANCE_ERRORS),other=Stage.get(Stage.GATES_ERRORS);
                ArrowChain.Slot slot=new ArrowChain.Slot(new ArrowChain.Maker(){public ArrowChain make()throws Throwable{tries[0]++;throw failure;}});
                ok(tries[0]==0&&Stage.get(Stage.GUIDANCE_SELFOFF)==0,"nothing happens before the first use");
                slot.round(0);
                ok(tries[0]==1&&Stage.get(Stage.GUIDANCE_ERRORS)==errors+1&&Stage.get(Stage.GUIDANCE_SELFOFF)==1,failure.getClass().getName()+": counted, the arrow part is off (guidance_errors +1, guidance_selfoff 1)");
                // everything the reader asks afterwards is answered with "nothing": no throw, no new try, no new count
                for(int i=1;i<20;i++){slot.round(i*250L);slot.idle(i*250L);slot.instructionsCleared();}
                ok(!slot.switchedOff()&&!slot.active()&&slot.chain()==null,"no chain: not switched off by the file, no route active for the parade");
                ok(tries[0]==1&&Stage.get(Stage.GUIDANCE_ERRORS)==errors+1,"tried once, counted once, never again");
                ok(Stage.get(Stage.GATES_ERRORS)==other,"only the arrow part is touched: the counter of the other parts did not move");
                System.out.flush();String text=captured.toString();
                ok(text.indexOf("arrow part could not be built")>=0&&text.indexOf("arrow part could not be built")==text.lastIndexOf("arrow part could not be built"),"told on the console once");
            }
            // a maker that hands back nothing is a failure, too
            Stage.set(Stage.GUIDANCE_SELFOFF,0);int errors=Stage.get(Stage.GUIDANCE_ERRORS);
            ArrowChain.Slot none=new ArrowChain.Slot(new ArrowChain.Maker(){public ArrowChain make(){return null;}});
            none.round(0);ok(none.chain()==null&&Stage.get(Stage.GUIDANCE_ERRORS)==errors+1&&Stage.get(Stage.GUIDANCE_SELFOFF)==1,"a maker that returns null: the arrow part is off");
        }finally{
            System.setOut(console);
            Stage.set(Stage.GUIDANCE_SELFOFF,0);
        }
    }

    /** one whole round in a catch-all: nothing a round throws gets out, the loop goes on, the failure is counted in the counter it was given */
    private static void roundCatcher()throws Exception{
        final int[] rounds={0};final boolean[] stop={false};
        // 1. a loop like the one of the reader: rounds 2, 4, 5 and 7 throw (an exception, an out-of-memory error, a link error, a stack overflow), round 9 asks the loop to end
        final Throwable[] failing=new Throwable[10];
        failing[2]=new IllegalStateException("test round");failing[4]=new OutOfMemoryError("test memory");failing[5]=new NoClassDefFoundError("test class");failing[7]=new StackOverflowError();
        Runnable round=new Runnable(){public void run(){
            rounds[0]++;
            Throwable t=failing[rounds[0]];
            if(t instanceof RuntimeException)throw (RuntimeException)t;
            if(t instanceof Error)throw (Error)t;
            if(rounds[0]==9)stop[0]=true;
        }};
        int gates=Stage.get(Stage.GATES_ERRORS),arrow=Stage.get(Stage.GUIDANCE_ERRORS),selfoff=Stage.get(Stage.GUIDANCE_SELFOFF);
        java.io.PrintStream console=System.out;java.io.ByteArrayOutputStream captured=new java.io.ByteArrayOutputStream();
        ArrowChain.RoundCatcher catcher=new ArrowChain.RoundCatcher(Stage.GATES_ERRORS,0);
        try{
            System.setOut(new java.io.PrintStream(captured));
            while(!stop[0])catcher.run(round);
        }finally{System.setOut(console);}
        ok(rounds[0]==9,"the loop ran on through the failing rounds up to the end it was asked for ("+rounds[0]+")");
        ok(Stage.get(Stage.GATES_ERRORS)==gates+4,"four failed rounds counted in the counter the catcher was given");
        ok(Stage.get(Stage.GUIDANCE_ERRORS)==arrow&&Stage.get(Stage.GUIDANCE_SELFOFF)==selfoff,"a failed round is not an error of the arrow part: its counters did not move");
        String text=captured.toString();
        ok(text.indexOf("reader round failed")>=0&&text.indexOf("reader round failed")==text.lastIndexOf("reader round failed"),"only the first failed round is told on the console");
        // 2. the answer of one round
        ok(catcher.run(new Runnable(){public void run(){}}),"a round that ran through says true");
        gates=Stage.get(Stage.GATES_ERRORS);
        ok(!catcher.run(new Runnable(){public void run(){throw new IllegalStateException("test round");}})&&Stage.get(Stage.GATES_ERRORS)==gates+1,"a round that threw says false and is counted");
        ok(Stage.get(Stage.GATES_ERRORS)==gates+1,"and nothing else is counted");
        // 3. it counts where it is told to
        int safe=Stage.get(Stage.SWITCH_ERRORS);gates=Stage.get(Stage.GATES_ERRORS);
        new ArrowChain.RoundCatcher(Stage.SWITCH_ERRORS,0).run(new Runnable(){public void run(){throw new IllegalStateException("test round");}});
        ok(Stage.get(Stage.SWITCH_ERRORS)==safe+1&&Stage.get(Stage.GATES_ERRORS)==gates,"the counter is the one handed in");
        // 4. a failed round is followed by the pause, a good one is not (a repeating failure must not spin the loop)
        ArrowChain.RoundCatcher slow=new ArrowChain.RoundCatcher(Stage.GATES_ERRORS,60);
        long t0=System.currentTimeMillis();
        for(int i=0;i<3;i++)slow.run(new Runnable(){public void run(){throw new IllegalStateException("test round");}});
        ok(System.currentTimeMillis()-t0>=150,"three failed rounds with a pause of 60 ms take at least 150 ms");
    }

    /**
     * WIRING, checked in the SOURCE TEXT: the classes that need the stock jar (Publisher's StockSink, StateReader) are not part of the host test, so the few lines that
     * carry a rule of this round are pinned by their text. This is a guard against an accidental edit, not a test of the behaviour in the radio.
     */
    private static void wiring()throws Exception{
        String publisher=read(new File(sourceDir(),"Publisher.java")),reader=read(new File(sourceDir(),"StateReader.java"));
        ok(live(publisher,"api.updateBapDistanceToDestination(meters,UNIT_AUTO,true);")>0,"destination distance: the destination-type flag is true (route without a stopover), as the stock navigation passes it");
        ok(live(reader,"return ClusterCarPlay.connectedState()==ClusterCarPlay.CONN_NO;")>0,"not connected means a KNOWN 'not connected' only; unknown counts as connected");
        int instructions=live(reader,"pollInstructions(now);"),round=live(reader,"arrow.round(now);"),parade=live(reader,"parade.update(now,off||arrow.switchedOff(),arrow.active());"),video=live(reader,"pollVideo(now);");
        ok(instructions>0&&round>instructions&&parade>round&&video>parade,"the loop order: instructions, the arrow chain, the parade, then the video part (outside the chain)");
        ok(reader.indexOf("arrow.round(now);")==reader.lastIndexOf("arrow.round(now);"),"the chain is called once per round");
        int at=video;int lineStart=reader.lastIndexOf('\n',at)+1;
        ok(reader.substring(lineStart,at).trim().length()==0,"the video part is called on its own statement, not inside a try of the arrow chain");
        ok(live(reader,"Publisher.clear(ArrowChain.WHY_INSTRUCTIONS);")>0&&live(reader,"arrow.instructionsCleared();")>0,"the display offer 'carplay' takes back and tells the chain");
        ok(live(reader,"Publisher.clear(ArrowChain.WHY_IDLE);")>0&&live(reader,"arrow.idle(now);")>0,"the kill switch takes back with its reason and tells the chain");
        // the chain and its trace are built in exactly one place: the maker of the slot (at the first use, inside the try/catch of the slot), never in a field initializer or in the constructor
        int made=live(reader,"new ArrowChain(");
        ok(made>0&&made==reader.lastIndexOf("new ArrowChain(")&&live(reader,"new HmiTrace(")>0&&live(reader,"new HmiTrace(")==reader.lastIndexOf("new HmiTrace("),"the chain and the trace are each built once");
        int makerAt=live(reader,"public ArrowChain make()throws Throwable{return new ArrowChain(new ChainEnv(),new HmiTrace(");
        ok(makerAt>0&&makerAt<made&&live(reader,"private final ArrowChain.Slot arrow=new ArrowChain.Slot(new ArrowChain.Maker(){")>0&&makerAt>live(reader,"private final ArrowChain.Slot arrow=new ArrowChain.Slot(new ArrowChain.Maker(){"),"the chain is made only inside the maker of the slot");
        ok(live(reader,"private final ArrowChain chain")<0&&live(reader,"ArrowChain chain=")<0&&live(reader,"chain.")<0,"the reader holds no chain of its own, only the slot");
        // the whole round runs inside the catch-all, and the loop does nothing else
        ok(live(reader,"private final ArrowChain.RoundCatcher catcher=new ArrowChain.RoundCatcher(Stage.GATES_ERRORS,250);")>0,"the catch-all counts in gates_errors and pauses one round after a failure");
        ok(live(reader,"while(running)catcher.run(roundTask);")>0&&live(reader,"private final Runnable roundTask=new Runnable(){public void run(){round();}};")>0&&reader.indexOf("while(running)")==reader.lastIndexOf("while(running)"),"the loop runs every round through the catch-all");
        int runAt=live(reader,"public void run(){"),roundAt=live(reader,"void round(){");
        ok(runAt>0&&roundAt>runAt&&live(reader,"continue;")<0,"the body of a round is its own method (no 'continue' of the old loop is left)");
        ok(live(reader,"if(off){try{Thread.sleep(250);}catch(InterruptedException ignored){}return;}")>roundAt&&live(reader,"if(off){try{Thread.sleep(250);}catch(InterruptedException ignored){}return;}")<instructions,"an idle bundle (kill switch) sleeps one round and ends the round before the instructions, the arrow part and the video part");
        ok(live(publisher,"static void clear(){clear(ArrowChain.WHY_OTHER);}")>0,"the old no-argument clear stays for the activator");
    }

    /** The place of a statement that is code (not inside a comment on its line), or -1. */
    private static int live(String text,String statement){
        int at=text.indexOf(statement);
        while(at>=0){
            int lineStart=text.lastIndexOf('\n',at)+1;String before=text.substring(lineStart,at);
            if(before.indexOf("//")<0&&before.indexOf("/*")<0&&before.indexOf('*')<0)return at;
            at=text.indexOf(statement,at+1);
        }
        return -1;
    }

    /** the source directory of the bundle (the test runs from hmi/build/test-classes or a scratch copy: found by walking up from the class path) */
    private static File sourceDir(){
        String cp=System.getProperty("java.class.path");
        String[] starts={cp.indexOf(File.pathSeparatorChar)>=0?cp.substring(0,cp.indexOf(File.pathSeparatorChar)):cp,System.getProperty("user.dir")};
        for(int k=0;k<starts.length;k++){
            File dir=new File(starts[k]).getAbsoluteFile();
            for(int i=0;i<6&&dir!=null;i++){
                File candidate=new File(dir,"src/mst2/eu/cluster");if(candidate.isDirectory())return candidate;
                candidate=new File(dir,"hmi/src/mst2/eu/cluster");if(candidate.isDirectory())return candidate;
                dir=dir.getParentFile();
            }
        }
        throw new RuntimeException("source directory not found");
    }

    // ---- the trace file ----
    private static final TimeZone UTC=TimeZone.getTimeZone("GMT");
    private static final String[] WORDS={"publish","gate","clear:state0","clear:silence","clear:switch","clear:instructions","clear:disconnect","clear:selfoff","clear:factory","clear:other","clear:idle","clear:none"};

    /** One line is "c=HHMMSS main= dir= dist= bar= rtt= dest= ln= why=WORD", the start line "S z=N", the restart "R": numbers and fixed words only. */
    private static boolean validLine(String line){
        if(line.equals("R"))return true;
        if(line.startsWith("S z=")){try{Integer.parseInt(line.substring(4));return true;}catch(NumberFormatException e){return false;}}
        String[] part=split(line);
        if(part.length!=9||!part[0].startsWith("c=")||part[0].length()!=8)return false;
        for(int i=2;i<8;i++)if(part[0].charAt(i)<'0'||part[0].charAt(i)>'9')return false;
        String[] keys={"main","dir","dist","bar","rtt","dest","ln"};
        for(int i=0;i<keys.length;i++){
            if(!part[i+1].startsWith(keys[i]+"="))return false;
            try{Integer.parseInt(part[i+1].substring(keys[i].length()+1));}catch(NumberFormatException e){return false;}
        }
        if(!part[8].startsWith("why="))return false;
        String why=part[8].substring(4);
        for(int i=0;i<WORDS.length;i++)if(WORDS[i].equals(why))return true;
        return false;
    }
    private static String[] split(String line){
        java.util.Vector v=new java.util.Vector();int from=0;
        for(;;){int at=line.indexOf(' ',from);if(at<0){v.add(line.substring(from));break;}v.add(line.substring(from,at));from=at+1;}
        return (String[])v.toArray(new String[0]);
    }
    private static boolean allValid(String text){
        if(text.length()==0||!text.endsWith("\n"))return false;
        int from=0;
        while(from<text.length()){int at=text.indexOf('\n',from);if(!validLine(text.substring(from,at)))return false;from=at+1;}
        return true;
    }

    private static void traceFile()throws Exception{
        // the clock
        ok(HmiTrace.clock(0,UTC).equals("000000")&&HmiTrace.clock((13*3600+5*60+9)*1000L,UTC).equals("130509")&&HmiTrace.clock((23*3600+59*60+59)*1000L,UTC).equals("235959"),"HHMMSS in UTC, zero padded");
        TimeZone plus2=TimeZone.getTimeZone("GMT+02:00");
        ok(HmiTrace.clock((13*3600+5*60+9)*1000L,plus2).equals("150509")&&HmiTrace.offsetMinutes(0,plus2)==120&&HmiTrace.offsetMinutes(0,UTC)==0,"the clock of the radio in its own zone, and its offset");
        TimeZone berlin=TimeZone.getTimeZone("Europe/Berlin");
        if(berlin.getRawOffset()==3600000){   // the host knows the zone: the daylight saving time is part of the offset (summer 120 min, winter 60 min)
            ok(HmiTrace.offsetMinutes(1782907200000L,berlin)==120&&HmiTrace.offsetMinutes(1767268800000L,berlin)==60,"the offset includes daylight saving time");
            ok(HmiTrace.clock(1782907200000L,berlin).equals("140000")&&HmiTrace.clock(1767268800000L,berlin).equals("130000"),"and so does the clock");
        }
        is("c=130509 main=13 dir=64 dist=150 bar=75 rtt=900 dest=12000 ln=2 why=publish",HmiTrace.line((13*3600+5*60+9)*1000L,UTC,13,64,150,75,900,12000,2,"publish"),"the line format");
        ok(HmiTrace.FILE.equals("/dev/shmem/mst2-eu-hmi.trace")&&HmiTrace.LIMIT==16384&&HmiTrace.MIN_GAP_MS==1000&&HmiTrace.HEARTBEAT_MS==10000&&HmiTrace.IDLE_HEARTBEAT_MS==300000,"file, 16 KiB, 1 s, 10 s, 5 min when idle");
        // first line, rate limit, change, heartbeat
        File f=fresh();HmiTrace t=new HmiTrace(f.getPath(),UTC);int lines=Stage.get(Stage.HMI_TRACE_LINES);long base=(10*3600)*1000L;
        ok(t.observe(base,13,64,150,75,900,12000,0,"publish"),"the first look writes");
        is("S z=0\n"+HmiTrace.line(base,UTC,13,64,150,75,900,12000,0,"publish")+"\n",read(f),"the start line and the first line");
        ok(!t.observe(base+10,13,64,150,75,900,12000,0,"publish"),"unchanged: no line");
        ok(!t.observe(base+500,13,64,140,70,900,12000,0,"publish"),"changed after 500 ms: it waits (at most one line a second)");
        ok(!t.observe(base+999,13,64,130,65,899,11990,0,"publish"),"still waiting at 999 ms");
        ok(t.observe(base+1000,13,64,125,62,899,11985,0,"publish"),"written at 1000 ms with the values of that moment");
        String text=read(f);ok(text.endsWith("c=100001 main=13 dir=64 dist=125 bar=62 rtt=899 dest=11985 ln=0 why=publish\n"),"the values of the moment of writing, not the first change");
        ok(!t.observe(base+1500,13,64,125,62,899,11985,0,"publish")&&!t.observe(base+10999,13,64,125,62,899,11985,0,"publish"),"unchanged: nothing for 10 s after the last line (11000 - 1000)");
        ok(t.observe(base+11000,13,64,125,62,899,11985,0,"publish"),"the sign of life after 10 s");
        ok(read(f).endsWith("c=100011 main=13 dir=64 dist=125 bar=62 rtt=899 dest=11985 ln=0 why=publish\n"),"the same values again, new time");
        ok(t.observe(base+12000,0,0,-1,-1,-1,-1,0,"clear:state0"),"a change of the reason is a change");
        ok(!t.observe(base+12500,13,64,100,50,899,11985,0,"publish")&&t.observe(base+13000,13,64,100,50,899,11985,0,"publish"),"the next change after the gap");
        ok(Stage.get(Stage.HMI_TRACE_LINES)==lines+5,"five lines counted");
        ok(allValid(read(f)),"every line is a number line");
        // the clock went back: no waiting for it to catch up
        ok(t.observe(base-5000,13,64,90,45,899,11985,0,"publish"),"the clock went back: written at once");
        ok(!t.observe(base-4500,13,64,80,40,899,11985,0,"publish")&&t.observe(base-4000,13,64,80,40,899,11985,0,"publish"),"and the limits start over from there");
        f.delete();
        // 16 KiB: exactly full is allowed, one byte more restarts the file with R (no rename)
        String first="S z=0\n"+HmiTrace.line(base,UTC,13,64,150,75,900,12000,0,"publish")+"\n";
        StringBuffer fill=new StringBuffer();for(int i=0;i<HmiTrace.LIMIT-first.length();i++)fill.append('x');
        write(f,fill.toString());t=new HmiTrace(f.getPath(),UTC);int resets=Stage.get(Stage.HMI_TRACE_RESETS);
        ok(t.observe(base,13,64,150,75,900,12000,0,"publish")&&f.length()==HmiTrace.LIMIT&&Stage.get(Stage.HMI_TRACE_RESETS)==resets,"exactly 16384 bytes: no restart");
        ok(read(f).endsWith(first),"the line is the last in the file");
        String second=HmiTrace.line(base+1000,UTC,13,64,149,74,900,12000,0,"publish")+"\n";
        ok(t.observe(base+1000,13,64,149,74,900,12000,0,"publish"),"the next line does not fit");
        is("R\n"+second,read(f),"the file was emptied and goes on with the header R (not renamed, no old content)");ok(Stage.get(Stage.HMI_TRACE_RESETS)==resets+1,"counted");
        f.delete();
        fill.append('x');write(f,fill.toString());t=new HmiTrace(f.getPath(),UTC);
        ok(t.observe(base,13,64,150,75,900,12000,0,"publish"),"one byte more");
        is("R\n"+first,read(f),"restarts at once");
        f.delete();
        // a file left by an older run that is already too long
        StringBuffer big=new StringBuffer();for(int i=0;i<30000;i++)big.append('y');write(f,big.toString());t=new HmiTrace(f.getPath(),UTC);
        t.observe(base,1,2,3,4,5,6,0,"publish");ok(f.length()<=HmiTrace.LIMIT&&read(f).startsWith("R\n"),"an old, too long file is restarted");
        f.delete();
        // never longer than 16 KiB over a long run, and every restart starts with R
        t=new HmiTrace(f.getPath(),UTC);long maxLength=0;int restarts=0;long previous=0;
        for(int i=0;i<4000;i++){
            t.observe(base+i*1000L,i%34,(i%4)*64,i*7,i%101,100000-i,2000000-i*3,i%6,i%5==0?"gate":"publish");
            long length=f.length();if(length>maxLength)maxLength=length;
            if(length<previous){restarts++;ok(read(f).startsWith("R\n"),"a restart begins with R");}
            previous=length;
        }
        ok(maxLength<=HmiTrace.LIMIT&&maxLength>HmiTrace.LIMIT-200,"4000 lines: never above 16384 bytes, and filled up to the limit");
        ok(restarts>=3,"restarted several times");
        ok(allValid(read(f)),"all lines valid after the restarts");
        f.delete();
    }

    private static void traceFailure()throws Exception{
        int errors=Stage.get(Stage.HMI_TRACE_ERRORS),guidance=Stage.get(Stage.GUIDANCE_ERRORS);
        HmiTrace t=new HmiTrace("/nonexistent-mst2-dir/trace",UTC);
        ok(!t.observe(1000,0,0,-1,-1,-1,-1,0,"clear:none")&&Stage.get(Stage.HMI_TRACE_ERRORS)==errors+1,"a write that fails is counted, not thrown");
        ok(!t.observe(2000,1,0,-1,-1,-1,-1,0,"publish")&&Stage.get(Stage.HMI_TRACE_ERRORS)==errors+1,"and not tried again for 10 s");
        ok(!t.observe(10999,1,0,-1,-1,-1,-1,0,"publish")&&Stage.get(Stage.HMI_TRACE_ERRORS)==errors+1,"still waiting at 9999 ms");
        ok(!t.observe(11000,1,0,-1,-1,-1,-1,0,"publish")&&Stage.get(Stage.HMI_TRACE_ERRORS)==errors+2,"tried again after 10 s");
        // inside the chain a failing trace never counts as an error of the arrow part
        Fake e=new Fake();ArrowChain c=new ArrowChain(e,new HmiTrace("/nonexistent-mst2-dir/trace",UTC));e.state=live(150);
        for(int i=0;i<50;i++)c.round(i*250L);
        ok(Stage.get(Stage.GUIDANCE_ERRORS)==guidance&&e.sends>0,"a trace that cannot be written does not disturb the arrow part");
    }

    // ---- the chain and its trace together ----
    private static void chainTrace()throws Exception{
        File f=fresh();Fake e=new Fake();ArrowChain c=new ArrowChain(e,new HmiTrace(f.getPath(),UTC));
        Snapshot.Plan plan=new Snapshot.Plan();long t=36000000L;   // 10:00:00
        e.state=live(150);
        // what the ASL thread wrote: a frame from the real plan (street and after names must never reach the file)
        plan.apply(Snapshot.parse(live(150)),false,false,t,new NullSink());e.shown=plan.last();
        c.round(t);
        String text=read(f);
        ok(text.startsWith("S z=0\nc=100000 main=13 dir=192 dist=150 bar=75 rtt=900 dest=12000 ln=0 why=publish\n"),"first line of the chain");
        // the gate shows the road symbol: why=gate
        plan.apply(Snapshot.parse(live(900)),false,false,t+1000,new NullSink());e.shown=plan.last();e.state=live(900);
        c.round(t+1000);ok(read(f).endsWith("c=100001 main=11 dir=0 dist=900 bar=-1 rtt=900 dest=12000 ln=0 why=gate\n"),"gate: the road symbol, no bar");
        // taken back by the relay: the cluster shows nothing
        plan.apply(Snapshot.parse("active=0\nstate=0\n"),false,false,t+2000,new NullSink());e.shown=plan.last();e.shownWhy=ArrowChain.WHY_STATE0;e.state=state(0,false);e.modified++;
        c.round(t+2000);ok(read(f).endsWith("c=100002 main=0 dir=0 dist=-1 bar=-1 rtt=-1 dest=-1 ln=0 why=clear:state0\n"),"cleared: the empty values and the reason");
        // modes: the switch, not connected, the display offer, the factory, idle
        e.files.put(ArrowChain.ARROWS_SWITCH,"0");c.round(t+4000);ok(read(f).endsWith("why=clear:switch\n"),"switch off");
        e.files.put(ArrowChain.ARROWS_SWITCH,"1");e.shown=null;e.shownWhy=ArrowChain.WHY_FACTORY;c.round(t+6000);ok(read(f).endsWith("why=clear:factory\n"),"the factory navigation guides");
        e.disconnected=true;c.round(t+7000);ok(read(f).endsWith("why=clear:disconnect\n"),"CarPlay not connected");
        e.disconnected=false;e.suppressed=true;c.round(t+9000);ok(read(f).endsWith("why=clear:instructions\n"),"the phone draws it itself");
        e.suppressed=false;c.idle(t+10000);ok(read(f).endsWith("why=clear:idle\n"),"the bundle went idle");
        ok(allValid(read(f)),"every line of the chain is a number line");
        // 0.5.3.9: while nothing is published the sign of life comes every 5 minutes only (an idle radio must not push the record of a drive out of the file)
        int before=lines(read(f));
        for(long u=t+10250;u<t+31000;u+=250)c.idle(u);
        ok(lines(read(f))==before,"idle, nothing published: no sign of life in 20 s");
        for(long u=t+31000;u<t+10000+2*HmiTrace.IDLE_HEARTBEAT_MS+1000;u+=1000)c.idle(u);
        ok(lines(read(f))==before+2,"idle: two signs of life in ten minutes");
        // ... while values ARE published the sign of life stays at 10 s
        {File g=fresh();HmiTrace live=new HmiTrace(g.getPath(),UTC);int n0=0;
        for(long u=0;u<=30000;u+=250)if(live.observe(t+u,13,192,150,40,900,12000,0,"publish"))n0++;
        ok(n0==4,"published values: a line at once and one every 10 s");
        // ... and a full file is kept as ".1" before it is emptied: an hour of idle lines after a drive leaves the drive readable
        File old=new File(g.getPath()+HmiTrace.OLD_SUFFIX);old.delete();
        for(int i=0;i<400;i++)live.observe(t+40000+i*1000L,13,192,1000-i,40,900,12000,0,"publish");
        ok(old.isFile()&&old.length()>HmiTrace.LIMIT-200&&old.length()<=HmiTrace.LIMIT&&read(old).indexOf("dist=1000 ")>0,"the full file is kept as .1 with the first lines of the drive");
        ok(read(g).startsWith("R\n")&&g.length()<HmiTrace.LIMIT&&allValid(read(old)),"the new file starts again, the kept one holds number lines only");
        old.delete();g.delete();}
        // selfoff keeps the sign of life, with its reason
        e=new Fake();f.delete();c=new ArrowChain(e,new HmiTrace(f.getPath(),UTC));e.failRead=new IllegalStateException("x");
        for(int i=0;i<6;i++)c.round(t+i*300L);
        ok(read(f).indexOf("why=clear:selfoff\n")>0,"after the self switch-off the trace says so");
        for(long u=t+1000;u<t+2*HmiTrace.IDLE_HEARTBEAT_MS+5000;u+=1000)c.round(u);
        ok(lines(read(f))>=3&&allValid(read(f)),"and goes on with the signs of life");
        f.delete();

        // NO TEXT: whatever the phone sends, the file holds numbers and fixed words only. Streets, destinations, coordinates, signs: a worst case state file.
        e=new Fake();f.delete();c=new ArrowChain(e,new HmiTrace(f.getPath(),UTC));plan=new Snapshot.Plan();
        for(int i=0;i<40;i++){
            String evil="active=1\nstate=1\ntype=2\nangle=90\nlht=0\nroads=-90,0\ndist="+(180-i)+"\nstep=1000\nstreet=Teststrasse 12 Beispielstadt\nafter=Zielweg Nordring\nrtt=900\ndest=12000\neta=1800000000\nmstate=3\njunction=-1\nlanes=0\n";
            e.state=evil;e.modified++;
            Snapshot s=Snapshot.parse(evil);plan.apply(s,false,false,t+i*1000L,new NullSink());e.shown=plan.last();
            c.round(t+i*1000L);
        }
        String all=read(f);
        ok(lines(all)>=30,"a line a second while the numbers change");
        ok(allValid(all)&&all.indexOf("Test")<0&&all.indexOf("Beispiel")<0&&all.indexOf("Ziel")<0&&all.indexOf("Nordring")<0&&all.indexOf("street")<0&&all.indexOf("after")<0,"no street, no destination, no word of the phone in the trace");
        for(int i=0;i<all.length();i++){char ch=all.charAt(i);ok(ch=='\n'||ch==' '||ch=='='||ch==':'||ch=='-'||(ch>='0'&&ch<='9')||(ch>='a'&&ch<='z')||ch=='S'||ch=='R',"only digits, lower case words and the markers S and R: "+(int)ch);}
        f.delete();
    }

    // ---- 0.5.2.19: the yes/no record ----
    private static void flagRecord()throws Exception{
        long t=36000000L;   // 10:00:00
        is("nav=- ps=-1 app=- arg=- st=n sg=n ln=n rs=n cp=- map=-",FlagTrace.marks(null,null,null),"nothing known");
        is("Google_Maps",FlagTrace.app("Google Maps"),"a space becomes _");is("-",FlagTrace.app(""),"no name");is("-",FlagTrace.app(null),"no name at all");
        is("a_b_c_d__e",FlagTrace.app("a=b\nc d\u00e4;e"),"nothing that could break a line");ok(FlagTrace.app("KKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKK").length()==31,"at most 31 characters");
        ok(FlagTrace.FILE.equals("/dev/shmem/mst2-eu-hmi.flags")&&FlagTrace.LIMIT==8192&&FlagTrace.MIN_GAP_MS==1000&&FlagTrace.HEARTBEAT_MS==60000,"file, 8 KiB, 1 s, 60 s");
        // the parser: the two new keys, and a file of an older reader part without them
        Snapshot s=Snapshot.parse(live(150));ok(s.app.equals("")&&s.appGuides==-1,"an older reader part names no app");
        s=Snapshot.parse(live(150)+"app=Google Maps\napprg=1\n");ok(s.app.equals("Google Maps")&&s.appGuides==1&&s.publishable()&&s.distance==150,"app and its word are read, the rest is as before");
        s=Snapshot.parse("active=0\nstate=0\napp=Waze\napprg=0\n");ok(s.app.equals("Waze")&&s.appGuides==0&&!s.active,"also without a route");
        s=Snapshot.parse("active=0\nstate=0\napprg=7\n");ok(s.appGuides==-1,"a word out of range is not known");
        // the chain: a route of an app that guides, handed to the cluster with a street
        File f=fresh();File n=fresh();Fake e=new Fake();ArrowChain c=new ArrowChain(e,new HmiTrace(n.getPath(),UTC)).withFlags(new FlagTrace(f.getPath(),UTC));
        Snapshot.Plan plan=new Snapshot.Plan();
        String evil="active=1\nstate=1\ntype=2\nangle=90\nlht=0\nroads=-90,0\ndist=150\nstep=1000\nstreet=Teststrasse 12 Beispielstadt\nafter=Zielweg Nordring\nrtt=900\ndest=12000\neta=1800000000\nmstate=3\njunction=-1\nlanes=0\napp=Google Maps\napprg=1\n";
        e.state=evil;plan.apply(Snapshot.parse(evil),false,false,t,new NullSink());e.shown=plan.last();
        c.round(t);
        is("c=100000 nav=y ps=1 app=Google_Maps arg=y st=y sg=n ln=n rs=y cp=y map=n\n",read(f),"a route with a street: the first line");
        c.round(t+300);c.round(t+5000);c.round(t+59000);ok(lines(read(f))==1,"nothing changed: no new line within 60 s");
        c.round(t+60000);ok(lines(read(f))==2&&read(f).endsWith("c=100100 nav=y ps=1 app=Google_Maps arg=y st=y sg=n ln=n rs=y cp=y map=n\n"),"the sign of life after 60 s");
        // an app that gives no turn data: a route at the phone, nothing for the cluster
        String silent="active=0\nstate=1\napp=Waze\napprg=0\n";e.state=silent;e.modified++;plan.apply(Snapshot.parse(silent),false,false,t+61000,new NullSink());e.shown=plan.last();e.extra="cp=n map=y";
        c.round(t+61000);ok(read(f).endsWith("c=100101 nav=n ps=1 app=Waze arg=n st=n sg=n ln=n rs=n cp=n map=y\n"),"route at the phone, no turn data: it says which app and that nothing was handed on");
        // the switch off: nothing is read, nothing is claimed
        e.files.put(ArrowChain.ARROWS_SWITCH,"0");c.round(t+63000);ok(read(f).endsWith("c=100103 nav=- ps=-1 app=- arg=- st=n sg=n ln=n rs=n cp=n map=y\n"),"arrows switched off: not known");
        e.files.put(ArrowChain.ARROWS_SWITCH,"1");
        String all=read(f);
        ok(all.indexOf("Test")<0&&all.indexOf("Beispiel")<0&&all.indexOf("Ziel")<0&&all.indexOf("Nordring")<0,"no street and no destination in the record");
        ok(allValid(read(n)),"the number trace beside it is untouched");
        // without the record nothing is written, and a record that cannot be written does not disturb the arrow part
        File g=fresh();e=new Fake();c=new ArrowChain(e,new HmiTrace(g.getPath(),UTC));e.state=live(150);c.round(t);ok(!new File(f.getPath()+".none").exists()&&read(g).length()>0,"a chain without the record writes its number trace only");
        int guidance=Stage.get(Stage.GUIDANCE_ERRORS);e=new Fake();c=new ArrowChain(e,null).withFlags(new FlagTrace("/nonexistent-mst2-dir/flags",UTC));e.state=live(150);
        for(int i=0;i<5;i++)c.round(t+i*2000L);ok(Stage.get(Stage.GUIDANCE_ERRORS)==guidance&&e.sends>0,"a record that cannot be written does not disturb the arrow part");
        // the size limit
        e=new Fake();f.delete();c=new ArrowChain(e,null).withFlags(new FlagTrace(f.getPath(),UTC));long max=0;
        for(int i=0;i<600;i++){e.extra=(i&1)==0?"cp=y map=n":"cp=n map=y";c.idle(t+i*1000L);max=Math.max(max,f.length());}
        ok(max<=FlagTrace.LIMIT&&max>FlagTrace.LIMIT-200&&read(f).startsWith("R\n"),"600 changes: never above 8192 bytes, restarted with R");
        f.delete();n.delete();g.delete();
    }

    private static int lines(String text){int n=0;for(int i=0;i<text.length();i++)if(text.charAt(i)=='\n')n++;return n;}
}
