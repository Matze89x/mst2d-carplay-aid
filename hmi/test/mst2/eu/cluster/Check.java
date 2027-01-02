package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

public final class Check {
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    private static void rejects(String text){try{Snapshot.parse(text);throw new RuntimeException("accepted invalid snapshot");}catch(Exception expected){}}
    public static void main(String[] ignored)throws Exception{
        Snapshot s=Snapshot.parse("active=1\ntype=2\nangle=90\nlht=0\nroads=-90,0\ndist=500\nstep=1000\nstreet=Main St\nrtt=900\ndest=12000\nlanes=1\nlane0=1,2,0,-90,0\n");
        Maneuver m=Maneuver.from(s);ok(s.active&&s.distance==500&&s.lanes.length==1,"snapshot");ok(m.main==13&&m.direction==192,"maneuver mapping");ok(s.lanes[0].getGuidanceInfo()==2,"lane guidance");
        rejects("type=2\n");rejects("active=1\nlanes=1\n");rejects("active=1\nlanes=1\nlane0=1,7,0\n");rejects("active=1\nlanes=1\nlane0=1,2,1001\n");
        ok(Guard.format('O',0,'-').equals("J1 O 00 - 5483\n"),"journal vector O/0");
        ok(Guard.format('T',4,'B').equals("J1 T 04 B 50CF\n"),"journal vector T/4");
        ok(Guard.format('P',1,'-').equals("J1 P 01 - 0423\n"),"journal vector P/1");
        ok(Guard.format('P',250,'-').equals(Guard.format('P',99,'-')),"boots capped at 99");
        Object[] r=Guard.parse("J1 P 02 - 7882\n");
        ok(r!=null&&((Character)r[0]).charValue()=='P'&&((Integer)r[1]).intValue()==2&&((Character)r[2]).charValue()=='-',"journal parse");
        ok(Guard.parse("J1 P 02 - 7883\n")==null,"wrong check value rejected");
        ok(Guard.parse("J1 X 02 - 7882\n")==null,"unknown phase rejected");
        ok(Guard.parse("J1 P 0x - 7882\n")==null,"not a number rejected");
        ok(Guard.parse("J1 P 02 - 7882")==null&&Guard.parse(null)==null,"short or missing rejected");
        Stage.set(Stage.STARTED,1);Stage.inc(Stage.TICKS);Stage.inc(Stage.TICKS);Stage.inc(Stage.MAP_HIDE_SENT);Stage.inc(Stage.NAMES.length+5);Stage.set(-1,5);
        String stage=Stage.render(1234);
        ok(stage.startsWith("# mst2-eu stage v1 hmi t=1234\nbundle_started=1\nreader_rounds=2\n"),"stage file head");
        ok(stage.indexOf("\nmap_hide_sent=1\n")>0&&stage.indexOf("\nmap_switch_available=0\ncarrier_file_ok=0\n")>0&&stage.indexOf("\nvideo_keepalive_bits=0\ninstructions_reads=0\ninstructions_carplay_now=0\ninstructions_clears=0\nboot_confirm_tries=0\nboot_confirm_gave_up=0\nprotection_tripped_seen=0\nstate_fields_ignored=0\n")>0&&stage.endsWith("\nend_held=0\nzoom_calls=0\nzoom_last_steps=0\nzoom_in_count=0\nzoom_out_count=0\nzoom_errors=0\ntrack_changes=0\ntrack_handed=0\ntrack_errors=0\ntrack_resent=0\nzoom_menu=0\n")&&stage.indexOf("\nparade_done=0\nparade_aborts=0\nparade_errors=0\nswitch_off_active=0\nturnto_mode=0\n")>0&&stage.indexOf("\ngates_errors=0\nmap_switch_gate=0\n")>0,"stage file counters");
        ok(stage.indexOf("\nmap_switch_errors=0\nnav_proxy_state=0\n")>0&&stage.indexOf("\nrecovery_state=0\n")>0,"cluster counters follow the map switch counters");
        ok(Stage.NAMES.length==Stage.ZOOM_MENU+1&&Stage.STATE_FIELDS_IGNORED==Stage.PROTECTION_TRIPPED_SEEN+1&&Stage.INSTRUCTIONS_READS==Stage.VIDEO_KEEPALIVE_BITS+1&&Stage.get(Stage.TICKS)==2&&Stage.get(Stage.NAMES.length+5)==0,"stage index range");
        ok(Stage.line(7,"x y").equals("t=7 hmi x y\n"),"stage event line");
        ok(Stage.BOOT_CONFIRM_TRIES==Stage.INSTRUCTIONS_CLEARS+1&&Stage.BOOT_CONFIRM_GAVE_UP==Stage.BOOT_CONFIRM_TRIES+1&&Stage.PROTECTION_TRIPPED_SEEN==Stage.BOOT_CONFIRM_GAVE_UP+1,"the boot protection counters are appended after the old last one");
        ok(Stage.BOOT_CONFIRM_TRIES==85&&Stage.BOOT_CONFIRM_GAVE_UP==86&&Stage.PROTECTION_TRIPPED_SEEN==87,"fixed numbers of the boot protection counters");
        ok("boot_confirm_tries".equals(Stage.NAMES[Stage.BOOT_CONFIRM_TRIES])&&"boot_confirm_gave_up".equals(Stage.NAMES[Stage.BOOT_CONFIRM_GAVE_UP])&&"protection_tripped_seen".equals(Stage.NAMES[Stage.PROTECTION_TRIPPED_SEEN])&&"boot_confirmed".equals(Stage.NAMES[Stage.BOOT_CONFIRMED]),"boot protection names");
        killSwitches();
        confirmSteps();
        confirmSchedule();
        tripVisible();
        stageCounters();
        maneuverTable();
        maneuverOutliers();
        distanceGate();
        parsing();
        freshness();
        planning();
        planStates();
        planStreet();
        planHold();
        gateHardening();
        planClamps();
        planLanes();
        parade();
        System.out.println("HMI MODEL TESTS PASSED");
    }

    // ---- boot protection of the bundle (Guard) ----

    private static void put(File file,String text)throws Exception{
        FileOutputStream out=new FileOutputStream(file);
        try{out.write(text.getBytes("US-ASCII"));}finally{out.close();}
    }
    private static String get(File file)throws Exception{
        byte[] bytes=new byte[(int)file.length()];FileInputStream in=new FileInputStream(file);int used=0;
        try{while(used<bytes.length){int n=in.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{in.close();}
        return new String(bytes,0,used,"US-ASCII");
    }
    private static boolean has(String[] list,String path){for(int i=0;i<list.length;i++)if(list[i].equals(path))return true;return false;}

    /** The kill switch list is the one of the native parts (include/dcc_guard.h, dcc_guard_killed), with the persistent switch. */
    private static void killSwitches()throws Exception{
        ok(Guard.KILL.length==4,"four kill switch files");
        ok(has(Guard.KILL,"/dev/shmem/mst2-eu-disable")&&has(Guard.KILL,"/sdc0/mst2-eu-disable")&&has(Guard.KILL,"/sdc1/mst2-eu-disable"),"RAM and SD kill switches stay");
        ok(has(Guard.KILL,"/persistence/mst2-eu-off")&&"/persistence/mst2-eu-off".equals(Guard.PERSISTENT_OFF),"the persistent kill switch is looked for as well");
        File dir=File.createTempFile("mst2guard","");dir.delete();ok(dir.mkdir(),"test directory");
        try{
            File off=new File(dir,"mst2-eu-off"),other=new File(dir,"mst2-eu-disable");
            String[] paths={other.getPath(),off.getPath()};
            ok(!Guard.anyExists(paths),"no kill file: not killed");
            put(off,"");ok(Guard.anyExists(paths),"the last file of the list is enough");
            ok(off.delete()&&!Guard.anyExists(paths),"file gone: not killed again");
            put(other,"x");ok(Guard.anyExists(paths),"the first file of the list is enough");
            ok(!Guard.anyExists(new String[0])&&!Guard.anyExists(new String[]{dir.getPath()+"/missing/x"}),"empty list or missing directory: not killed");
            other.delete();
        }finally{dir.delete();}
        ok(!new File(Guard.PERSISTENT_OFF).exists()||Guard.killed(),"killed() looks at the persistent file (absent on the build machine)");
    }

    /** What one try to confirm returns: success, "nothing to do" and failure are told apart. */
    private static void confirmSteps()throws Exception{
        File dir=File.createTempFile("mst2guard","");dir.delete();ok(dir.mkdir(),"test directory");
        try{
            File state=new File(dir,"state"),journal=new File(dir,"journal"),nojournal=new File(dir,"nojournal");
            String s=state.getPath(),j=journal.getPath(),n=nojournal.getPath();
            String p2=Guard.format('P',2,'-'),tripped=Guard.format('T',4,'B'),confirmed=Guard.format('O',0,'-');
            put(journal,p2);
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_RETRY&&get(journal).equals(p2),"no verdict of the native parts yet: try again, journal untouched");
            put(state,"0");
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_NOTHING&&get(journal).equals(p2),"the native parts stayed off this boot: nothing to do, journal untouched");
            put(state,"1");put(nojournal,"no usable journal\n");
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_NOTHING&&get(journal).equals(p2),"no journal by design: nothing to do, journal untouched");
            nojournal.delete();
            ok(journal.delete()&&Guard.confirmStep(s,j,n)==Guard.CONFIRM_RETRY&&!journal.exists(),"no journal: try again, never created");
            put(journal,"");
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_RETRY&&get(journal).length()==0,"empty journal (being rewritten): try again");
            put(journal,"J1 P 02 - 7883\n");
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_RETRY&&get(journal).equals("J1 P 02 - 7883\n"),"damaged journal: try again, left alone");
            put(journal,tripped);
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_NOTHING&&get(journal).equals(tripped),"tripped breaker: nothing to do, never confirmed");
            put(journal,confirmed);
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_DONE&&get(journal).equals(confirmed),"already confirmed: done, nothing written");
            put(journal,p2);
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_DONE&&get(journal).equals("J1 O 00 - 5483\n"),"trial phase: confirmed, the journal says O 00 with the check value of the C side");
            put(journal,Guard.format('O',3,'-'));
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_DONE&&get(journal).equals(confirmed),"confirmed phase with open boots: confirmed");
            put(journal,p2);
            if(journal.setReadOnly()&&!journal.canWrite()){
                ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_RETRY&&get(journal).equals(p2),"a failed write is a failure: try again");
            }
        }finally{
            journal0(dir);
            File[] files=dir.listFiles();
            for(int i=0;files!=null&&i<files.length;i++)files[i].delete();
            dir.delete();
        }
        ok(!dir.exists(),"test directory removed");
    }

    /** The journal of the failed write test is read-only: make it deletable again (Windows refuses to delete a read-only file). */
    private static void journal0(File dir){try{new File(dir,"journal").setWritable(true);}catch(Throwable ignored){}}

    /** First try at the tick given, then every 40 ticks, at most 12 tries, no writing after that. */
    private static void confirmSchedule()throws Exception{
        ok(Guard.Confirmation.EVERY_TICKS==40&&Guard.Confirmation.MAX_TRIES==12,"retry every 40 rounds (10 s), at most 12 tries");
        Stage.set(Stage.BOOT_CONFIRMED,0);Stage.set(Stage.BOOT_CONFIRM_TRIES,0);Stage.set(Stage.BOOT_CONFIRM_GAVE_UP,0);
        Guard.Confirmation c=new Guard.Confirmation(480);
        ok(!c.due(1)&&!c.due(479)&&c.due(480),"the first try is due at tick 480, not before");
        int made=0,last=0;
        for(int tick=480;tick<5000;tick++){
            if(c.due(tick)){
                ok(made==0||tick-last==40,"a failed try is repeated exactly 40 rounds later");
                c.result(tick,Guard.CONFIRM_RETRY);made++;last=tick;
            }
        }
        ok(made==12&&c.tries()==12&&last==480+11*40,"12 tries in all, the last one at tick 920");
        ok(c.ended()&&c.gaveUp()&&!c.due(last+40)&&!c.due(100000),"after the 12th failed try it gave up and never tries again");
        ok(Stage.get(Stage.BOOT_CONFIRM_TRIES)==12&&Stage.get(Stage.BOOT_CONFIRM_GAVE_UP)==1&&Stage.get(Stage.BOOT_CONFIRMED)==0,"counters: 12 tries, gave up, not confirmed");
        c.result(last+40,Guard.CONFIRM_DONE);
        ok(c.tries()==12&&Stage.get(Stage.BOOT_CONFIRMED)==0,"a result after the end changes nothing");

        // success at the third try
        Stage.set(Stage.BOOT_CONFIRM_TRIES,0);Stage.set(Stage.BOOT_CONFIRM_GAVE_UP,0);
        c=new Guard.Confirmation(480);
        c.result(480,Guard.CONFIRM_RETRY);
        ok(!c.due(519)&&c.due(520),"the second try is due 40 rounds after the first");
        c.result(520,Guard.CONFIRM_RETRY);
        ok(!c.due(559)&&c.due(560),"the third try is due 40 rounds after the second");
        c.result(560,Guard.CONFIRM_DONE);
        ok(c.ended()&&!c.gaveUp()&&!c.due(600)&&c.tries()==3,"success ends the tries");
        ok(Stage.get(Stage.BOOT_CONFIRMED)==1&&Stage.get(Stage.BOOT_CONFIRM_TRIES)==3&&Stage.get(Stage.BOOT_CONFIRM_GAVE_UP)==0,"counters: confirmed after 3 tries, not given up");

        // a try that comes late (ticks missed) is still made, and the next one counts from it
        Stage.set(Stage.BOOT_CONFIRMED,0);Stage.set(Stage.BOOT_CONFIRM_TRIES,0);
        c=new Guard.Confirmation(480);
        ok(c.due(700),"a late tick still makes the first try (>= and not ==)");
        c.result(700,Guard.CONFIRM_RETRY);
        ok(!c.due(739)&&c.due(740),"the next try counts from the late one");

        // "nothing to do" is no failure: one try, no repetition, no giving up
        Stage.set(Stage.BOOT_CONFIRM_TRIES,0);Stage.set(Stage.BOOT_CONFIRM_GAVE_UP,0);
        c=new Guard.Confirmation(480);
        c.result(480,Guard.CONFIRM_NOTHING);
        ok(c.ended()&&!c.gaveUp()&&!c.due(520)&&!c.due(10000)&&c.tries()==1,"nothing to do: not repeated, not counted as giving up");
        ok(Stage.get(Stage.BOOT_CONFIRMED)==0&&Stage.get(Stage.BOOT_CONFIRM_TRIES)==1&&Stage.get(Stage.BOOT_CONFIRM_GAVE_UP)==0,"counters: one try, nothing else");
        Stage.set(Stage.BOOT_CONFIRM_TRIES,0);
    }

    /** A tripped breaker (journal phase T) is told once with the fixed words of the native parts. */
    private static void tripVisible()throws Exception{
        ok(Guard.TRIP_EVENT.equals("PROTECTION TRIPPED: boot-loop breaker, all parts off"),"the trip line has the words of the native parts");
        ok(Stage.line(5,Guard.TRIP_EVENT).equals("t=5 hmi PROTECTION TRIPPED: boot-loop breaker, all parts off\n"),"the trip line in the event log format");
        ok(Guard.isTripped(Guard.format('T',4,'B'))&&Guard.isTripped("J1 T 04 B 50CF\n"),"phase T is tripped");
        ok(!Guard.isTripped(Guard.format('P',2,'-'))&&!Guard.isTripped(Guard.format('O',0,'-'))&&!Guard.isTripped(null)&&!Guard.isTripped("J1 T 04 B 50CE\n")&&!Guard.isTripped("J1 T 04 B 50CF"),"phases P and O, a missing, damaged or short record are not tripped");
        Stage.set(Stage.PROTECTION_TRIPPED_SEEN,0);
        ok(!Guard.reportTrip(Guard.format('O',0,'-'))&&!Guard.reportTrip((String)null)&&Stage.get(Stage.PROTECTION_TRIPPED_SEEN)==0,"no trip line while the journal does not say tripped");
        ok(Guard.reportTrip(Guard.format('T',4,'B'))&&Stage.get(Stage.PROTECTION_TRIPPED_SEEN)==1,"phase T: the line is written");
        ok(!Guard.reportTrip(Guard.format('T',4,'B'))&&!Guard.reportTrip(Guard.format('T',5,'B')),"and only once, however often it is asked");
        Stage.set(Stage.PROTECTION_TRIPPED_SEEN,0);
    }

    // ------------------------------------------------------------------------------------------------------------------------------------------------
    // native cluster arrows: table, gate, state file, plan, parade (all synthetic data: test street names, test numbers)
    // ------------------------------------------------------------------------------------------------------------------------------------------------

    /** Records the stock calls in the order they are made. */
    private static final class Rec implements Snapshot.Sink {
        final StringBuffer log=new StringBuffer();
        public void maneuverRow(int main,int direction,String sides){log.append("row(").append(main).append(',').append(direction).append(',').append(sides.length()).append(") ");}
        public void distanceToNextManeuver(int distance,boolean barOn,int bar){log.append("dist(").append(distance).append(',').append(barOn).append(',').append(bar).append(") ");}
        public void turnToInfo(String street,String sign){log.append("street(").append(street).append(sign.length()>0?"/"+sign:"").append(") ");}
        public void remainingTime(long seconds){log.append("rtt(").append(seconds).append(") ");}
        public void remainingTimeUnknown(){log.append("rttUnknown ");}
        public void distanceToDestination(int meters){log.append("dest(").append(meters).append(") ");}
        public void laneGuidance(LaneData[] lanes,boolean on){log.append("lanes(").append(lanes.length).append(',').append(on).append(") ");}
        public void routeState(int value){log.append("state(").append(value).append(") ");}
        String take(){String text=log.toString().trim();log.setLength(0);return text;}
    }
    private static final String EMPTY_FRAME="row(0,0,0) dist(-1,false,0) street() rttUnknown dest(-1) lanes(0,false) state(0)";

    private static String route(int state,int type,int angle,boolean lht,int dist,String street,String after,long rtt,int dest,String laneBlock){
        return "active=1\nstate="+state+"\ntype="+type+"\nangle="+angle+"\nlht="+(lht?1:0)+"\nroads=-90,0\ndist="+dist+"\nstep=1000\nstreet="+street+"\nafter="+after+"\nrtt="+rtt+"\ndest="+dest+"\neta=-1\nmstate=3\njunction=-1\n"+laneBlock;
    }
    private static Snapshot snap(int state,int type,int angle,boolean lht,int dist,String street,String after,long rtt,int dest)throws Exception{return Snapshot.parse(route(state,type,angle,lht,dist,street,after,rtt,dest,"lanes=0\n"));}
    private static Snapshot said(String say,String after)throws Exception{return Snapshot.parse(route(1,2,90,false,100,"Teststrasse",after,900,12000,"say="+say+"\nlanes=0\n"));}
    private static Snapshot snap(int type,int dist)throws Exception{return snap(1,type,1000,false,dist,"Teststrasse","",900,12000);}
    private static void is(String expected,String actual,String message){if(!expected.equals(actual))throw new RuntimeException(message+": expected <"+expected+"> got <"+actual+">");}

    private static void stageCounters(){
        for(int i=0;i<Stage.NAMES.length;i++){ok(Stage.NAMES[i]!=null&&Stage.NAMES[i].length()>0,"stage name "+i);for(int j=0;j<i;j++)ok(!Stage.NAMES[i].equals(Stage.NAMES[j]),"stage name unique "+Stage.NAMES[i]);}
        ok(NowPlaying.titleAgain(true,true,true)&&!NowPlaying.titleAgain(false,true,true)&&!NowPlaying.titleAgain(true,false,true)&&!NowPlaying.titleAgain(true,true,false),"the title goes out again only after a source change, while our text is used and CarPlay plays");
        ok(NowPlaying.keepAlive(3,true,true,true)&&NowPlaying.keepAlive(0,true,true,true)&&!NowPlaying.keepAlive(1,true,true,true)&&!NowPlaying.keepAlive(2,true,true,true)&&!NowPlaying.keepAlive(3,false,true,true)&&!NowPlaying.keepAlive(3,true,false,true)&&!NowPlaying.keepAlive(3,true,true,false),"0.5.3.18: the title is repeated every third round, only while our text is used, CarPlay plays and a title is known");
        ok(Stage.STATE_FIELDS_IGNORED==88&&Stage.PARADE_ERRORS==104&&Stage.SWITCH_OFF_ACTIVE==105&&Stage.END_HELD==120&&Stage.ZOOM_CALLS==121&&Stage.ZOOM_ERRORS==125&&Stage.TRACK_CHANGES==126&&Stage.TRACK_ERRORS==128&&Stage.TRACK_RESENT==129&&Stage.ZOOM_MENU==130&&Stage.NAMES.length==131&&"track_handed".equals(Stage.NAMES[Stage.TRACK_HANDED]),"the new counters are appended after number 87, nothing before them moved");
        ok("switch_off_active".equals(Stage.NAMES[Stage.SWITCH_OFF_ACTIVE])&&"turnto_mode".equals(Stage.NAMES[Stage.TURNTO_MODE])&&"clears_state0".equals(Stage.NAMES[Stage.CLEARS_STATE0])&&"clears_silence".equals(Stage.NAMES[Stage.CLEARS_SILENCE])
            &&"clears_switch".equals(Stage.NAMES[Stage.CLEARS_SWITCH])&&"clears_instructions".equals(Stage.NAMES[Stage.CLEARS_INSTRUCTIONS])&&"clears_disconnect".equals(Stage.NAMES[Stage.CLEARS_DISCONNECT])&&"clears_other".equals(Stage.NAMES[Stage.CLEARS_OTHER])
            &&"guidance_errors".equals(Stage.NAMES[Stage.GUIDANCE_ERRORS])&&"guidance_selfoff".equals(Stage.NAMES[Stage.GUIDANCE_SELFOFF])&&"arrows_sent".equals(Stage.NAMES[Stage.ARROWS_SENT])&&"values_clamped".equals(Stage.NAMES[Stage.VALUES_CLAMPED])
            &&"hmi_trace_lines".equals(Stage.NAMES[Stage.HMI_TRACE_LINES])&&"hmi_trace_resets".equals(Stage.NAMES[Stage.HMI_TRACE_RESETS])&&"hmi_trace_errors".equals(Stage.NAMES[Stage.HMI_TRACE_ERRORS])&&"end_held".equals(Stage.NAMES[Stage.END_HELD]),"names of the arrow chain counters");
        ok("guidance_hidden".equals(Stage.NAMES[Stage.GUIDANCE_HIDDEN])&&"rtt_invalidated".equals(Stage.NAMES[Stage.RTT_INVALIDATED])&&"street_fallback_used".equals(Stage.NAMES[Stage.STREET_FALLBACK_USED])&&"maneuver_unmapped".equals(Stage.NAMES[Stage.MANEUVER_UNMAPPED])&&"publish_unchanged_skipped".equals(Stage.NAMES[Stage.PUBLISH_UNCHANGED_SKIPPED])&&"parade_runs".equals(Stage.NAMES[Stage.PARADE_RUNS])&&"parade_step_now".equals(Stage.NAMES[Stage.PARADE_STEP_NOW]),"names of the new counters");
    }

    /** Every row of the table as a fixture: type -> main element and direction (right-hand traffic, exit angle unknown), then the side rules. */
    private static void maneuverTable(){
        // {type, main, direction}: the rows of the source (ouyangno54 MIT, table 2 with the v19.10 amendments), types 28..46 are checked below
        int[][] rows={{0,11,0},{1,13,64},{2,13,192},{3,11,0},{4,25,64},{5,11,0},{6,21,0},{7,21,0},{8,15,192},{9,20,0},{10,2,0},{11,2,0},{12,2,0},{13,19,64},{14,19,192},
            {15,11,0},{16,11,0},{17,11,0},{18,25,64},{19,25,64},{20,13,64},{21,13,192},{22,16,64},{23,15,192},{24,2,64},{25,2,192},{26,25,64},{27,2,0},
            {47,13,64},{48,13,192},{49,19,64},{50,19,192},{51,19,0},{52,19,64},{53,19,192}};
        for(int i=0;i<rows.length;i++){
            Maneuver m=Maneuver.from(rows[i][0],1000,false);
            ok(m!=null&&m.main==rows[i][1]&&m.direction==rows[i][2],"table row "+rows[i][0]);
        }
        // roundabout exits 1..19 (types 28..46): the symbol of the traffic side, the direction from the exit number when the phone gave no angle
        for(int type=28;type<=46;type++){
            Maneuver m=Maneuver.from(type,1000,false);int number=type-27;
            int direction=number==1?192:number==2?0:number==3?64:128;
            ok(m!=null&&m.main==21&&m.direction==direction,"roundabout exit "+number+" right-hand traffic");
            Maneuver l=Maneuver.from(type,1000,true);int mirrored=number==1?64:number==2?0:number==3?192:128;
            ok(l!=null&&l.main==22&&l.direction==mirrored,"roundabout exit "+number+" left-hand traffic");
        }
        // side rules
        ok(Maneuver.from(4,1000,true).direction==192&&Maneuver.from(4,1000,true).main==25,"u-turn towards the kerb side of left-hand traffic");
        ok(Maneuver.from(18,1000,true).direction==192&&Maneuver.from(19,1000,true).direction==192&&Maneuver.from(26,1000,true).direction==192,"all u-turn types follow the driving side");
        ok(Maneuver.from(6,90,false).main==21&&Maneuver.from(6,90,false).direction==192,"roundabout with an exit angle: direction from the angle (right)");
        ok(Maneuver.from(6,-90,false).direction==64&&Maneuver.from(6,0,false).direction==0&&Maneuver.from(6,180,false).direction==128,"roundabout exit angle left, straight, back");
        ok(Maneuver.from(6,45,true).main==22&&Maneuver.from(6,45,true).direction==224,"left-hand traffic roundabout symbol, 45 degrees = two steps");
        ok(Maneuver.from(8,60,false).main==15&&Maneuver.from(8,60,false).direction==192,"off-ramp, angle to the right: exit right");
        ok(Maneuver.from(8,-60,false).main==16&&Maneuver.from(8,-60,false).direction==64,"off-ramp, angle to the left: exit left");
        ok(Maneuver.from(8,1000,true).main==16&&Maneuver.from(8,0,true).main==16&&Maneuver.from(8,1000,false).main==15,"off-ramp without a usable angle: the driving side");
        ok(Maneuver.from(9,30,false).main==20&&Maneuver.from(9,30,false).direction==192&&Maneuver.from(9,-30,false).direction==64&&Maneuver.from(9,0,false).direction==0&&Maneuver.from(9,1000,false).direction==0,"on-ramp: fork 3, side from the angle");
        ok(Maneuver.from(22,1000,false).main==16&&Maneuver.from(22,1000,false).direction==64&&Maneuver.from(23,-90,false).main==15,"highway off-ramps ignore the angle");
        ok(Maneuver.from(2,-90,false).main==13&&Maneuver.from(2,-90,false).direction==192&&Maneuver.from(1,90,false).direction==64,"turns follow the type, not the angle");
        // only elements the source proved drawn (2 11 12 13 15 16 19 20 21 22 25), never the blank ones (3 4 10 14 17 18), for every type, side and angle
        int[] drawn={2,11,12,13,15,16,19,20,21,22,25};int[] angles={1000,-180,-90,-1,0,1,90,180};
        for(int type=0;type<=53;type++)for(int a=0;a<angles.length;a++)for(int lht=0;lht<2;lht++){
            Maneuver m=Maneuver.from(type,angles[a],lht==1);boolean found=false;
            for(int d=0;m!=null&&d<drawn.length;d++)if(drawn[d]==m.main)found=true;
            ok(m!=null&&found,"type "+type+" only uses a drawn element");
            ok(m.direction>=0&&m.direction<=255&&(m.direction&15)==0,"direction byte of type "+type);
        }
        // the old table is gone: the element numbers of the two ways are not the same (type 4 was a turn symbol there)
        ok(Maneuver.from(4,1000,false).main!=Maneuver.TURN,"u-turn is the u-turn symbol");
    }

    private static void maneuverOutliers()throws Exception{
        ok(Maneuver.from(-1,1000,false)==null&&Maneuver.from(54,1000,false)==null&&Maneuver.from(1000,0,false)==null&&Maneuver.from(-1000,0,true)==null&&Maneuver.from(Integer.MIN_VALUE,0,false)==null&&Maneuver.from(Integer.MAX_VALUE,0,false)==null,"unknown type: no arrow");
        ok(Maneuver.from(s("-1"))==null&&Maneuver.from(s("54"))==null&&Maneuver.from(s("2"))!=null,"snapshot without or with an unknown type: no arrow");
        ok(Maneuver.from(2,181,false).direction==192&&Maneuver.from(2,-1000,false).main==13&&Maneuver.from(8,181,false).main==15&&Maneuver.from(8,-181,true).main==16,"an angle outside -180..180 counts as unknown, never as a side");
        ok(Maneuver.direction(0)==0&&Maneuver.direction(90)==192&&Maneuver.direction(-90)==64&&Maneuver.direction(180)==128&&Maneuver.direction(-180)==128&&Maneuver.direction(22)==240&&Maneuver.direction(-22)==16,"direction quantization");
        // the direction byte at every border between two steps of 22.5 degrees (11.25, 33.75, ... 168.75 degrees), pinned as literals {angle, byte}: the whole degrees right below and
        // above each border, both signs, and the exact steps 0, 45, 90, 135 and 180. A positive angle (to the right) counts the byte down from 256, a negative one (to the left) up from 0.
        int[][] pins={{0,0},{11,0},{12,240},{33,240},{34,224},{45,224},{56,224},{57,208},{78,208},{79,192},{90,192},{101,192},{102,176},{123,176},{124,160},{135,160},{146,160},{147,144},{168,144},{169,128},{180,128},
            {-11,0},{-12,16},{-33,16},{-34,32},{-45,32},{-56,32},{-57,48},{-78,48},{-79,64},{-90,64},{-101,64},{-102,80},{-123,80},{-124,96},{-135,96},{-146,96},{-147,112},{-168,112},{-169,128},{-180,128}};
        for(int i=0;i<pins.length;i++)ok(Maneuver.direction(pins[i][0])==pins[i][1],"direction of "+pins[i][0]+" degrees is "+pins[i][1]+" (got "+Maneuver.direction(pins[i][0])+")");
        // every whole angle -180..180 lands on a multiple of 16 inside 0..255, and the byte of an angle and of its mirror image are each other's complement (a step to the left is a step to the right with the sign changed)
        for(int a=-180;a<=180;a++){int d=Maneuver.direction(a),m=Maneuver.direction(-a);ok(d>=0&&d<=255&&(d&15)==0&&((d+m)&255)==0,"direction byte of "+a+" degrees");}
        ok(Maneuver.known(-180)&&Maneuver.known(180)&&Maneuver.known(0)&&!Maneuver.known(181)&&!Maneuver.known(1000)&&!Maneuver.known(-181),"known angle");
        ok(Maneuver.keepsSides(13)&&Maneuver.keepsSides(15)&&Maneuver.keepsSides(16)&&Maneuver.keepsSides(21)&&Maneuver.keepsSides(22)&&!Maneuver.keepsSides(11)&&!Maneuver.keepsSides(2)&&!Maneuver.keepsSides(19)&&!Maneuver.keepsSides(20)&&!Maneuver.keepsSides(25)&&!Maneuver.keepsSides(0),"side streets only where the stock keeps them");
        Snapshot withRoads=Snapshot.parse("active=1\nstate=1\ntype=2\nangle=90\nroads=-90,0,90,1000,400\n");
        ok(Maneuver.sides(withRoads).length()==2,"side streets: own angle and unknown angles are left out");
        StringBuffer many=new StringBuffer("active=1\nstate=1\nroads=");for(int i=0;i<16;i++){if(i>0)many.append(',');many.append(i*10-70);}many.append("\n");
        ok(Maneuver.sides(Snapshot.parse(many.toString())).length()==16,"sixteen side streets fit");
        // the cap of the string (a state parsed from a file never reaches it: the parser takes 16 roads at most; only a list built by hand does)
        Snapshot absurd=new Snapshot();absurd.roads=new int[40];for(int i=0;i<absurd.roads.length;i++)absurd.roads[i]=i*5-100;
        ok(Maneuver.sides(absurd).length()==17,"an absurd list of 40 side streets is cut at 17 characters");
        absurd.roads=new int[17];for(int i=0;i<17;i++)absurd.roads[i]=i*10-80;ok(Maneuver.sides(absurd).length()==17,"17 side streets fit");
        absurd.roads=new int[16];for(int i=0;i<16;i++)absurd.roads[i]=i*10-80;ok(Maneuver.sides(absurd).length()==16,"16 side streets stay 16");
    }
    private static Snapshot s(String type)throws Exception{Snapshot x=new Snapshot();x.type=Integer.parseInt(type);return x;}

    private static void distanceGate()throws Exception{
        ok(Maneuver.barPercent(0)==0&&Maneuver.barPercent(-5)==0&&Maneuver.barPercent(100)==50&&Maneuver.barPercent(150)==75&&Maneuver.barPercent(200)==100&&Maneuver.barPercent(201)==100&&Maneuver.barPercent(5000)==100&&Maneuver.barPercent(1)==0&&Maneuver.barPercent(2)==1,"bar: 200 m = full");
        ok(!Maneuver.barAllowed(12)&&Maneuver.barAllowed(13)&&Maneuver.barAllowed(27)&&!Maneuver.barAllowed(28)&&!Maneuver.barAllowed(2)&&!Maneuver.barAllowed(11)&&!Maneuver.barAllowed(0),"bar only on the turn symbols 13..27");
        for(int type=0;type<=53;type++){boolean free=type==0||type==3||type==5||type==10||type==11||type==15||type==16||type==17||type==27;ok(Maneuver.Gate.gated(type)==!free,"gated type "+type);}
        // city: 200 m
        Maneuver.Gate g=new Maneuver.Gate();
        ok(g.far(2,800,900,12000,0)&&g.far(2,201,900,12000,100)&&!g.far(2,200,900,12000,200)&&!g.far(2,50,900,12000,300),"city: the symbol appears at 200 m");
        ok(g.top()==Maneuver.Gate.CITY_M&&!g.fast()&&!g.slow(),"city band");
        // motorway by the average speed of the rest of the route: 12000 m in 600 s = 72 km/h is not enough, 15000 m in 600 s = 90 km/h is
        g=new Maneuver.Gate();ok(g.far(2,300,600,12000,0)&&!g.fast(),"72 km/h average: still the city band");
        g=new Maneuver.Gate();ok(!g.far(2,300,600,15000,0)&&g.fast()&&g.top()==Maneuver.Gate.HIGHWAY_M&&g.far(2,501,600,15000,100)&&!g.far(2,500,600,15000,200),"90 km/h average: 500 m");
        // hysteresis: stays fast down to 65 km/h, a new route at 70 km/h is not fast
        g=new Maneuver.Gate();g.far(2,900,600,15000,0);ok(g.fast(),"fast on");g.far(2,890,600,11640,1000);ok(g.fast(),"69.8 km/h: hysteresis keeps fast");g.far(2,880,600,10000,2000);ok(!g.fast(),"60 km/h: fast off");
        g=new Maneuver.Gate();g.far(2,900,600,11640,0);ok(!g.fast(),"69.8 km/h from the start is not fast");
        // the band only widens inside a step, and a new step starts when the distance jumps up
        g=new Maneuver.Gate();g.far(2,900,600,15000,0);ok(g.top()==500,"widened to 500");
        ok(!g.far(2,450,600,6000,1000)&&g.top()==500,"the speed estimate falls, the lit symbol stays");
        g.far(2,1500,600,6000,2000);ok(g.top()==200&&g.far(2,450,600,6000,3000),"a jump of 150 m up starts the next step: back to 200 m");
        g=new Maneuver.Gate();g.far(2,900,600,15000,0);g.far(2,1049,600,6000,1000);ok(g.top()==500,"a rise of less than 150 m is no new step");
        // ramps
        g=new Maneuver.Gate();ok(!g.far(8,500,-1,-1,0),"off-ramp: 500 m");g=new Maneuver.Gate();ok(g.far(8,501,-1,-1,0),"off-ramp: not at 501 m");
        g=new Maneuver.Gate();ok(!g.far(22,500,-1,-1,0)&&!new Maneuver.Gate().far(23,500,-1,-1,0)&&new Maneuver.Gate().far(22,501,-1,-1,0)&&new Maneuver.Gate().far(23,501,-1,-1,0),"highway off-ramps: 500 m");
        g=new Maneuver.Gate();ok(!g.far(9,200,600,15000,0),"on-ramp: 200 m even at motorway speed");g=new Maneuver.Gate();ok(g.far(9,201,600,15000,0),"on-ramp: not at 201 m");
        // no gate for the types that are no turn
        g=new Maneuver.Gate();ok(!g.far(11,9000,-1,-1,0)&&!g.far(3,9000,-1,-1,0)&&!g.far(0,9000,-1,-1,0)&&!g.far(5,9000,-1,-1,0),"types without a gate show their symbol at any distance");
        ok(!g.far(2,-1,900,12000,0),"unknown distance: not far (nothing to compare)");
        // slow approach: standing or crawling lifts the band to 400 m
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,0);g.far(2,998,-1,-1,3000);ok(!g.slow(),"3 s, 2 m: too short to call it a stop");
        g.far(2,997,-1,-1,5000);ok(g.slow(),"5 s without moving 5 m: slow");
        ok(g.far(2,401,-1,-1,5500)&&!g.far(2,400,-1,-1,5600)&&g.top()==400,"slow band 400 m");
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,0);g.far(2,998,-1,-1,3000);g.far(2,997,-1,-1,5000);ok(g.slow(),"slow again");
        g.far(2,980,-1,-1,6000);g.far(2,950,-1,-1,8000);ok(!g.slow(),"47 m in 3 s = 56 km/h: not slow any more");
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,0);g.far(2,990,-1,-1,4000);ok(g.slow(),"10 m in 4 s = 9 km/h: slow");
        g=new Maneuver.Gate();g.far(2,2000,-1,-1,0);g.far(2,1000,-1,-1,4000);ok(!g.slow(),"250 m/s is a jump of the distance, not a speed");
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,5000);g.far(2,990,-1,-1,1000);ok(!g.slow(),"the clock going back resets the measurement");
        g.reset();ok(g.top()==0&&!g.slow()&&!g.fast(),"reset");
    }

    private static void parsing()throws Exception{
        // an old file (before the contract of the new keys) stays readable; its state is derived from "active"
        Snapshot s=Snapshot.parse("active=1\ntype=2\nangle=90\nlht=0\nroads=-90,0\ndist=500\nstep=1000\nstreet=Teststrasse\nrtt=900\ndest=12000\nlanes=1\nlane0=1,2,0,-90,0\n");
        ok(s.active&&s.state==1&&s.publishable()&&s.after.length()==0&&s.eta==-1&&s.maneuverState==-1&&s.junction==-1&&s.ignored==0&&s.fromFile&&s.road.equals("Teststrasse"),"old active file");
        s=Snapshot.parse("active=0\n");ok(!s.active&&s.state==0&&!s.publishable()&&s.type==-1&&s.angle==1000&&s.lanes.length==0,"old inactive file");
        // the file of the relay of this version
        s=Snapshot.parse("active=1\nstate=5\ntype=13\nangle=-40\nlht=1\nroads=-90,0,40\ndist=320\nstep=900\nstreet=Teststrasse\nafter=Beispielweg\nrtt=1200\ndest=15000\neta=1800000000\nmstate=3\njunction=1\nlanes=0\n");
        ok(s.state==5&&s.type==13&&s.angle==-40&&s.leftHand&&s.distance==320&&s.step==900&&s.after.equals("Beispielweg")&&s.remaining==1200&&s.destination==15000&&s.eta==1800000000L&&s.maneuverState==3&&s.junction==1&&s.roads.length==3&&s.ignored==0&&s.publishable(),"new file");
        s=Snapshot.parse("active=0\nstate=2\n");ok(!s.active&&s.state==2&&!s.publishable(),"state of an inactive file is read but never published");
        s=Snapshot.parse("active=1\nstate=2\n");ok(s.state==2&&s.publishable(),"arrived is publishable");
        for(int st=0;st<=6;st++){s=Snapshot.parse("active=1\nstate="+st+"\n");ok(s.state==st&&s.publishable()==(st==0||st==1||st==2||st==5),"state "+st+" publishable only as 0 (held), 1, 2, 5");}
        // tolerant: a value outside its range takes the default of the key and is counted, the rest of the file is used
        s=Snapshot.parse("active=1\nstate=9\ntype=99\nangle=5000\nlht=7\ndist=-5\nrtt=abc\ndest=x\nstep=-3\nmstate=999\njunction=5\neta=-9\nroads=1,x\nlanes=0\n");
        ok(s.active&&s.state==-1&&s.type==-1&&s.angle==1000&&!s.leftHand&&s.distance==-1&&s.remaining==-1&&s.destination==-1&&s.step==0&&s.maneuverState==-1&&s.junction==-1&&s.eta==-1&&s.roads.length==0&&s.ignored==12&&!s.publishable(),"values out of range take the defaults");
        s=Snapshot.parse("active=1\nstate=1\ntype=2\nangle=90\nrtt=bad\nlanes=0\n");ok(s.type==2&&s.angle==90&&s.remaining==-1&&s.ignored==1,"one bad value does not reject the rest");
        s=Snapshot.parse("active=1\nstate=1\nstreet=Test\u0001strasse\nafter=Beispielweg\nlanes=0\n");ok(s.road.length()==0&&s.after.equals("Beispielweg")&&s.ignored==1,"a control character voids that text only");
        StringBuffer longText=new StringBuffer("active=1\nstate=1\nstreet=");for(int i=0;i<200;i++)longText.append('x');longText.append("\n");
        ok(Snapshot.parse(longText.toString()).road.length()==120,"street cut at 120");
        s=Snapshot.parse("foo=bar\nactive=0\nfuture=1\n");ok(!s.active&&s.ignored==0,"unknown keys are skipped");
        s=Snapshot.parse("active=0");ok(!s.active,"an inactive file without a final newline is fine (one short line)");
        s=Snapshot.parse("active=1\nstate=1\nrtt=-1\ndest=-1\nlanes=0\n");ok(s.remaining==-1&&s.destination==-1,"unknown remaining time and distance");
        s=Snapshot.parse("active=1\nstate=1\nrtt=0\ndest=-1\nlanes=0\n");ok(s.remaining==0&&s.destination==-1,"rtt 0 is read as it is (the plan decides it is unknown)");
        // strict: what can only come from a torn write
        rejects("");rejects("state=1\ntype=2\n");rejects("active=2\n");rejects("active=x\n");rejects("active=1\nstate=1\ntype=2");rejects("active=1\nstate=1\nlanes=2\nlane0=0,1,0\n");
        rejects("active=1\nstate=1\nlanes=9\n");rejects("active=1\nstate=1\nlanes=1\nlane0=1,2,0\nlane0=1,2,0\n");rejects("active=1\nstate=1\nlanes=1\nlane0=1,3,0\n");rejects("active=1\nstate=1\nlanes=1\nlane0=-1,1,0\n");
        // lanes for the 0..2 status, up to 8 rows, in the order of the key (the index inside a row is another thing)
        StringBuffer six=new StringBuffer("active=1\nstate=1\nlanes=6\n");
        for(int i=0;i<6;i++)six.append("lane").append(i).append('=').append(5-i).append(',').append(i%3).append(",0,").append(i*30-90).append("\n");
        s=Snapshot.parse(six.toString());ok(s.lanes.length==6,"six lanes");
        for(int i=0;i<6;i++)ok(s.lanes[i].getGuidanceInfo()==(i%3)||s.lanes[i].getLaneDirection()==255,"lane "+i+" guidance by its status");
        ok(Snapshot.STALE_MS==60000,"stale after 60 s");
        ok(!Snapshot.stale(true,5501,0)&&!Snapshot.stale(true,60000,0)&&Snapshot.stale(true,60001,0)&&!Snapshot.stale(false,999999,0)&&!Snapshot.stale(true,0,5000),"stale: only an active state, only after 60 s, the clock going back is no stale");
    }

    /** The file watch: an active state that does not change must not vanish after 5.5 s. */
    private static void freshness(){
        Snapshot.Watch w=new Snapshot.Watch();String text="active=1\nstate=1\nlanes=0\n";
        ok(w.tick(text,100,0)==Snapshot.Watch.PARSE,"first read is parsed");w.parsed(text,true,0);
        for(long t=250;t<=5500;t+=250){int a=w.tick(text,100,t);ok(a==Snapshot.Watch.NOTHING||a==Snapshot.Watch.REFRESH,"an unchanged active state is kept at "+t);if(a==Snapshot.Watch.REFRESH)w.refreshed(t);}
        ok(w.tick(text,100,5750)!=Snapshot.Watch.STALE&&w.tick(text,100,30000)!=Snapshot.Watch.STALE&&w.tick(text,100,59999)!=Snapshot.Watch.STALE&&w.tick(text,100,60000)!=Snapshot.Watch.STALE,"not gone before 60 s");
        ok(w.tick(text,100,60001)==Snapshot.Watch.STALE&&!w.active(),"gone after 60 s without a sign of life");
        ok(w.tick(text,100,60250)==Snapshot.Watch.NOTHING&&w.tick(text,100,90000)==Snapshot.Watch.NOTHING,"and it does not come back by itself (no blinking)");
        ok(w.tick(text,101,91000)==Snapshot.Watch.PARSE,"a new modification time with equal text is the relay writing again");
        w.parsed(text,true,91000);
        // a modification time is a sign of life
        w=new Snapshot.Watch();w.tick(text,5,0);w.parsed(text,true,0);
        for(long t=10000;t<=200000;t+=10000){int a=w.tick(text,(int)(t/10000)+5,t);ok(a!=Snapshot.Watch.STALE&&a!=Snapshot.Watch.PARSE,"rewritten file stays alive at "+t);if(a==Snapshot.Watch.REFRESH)w.refreshed(t);}
        // refresh every second
        w=new Snapshot.Watch();w.tick(text,5,0);w.parsed(text,true,0);
        ok(w.tick(text,5,999)==Snapshot.Watch.NOTHING&&w.tick(text,5,1000)==Snapshot.Watch.REFRESH,"refresh after 1 s");w.refreshed(1000);ok(w.tick(text,5,1500)==Snapshot.Watch.NOTHING&&w.tick(text,5,2000)==Snapshot.Watch.REFRESH,"and again");
        // inactive files are not refreshed and never stale
        w=new Snapshot.Watch();String off="active=0\n";w.tick(off,5,0);w.parsed(off,false,0);
        ok(w.tick(off,5,5000)==Snapshot.Watch.NOTHING&&w.tick(off,5,500000)==Snapshot.Watch.NOTHING,"an inactive file does nothing");
        ok(w.tick(text,6,500250)==Snapshot.Watch.PARSE,"a changed text is parsed");
        // a failing read
        w=new Snapshot.Watch();w.tick(text,5,0);w.parsed(text,true,0);
        ok(!w.failed(30000)&&w.failed(60001)&&!w.active()&&w.tick(text,5,60250)==Snapshot.Watch.PARSE,"failed reads: taken back after 60 s, the next good read is parsed");
        w.reset();ok(!w.active()&&w.tick(text,5,0)==Snapshot.Watch.PARSE,"reset");
    }

    private static void planning()throws Exception{
        Rec r=new Rec();Snapshot.Plan p=new Snapshot.Plan();
        // 1. far from the maneuver: the road symbol, the numbers of the phone, the property last
        Snapshot far=Snapshot.parse(route(1,2,90,false,500,"Teststrasse","",900,12000,"lanes=1\nlane0=1,2,0,-90,0\n"));
        ok(p.apply(far,false,false,1000,r)==Snapshot.Plan.WRITTEN,"first frame is written");
        is("row(11,0,0) dist(500,false,0) street(Teststrasse) rtt(900) dest(12000) lanes(1,true) state(1)",r.take(),"far frame and the order of the calls");
        // 2. nothing twice inside one second, the refresh after it
        int skipped=Stage.get(Stage.PUBLISH_UNCHANGED_SKIPPED);
        ok(p.apply(far,false,false,1500,r)==Snapshot.Plan.UNCHANGED&&r.take().length()==0&&Stage.get(Stage.PUBLISH_UNCHANGED_SKIPPED)==skipped+1,"unchanged: not written, counted");
        ok(p.apply(far,false,false,1899,r)==Snapshot.Plan.UNCHANGED&&r.take().length()==0,"still inside the second (less 100 ms of thread jitter)");
        ok(p.apply(far,false,false,2000,r)==Snapshot.Plan.WRITTEN&&r.take().startsWith("row(11,0,0) dist(500,false,0)"),"the 1 s refresh is written again");
        ok(p.apply(far,false,false,1000,r)==Snapshot.Plan.WRITTEN,"the clock going back writes (no stuck frame)");r.take();
        // 3. near: the arrow, the bar, the side streets
        Snapshot near=Snapshot.parse(route(1,2,90,false,150,"Teststrasse","",900,12000,"lanes=1\nlane0=1,2,0,-90,0\n"));
        ok(p.apply(near,false,false,3000,r)==Snapshot.Plan.WRITTEN,"near frame");
        is("row(13,192,2) dist(150,true,75) street(Teststrasse) rtt(900) dest(12000) lanes(1,true) state(1)",r.take(),"near frame: arrow right, bar 75 percent, two side streets");
        // 4. reroute: the last frame stays, until the relay says "not active"
        int held=Stage.get(Stage.REROUTE_HELD);
        Snapshot re=Snapshot.parse(route(5,-1,1000,false,-1,"","",-1,-1,"lanes=0\n"));
        ok(p.apply(re,false,false,3500,r)==Snapshot.Plan.UNCHANGED&&r.take().length()==0,"reroute: nothing new inside the second");
        ok(p.apply(re,false,false,4100,r)==Snapshot.Plan.WRITTEN,"reroute: the held frame is refreshed");
        is("row(13,192,2) dist(150,true,75) street(Teststrasse) rtt(900) dest(12000) lanes(1,true) state(1)",r.take(),"reroute holds the last arrow and its numbers");
        ok(Stage.get(Stage.REROUTE_HELD)==held+2,"reroute counter");
        Snapshot gone=Snapshot.parse("active=0\nstate=0\n");int hidden=Stage.get(Stage.GUIDANCE_HIDDEN);
        ok(p.apply(gone,false,false,6000,r)==Snapshot.Plan.CLEARED,"not active: taken back");is(EMPTY_FRAME,r.take(),"the empty values, the property last");
        ok(Stage.get(Stage.GUIDANCE_HIDDEN)==hidden+1&&!p.written(),"hidden counted");
        ok(p.apply(gone,false,false,7000,r)==Snapshot.Plan.SKIPPED_EMPTY&&r.take().length()==0,"and nothing is written again for an empty state");
        // 5. rerouting without anything shown before: nothing to hold
        p=new Snapshot.Plan();ok(p.apply(re,false,false,0,r)==Snapshot.Plan.NO_HOLD&&r.take().length()==0&&!p.written(),"reroute without a drawn arrow writes nothing");
        // 6. the destination reached
        Snapshot arrived=Snapshot.parse(route(2,-1,1000,false,-1,"Teststrasse","",0,0,"lanes=0\n"));int shown=Stage.get(Stage.ARRIVAL_SHOWN);
        ok(p.apply(arrived,false,false,100,r)==Snapshot.Plan.WRITTEN,"arrived");is("row(2,0,0) dist(-1,false,0) street(Teststrasse) rtt(0) dest(0) lanes(0,false) state(1)",r.take(),"arrival presentation");ok(Stage.get(Stage.ARRIVAL_SHOWN)==shown+1,"arrival counted");
        // 7. states that draw no arrow
        for(int st=3;st<=6;st++)if(st!=5){
            p=new Snapshot.Plan();Snapshot x=Snapshot.parse(route(st,2,90,false,100,"Teststrasse","",900,12000,"lanes=0\n"));
            ok(p.apply(x,false,false,0,r)==Snapshot.Plan.SKIPPED_EMPTY&&r.take().length()==0,"state "+st+" writes nothing when nothing was shown");
            p.apply(snap(1,2,90,false,100,"Teststrasse","",900,12000),false,false,100,r);r.take();
            ok(p.apply(x,false,false,200,r)==Snapshot.Plan.CLEARED,"state "+st+" takes back what was shown");is(EMPTY_FRAME,r.take(),"state "+st+" empty values");
        }
        // 8. unknown type: no arrow (the empty row), the distance is still shown
        p=new Snapshot.Plan();int unmapped=Stage.get(Stage.MANEUVER_UNMAPPED);
        p.apply(snap(1,-1,1000,false,300,"Teststrasse","",900,12000),false,false,0,r);
        is("row(0,0,0) dist(300,false,0) street(Teststrasse) rtt(900) dest(12000) lanes(0,false) state(1)",r.take(),"unknown type: no arrow");ok(Stage.get(Stage.MANEUVER_UNMAPPED)==unmapped+1,"unmapped counted");
        // 9. old file without a state key
        p=new Snapshot.Plan();p.apply(Snapshot.parse("active=1\ntype=1\nangle=-90\ndist=100\nstreet=Teststrasse\nrtt=60\ndest=900\nlanes=0\n"),false,false,0,r);
        is("row(13,64,0) dist(100,true,50) street(Teststrasse) rtt(60) dest(900) lanes(0,false) state(1)",r.take(),"old file: the arrow of the table, left turn");
        // 10. elements without the bar or the side streets
        p=new Snapshot.Plan();p.apply(snap(1,11,1000,false,100,"Teststrasse","",900,12000),false,false,0,r);is("row(2,0,0) dist(100,false,0) street(Teststrasse) rtt(900) dest(12000) lanes(0,false) state(1)",r.take(),"flag: no bar, no side streets");
        p=new Snapshot.Plan();p.apply(snap(1,13,1000,false,100,"Teststrasse","",900,12000),false,false,0,r);is("row(19,64,0) dist(100,true,50) street(Teststrasse) rtt(900) dest(12000) lanes(0,false) state(1)",r.take(),"fork: bar, no side streets");
        p=new Snapshot.Plan();p.apply(snap(1,2,90,false,0,"Teststrasse","",900,12000),false,false,0,r);is("row(13,192,2) dist(0,false,0) street(Teststrasse) rtt(900) dest(12000) lanes(0,false) state(1)",r.take(),"distance 0: bar off");
        // 11. the remaining time
        p=new Snapshot.Plan();int invalid=Stage.get(Stage.RTT_INVALIDATED);
        p.apply(snap(1,2,90,false,100,"Teststrasse","",-1,-1),false,false,0,r);ok(r.take().indexOf(" rttUnknown ")>0&&Stage.get(Stage.RTT_INVALIDATED)==invalid+1,"rtt -1: invalid, never RTT(-1)");
        p.apply(snap(1,2,90,false,100,"Teststrasse","",0,-1),false,false,2000,r);String t=r.take();ok(t.indexOf(" rttUnknown ")>0&&t.indexOf("rtt(")<0,"rtt 0 without a known distance is unknown");
        p.apply(snap(1,2,90,false,100,"Teststrasse","",0,300),false,false,4000,r);t=r.take();ok(t.indexOf(" rtt(0) ")>0&&t.indexOf("rttUnknown")<0,"rtt 0 with a known distance is a real 0:00");
        p.apply(snap(1,2,90,false,100,"Teststrasse","",3600,300),false,false,6000,r);ok(r.take().indexOf(" rtt(3600) ")>0,"a normal time");
        // 12. nothing written while the phone draws its own guidance, or while the factory navigation guides
        p=new Snapshot.Plan();ok(p.apply(far,true,false,0,r)==Snapshot.Plan.SUPPRESSED&&r.take().length()==0&&!p.written(),"suppressed: nothing active is written");
        ok(p.apply(far,false,false,100,r)==Snapshot.Plan.WRITTEN,"and when it ends the frame is written");r.take();
        ok(p.apply(gone,true,false,200,r)==Snapshot.Plan.CLEARED&&r.take().equals(EMPTY_FRAME),"suppressed: the empty values still pass");
        p=new Snapshot.Plan();int yielded=Stage.get(Stage.PUBLISH_YIELDED_FACTORY);
        ok(p.apply(far,false,true,0,r)==Snapshot.Plan.YIELDED&&r.take().length()==0&&Stage.get(Stage.PUBLISH_YIELDED_FACTORY)==yielded+1,"the factory navigation guides: nothing is written, counted");
        ok(p.apply(gone,false,true,100,r)==Snapshot.Plan.YIELDED&&r.take().length()==0&&Stage.get(Stage.PUBLISH_YIELDED_FACTORY)==yielded+1,"an empty state during the factory guidance does not take its values away and is not counted");
        p.apply(far,false,false,200,r);r.take();
        ok(p.apply(far,false,true,300,r)==Snapshot.Plan.YIELDED&&!p.written()&&p.last()==null,"the factory navigation starts: our memory is dropped");
        ok(p.apply(gone,false,false,400,r)==Snapshot.Plan.SKIPPED_EMPTY&&r.take().length()==0,"so nothing of the factory navigation is wiped afterwards");
        ok(p.apply(far,false,false,500,r)==Snapshot.Plan.WRITTEN,"and the phone guidance comes back at once when the factory navigation ends");r.take();
        // 13. the interface of the stock writes: eight calls, no property 731
        java.lang.reflect.Method[] methods=Snapshot.Sink.class.getMethods();
        ok(methods.length==8,"eight stock writes");
        for(int i=0;i<methods.length;i++)ok(!methods[i].getName().equals("laneSetup")&&methods[i].getName().indexOf("731")<0,"no write of property 731");
    }

    private static void planStates()throws Exception{
        // every state in a row (the plan is reused): the arrow only in state 1; state 0 (kept active by the relay) and 5 hold what is shown, nothing when nothing is;
        // 2 draws the arrival; 3, 4, 6 and a state out of range draw nothing and take back what was shown (once)
        Snapshot.Plan p=new Snapshot.Plan();Rec r=new Rec();
        for(int st=0;st<=7;st++){
            Snapshot x=Snapshot.parse("active=1\nstate="+st+"\ntype=2\nangle=90\ndist=100\nstreet=Teststrasse\nrtt=60\ndest=900\nlanes=0\n");
            int result=p.apply(x,false,false,st*100,r);String log=r.take();
            if(st==0)ok(result==Snapshot.Plan.NO_HOLD&&log.length()==0,"state 0 with nothing shown writes nothing");
            else if(st==1)ok(result==Snapshot.Plan.WRITTEN&&log.startsWith("row(13,192"),"state 1 draws the arrow");
            else if(st==2)ok(result==Snapshot.Plan.WRITTEN&&log.startsWith("row(2,0,0)"),"state 2 draws the arrival");
            else if(st==3)ok(result==Snapshot.Plan.CLEARED&&log.equals(EMPTY_FRAME),"state 3 takes back what was shown");
            else if(st==5)ok(result==Snapshot.Plan.NO_HOLD&&log.length()==0,"state 5 with nothing shown holds nothing");
            else ok(result==Snapshot.Plan.SKIPPED_EMPTY&&log.length()==0,"state "+st+" draws nothing");
            ok(log.indexOf("row(13")<0||st==1,"no arrow in state "+st);
        }
        // the property is always the last call
        p=new Snapshot.Plan();p.apply(snap(1,2,90,false,100,"Teststrasse","",900,12000),false,false,0,r);ok(r.take().endsWith("state(1)"),"state(1) last");
        p.apply(Snapshot.parse("active=0\n"),false,false,10,r);ok(r.take().endsWith("state(0)"),"state(0) last");
        // after a clear the same frame is written again at once (no dedupe across a clear)
        p.apply(snap(1,2,90,false,100,"Teststrasse","",900,12000),false,false,20,r);ok(r.take().startsWith("row(13,192"),"written again after a clear");
        // a state that changes only its lanes is written
        p=new Snapshot.Plan();p.apply(Snapshot.parse(route(1,2,90,false,100,"Teststrasse","",900,12000,"lanes=1\nlane0=0,1,0\n")),false,false,0,r);r.take();
        ok(p.apply(Snapshot.parse(route(1,2,90,false,100,"Teststrasse","",900,12000,"lanes=1\nlane0=0,2,0\n")),false,false,10,r)==Snapshot.Plan.WRITTEN,"another lane status is written at once");r.take();
        ok(p.apply(Snapshot.parse(route(1,2,90,false,100,"Teststrasse","",900,12000,"lanes=1\nlane0=0,2,0\n")),false,false,20,r)==Snapshot.Plan.UNCHANGED,"the same lane block is not");
    }

    private static void planStreet()throws Exception{
        // DEFAULT: the street the maneuver leads into (after), else the current street, else the last one shown (30 s)
        Snapshot.Plan p=new Snapshot.Plan();Rec r=new Rec();int used=Stage.get(Stage.STREET_FALLBACK_USED);
        ok(!p.currentFirst,"the default is the street after the maneuver");
        p.apply(snap(1,2,90,false,100,"Teststrasse","Beispielweg",900,12000),false,false,0,r);ok(r.take().indexOf("street(Beispielweg)")>0&&Stage.get(Stage.STREET_FALLBACK_USED)==used,"default: the street the maneuver leads into");
        p.apply(snap(1,2,90,false,100,"Teststrasse","",900,12000),false,false,1000,r);ok(r.take().indexOf("street(Teststrasse)")>0&&Stage.get(Stage.STREET_FALLBACK_USED)==used+1,"no street after: the current street, counted");
        p.apply(snap(1,2,90,false,100,"Teststrasse","",900,12000),false,false,2000,r);r.take();ok(Stage.get(Stage.STREET_FALLBACK_USED)==used+1,"counted once per switch, not per frame");
        p.apply(snap(1,2,90,false,100,"","",900,12000),false,false,3000,r);ok(r.take().indexOf("street(Teststrasse)")>0&&Stage.get(Stage.STREET_FALLBACK_USED)==used+2,"neither: the last street shown, counted");
        p.apply(snap(1,2,90,false,100,"Teststrasse","Neuweg",900,12000),false,false,4000,r);ok(r.take().indexOf("street(Neuweg)")>0,"the street after wins again");
        // a short silence keeps the memory, a long one forgets it
        p.apply(Snapshot.parse("active=0\nstate=0\n"),false,false,5000,r);r.take();
        p.apply(snap(1,2,90,false,100,"","",900,12000),false,false,34999,r);ok(r.take().indexOf("street(Neuweg)")>0,"within 30 s of the clear the street is remembered");
        p.apply(Snapshot.parse("active=0\nstate=0\n"),false,false,40000,r);r.take();
        p.apply(snap(1,2,90,false,100,"","",900,12000),false,false,70001,r);ok(r.take().indexOf("street() ")>0,"after 30 s nothing is remembered: an empty line");
        p=new Snapshot.Plan();p.apply(snap(1,2,90,false,100,"","Beispielweg",900,12000),false,false,0,r);ok(r.take().indexOf("street(Beispielweg)")>0,"only the street after is known");
        p=new Snapshot.Plan();p.apply(snap(1,2,90,false,100,"","",900,12000),false,false,0,r);ok(r.take().indexOf("street() ")>0,"nothing known: an empty line");
        // arrival keeps the street line, too
        p=new Snapshot.Plan();p.apply(snap(1,2,90,false,100,"Teststrasse","",900,12000),false,false,0,r);r.take();
        p.apply(Snapshot.parse(route(2,-1,1000,false,-1,"","",0,0,"lanes=0\n")),false,false,1000,r);ok(r.take().indexOf("street(Teststrasse)")>0,"arrival: the last street");

        // AID2: the whole instruction of the phone (say)
        p=new Snapshot.Plan();ok(p.fullText,"whole instruction by default");
        p.apply(said("kierunek: Beispielweg","Beispielweg"),false,false,0,r);ok(r.take().indexOf("street(kierunek: Beispielweg) ")>0,"the instruction instead of the street it names");
        p.apply(said("W prawo","Beispielweg"),false,false,1000,r);ok(r.take().indexOf("street(W prawo, Beispielweg) ")>0,"the street behind an instruction that does not name it");
        p.apply(said("W prawo",""),false,false,2000,r);ok(r.take().indexOf("street(W prawo) ")>0,"only the instruction is known");
        p.apply(snap(1,2,90,false,100,"","",900,12000),false,false,3000,r);ok(r.take().indexOf("street(Teststrasse) ")>0,"no text at all: the last street, never the old instruction");
        p.apply(said("Beispiel","Beispielweg"),false,false,4000,r);ok(r.take().indexOf("street(Beispielweg) ")>0,"an instruction that says less than the street");
        p.fullText=false;p.apply(said("kierunek: Neuweg","Neuweg"),false,false,5000,r);ok(r.take().indexOf("street(Neuweg) ")>0,"switched off: the street");
        p.fullText=true;p.currentFirst=true;p.apply(said("kierunek: Neuweg","Neuweg"),false,false,6000,r);ok(r.take().indexOf("street(Teststrasse) ")>0,"current street first wins");
        String longText="Na rondzie zjed\u017a trzecim zjazdem w kierunku: ulica Ksi\u0119cia J\u00f3zefa Poniatowskiego i \u015ar\u00f3dmie\u015bcie",cut=Snapshot.Plan.fit(longText);
        ok(cut.endsWith("...")&&cut.getBytes("UTF-8").length<=76&&cut.getBytes("UTF-8").length>60&&longText.startsWith(cut.substring(0,cut.length()-3))&&longText.charAt(cut.length()-3)==' ',"a long text is cut at a word: "+cut);
        StringBuffer row=new StringBuffer();for(int i=0;i<76;i++)row.append('x');ok(Snapshot.Plan.fit(row.toString()).length()==76,"76 bytes fit");
        row.append('x');ok(Snapshot.Plan.fit(row.toString()).equals(row.substring(0,73)+"..."),"77 bytes without a blank");
        row.setLength(0);for(int i=0;i<30;i++)row.append("\ud83d\ude00");ok(Snapshot.Plan.fit(row.toString()).getBytes("UTF-8").length==75,"no half character");
        // long texts: the parts in turn in the same line
        String turn="Skr\u0119\u0107 w prawo w kierunku: ulica Ksi\u0119cia J\u00f3zefa Poniatowskiego";
        p=new Snapshot.Plan();ok(p.lines=='a',"parts in turn by default");
        String[] parts=Snapshot.Plan.split(turn);
        ok(parts.length==3&&(parts[0]+" "+parts[1]+" "+parts[2]).equals(turn),"parts: "+java.util.Arrays.asList(parts));
        for(int i=0;i<parts.length;i++)ok(parts[i].length()<=28&&parts[i].length()>=12,"no part is too long or a stump: "+parts[i]);
        long t=100000;
        for(int i=0;i<13;i++){p.apply(said(turn,""),false,false,t+i*1000,r);String now=r.take();ok(now.indexOf("street("+parts[i/3%3]+") ")>0,"second "+i+": "+now);}
        p.apply(said("W prawo","Neuweg"),false,false,t+13000,r);ok(r.take().indexOf("street(W prawo, Neuweg) ")>0,"a short text stays as it is");
        p.apply(said(turn,""),false,false,t+14000,r);ok(r.take().indexOf("street("+parts[0]+") ")>0,"a new text starts with its first part");
        p.apply(said(turn,""),false,false,t-5000,r);ok(r.take().indexOf("street("+parts[0]+") ")>0,"clock set back");
        // two calls inside one second: the same part is not written twice, the next part is written at once
        p=new Snapshot.Plan();p.apply(said(turn,""),false,false,t,r);r.take();
        ok(p.apply(said(turn,""),false,false,t+300,r)==Snapshot.Plan.UNCHANGED,"same part, not written again");
        ok(p.apply(said(turn,""),false,false,t+3000,r)==Snapshot.Plan.WRITTEN&&r.take().indexOf("street("+parts[1]+") ")>0,"next part");
        parts=Snapshot.Plan.split("kierunek: Modrakowa, Szpitalna");ok(parts.length==2&&parts[0].equals("kierunek: Modrakowa")&&parts[1].equals("Szpitalna"),"comma at the cut goes: "+java.util.Arrays.asList(parts));
        ok(Snapshot.Plan.split("").length==1&&Snapshot.Plan.split("")[0].equals("")&&Snapshot.Plan.split("  ").length==1,"empty text");
        row.setLength(0);for(int i=0;i<40;i++)row.append('x');ok(Snapshot.Plan.split(row.toString()).length==1&&Snapshot.Plan.split(row.toString())[0].equals(row.toString()),"one long word");
        parts=Snapshot.Plan.split(row+" Neuweg");ok(parts.length==2&&parts[0].equals(row.toString())&&parts[1].equals("Neuweg"),"a long word and a short one");
        row.setLength(0);for(int i=0;i<30;i++)row.append("Beispiel ");parts=Snapshot.Plan.split(row.toString());ok(parts.length==4&&parts[3].endsWith("..."),"at most four parts");
        for(int i=0;i<parts.length;i++)ok(parts[i].getBytes("UTF-8").length<=76,"a part fits into the message");
        p=new Snapshot.Plan();p.lines='e';p.apply(said(turn,""),false,false,0,r);ok(r.take().indexOf("street("+turn+") ")>0,"one line: the whole text");
        p.apply(said(longText,""),false,false,1000,r);ok(r.take().indexOf("street("+cut+") ")>0,"one line: cut to what the message holds");

        // SWITCH currentFirst: the current street, else the street after, else the last one
        p=new Snapshot.Plan();p.currentFirst=true;used=Stage.get(Stage.STREET_FALLBACK_USED);
        p.apply(snap(1,2,90,false,100,"Teststrasse","Beispielweg",900,12000),false,false,0,r);ok(r.take().indexOf("street(Teststrasse)")>0&&Stage.get(Stage.STREET_FALLBACK_USED)==used,"current first: the current street");
        p.apply(snap(1,2,90,false,100,"","Beispielweg",900,12000),false,false,1000,r);ok(r.take().indexOf("street(Beispielweg)")>0&&Stage.get(Stage.STREET_FALLBACK_USED)==used+1,"current first, no current street: the street after, counted");
        p.apply(snap(1,2,90,false,100,"","",900,12000),false,false,2000,r);ok(r.take().indexOf("street(Beispielweg)")>0&&Stage.get(Stage.STREET_FALLBACK_USED)==used+2,"current first, nothing: the last one shown");
        p.apply(snap(1,2,90,false,100,"Neuweg","Beispielweg",900,12000),false,false,3000,r);ok(r.take().indexOf("street(Neuweg)")>0,"the real current street wins again");
        // the rule can change while a route is shown, the next frame follows (the memory is the last line that was shown)
        p.currentFirst=false;p.apply(snap(1,2,90,false,100,"Neuweg","Beispielweg",900,12000),false,false,4000,r);ok(r.take().indexOf("street(Beispielweg)")>0,"switched to the default: the street after");
        p.currentFirst=true;p.apply(snap(1,2,90,false,100,"Neuweg","Beispielweg",900,12000),false,false,5000,r);ok(r.take().indexOf("street(Neuweg)")>0,"and back");
    }

    /** The state 0 hold, the reroute hold, the arrival and 1 -> 0 -> 1: no flicker (nothing is written between), and what ends them. */
    private static void planHold()throws Exception{
        Snapshot.Plan p=new Snapshot.Plan();Rec r=new Rec();
        Snapshot arrow=snap(1,2,90,false,100,"Teststrasse","",900,12000);
        Snapshot zero=Snapshot.parse(route(0,-1,1000,false,-1,"","",-1,-1,"lanes=0\n"));   // active=1 state=0: the relay still keeps it (its 3 s hold)
        Snapshot gone=Snapshot.parse("active=0\nstate=0\n");
        ok(zero.active&&zero.publishable(),"state 0 while the relay keeps it active is publishable (held)");ok(!gone.publishable(),"state 0 not active is not");
        p.apply(arrow,false,false,0,r);String shown=r.take();
        int held=Stage.get(Stage.END_HELD);
        ok(p.apply(zero,false,false,100,r)==Snapshot.Plan.UNCHANGED&&r.take().length()==0,"1 -> 0: nothing is written inside the second");
        ok(Stage.get(Stage.END_HELD)==held+1,"the hold counted");
        ok(p.apply(zero,false,false,1100,r)==Snapshot.Plan.WRITTEN,"the hold is refreshed like any frame");is(shown,r.take(),"state 0 holds the same arrow and numbers, no empty value written");
        ok(p.apply(arrow,false,false,1200,r)==Snapshot.Plan.UNCHANGED&&r.take().length()==0,"0 -> 1 inside the hold: nothing changes at all, no flicker");
        // the relay ends the hold: now it is taken back
        p.apply(zero,false,false,2000,r);r.take();
        ok(p.apply(gone,false,false,3000,r)==Snapshot.Plan.CLEARED&&r.take().equals(EMPTY_FRAME),"the relay says not active: taken back");
        ok(p.apply(zero,false,false,3100,r)==Snapshot.Plan.NO_HOLD&&r.take().length()==0&&!p.written(),"a state 0 that is still active after the clear holds nothing");
        // 1 -> 5 -> 0 -> 1: the same frame all the way
        p=new Snapshot.Plan();p.apply(arrow,false,false,0,r);shown=r.take();
        Snapshot re=Snapshot.parse(route(5,-1,1000,false,-1,"","",-1,-1,"lanes=0\n"));
        p.apply(re,false,false,1000,r);is(shown,r.take(),"5 holds the arrow");p.apply(zero,false,false,2000,r);is(shown,r.take(),"then 0 holds the same arrow");
        p.apply(arrow,false,false,3000,r);is(shown,r.take(),"then 1 writes the same frame again (refresh), no empty value in between");
        // a new maneuver after the hold is written at once
        p.apply(zero,false,false,3500,r);r.take();
        ok(p.apply(snap(1,13,-90,false,60,"Teststrasse","",900,11900),false,false,3600,r)==Snapshot.Plan.WRITTEN&&r.take().startsWith("row(19,64"),"0 -> 1 with another maneuver: the new frame");
        // 1 -> 2 -> 0: the flag is what is held, not the old arrow
        p=new Snapshot.Plan();p.apply(arrow,false,false,0,r);r.take();
        Snapshot arrived=Snapshot.parse(route(2,-1,1000,false,-1,"Teststrasse","",0,0,"lanes=0\n"));
        p.apply(arrived,false,false,1000,r);String flag=r.take();ok(flag.startsWith("row(2,0,0)"),"arrival: the flag");
        p.apply(zero,false,false,2100,r);is(flag,r.take(),"after the arrival state 0 holds the flag, not the old arrow");
        p.apply(re,false,false,3200,r);is(flag,r.take(),"state 5 after the arrival holds the flag as well");
        // 1 -> 3 -> 1: the phone calculates again: taken back, drawn again (that is a real change, not a flicker of the hold)
        p=new Snapshot.Plan();p.apply(arrow,false,false,0,r);r.take();
        Snapshot calc=Snapshot.parse(route(3,-1,1000,false,-1,"","",-1,-1,"lanes=0\n"));
        ok(p.apply(calc,false,false,100,r)==Snapshot.Plan.CLEARED,"state 3: taken back");r.take();
        ok(p.apply(arrow,false,false,200,r)==Snapshot.Plan.WRITTEN&&r.take().startsWith("row(13,192"),"and drawn again at once with state 1");
        // the factory navigation takes over during a hold: the memory of the hold goes
        p=new Snapshot.Plan();p.apply(arrow,false,false,0,r);r.take();
        ok(p.apply(zero,false,true,100,r)==Snapshot.Plan.YIELDED&&p.last()==null,"the factory navigation starts: the hold is dropped");
        ok(p.apply(zero,false,false,200,r)==Snapshot.Plan.NO_HOLD&&r.take().length()==0,"after it nothing old is held again");
        // the "gated" mark follows the frame, also when the numbers are the same (type 3 is the road symbol of its own, type 2 far away is the same symbol by the gate)
        p=new Snapshot.Plan();p.apply(snap(1,3,0,false,500,"Teststrasse","",900,12000),false,false,0,r);ok(p.last()!=null&&!p.last().gated,"type 3: the road symbol, not gated");r.take();
        p.apply(snap(1,2,90,false,500,"Teststrasse","",900,12000),false,false,100,r);ok(p.last().gated&&r.take().startsWith("row(11,0,0)"),"type 2 at 500 m: the same symbol by the gate, written again and marked");
        p.apply(snap(1,3,0,false,500,"Teststrasse","",900,12000),false,false,200,r);ok(!p.last().gated,"and back");r.take();
        // 0.5.2.13: the menu rows "Turn arrow" and "Straight-ahead arrow"
        {Maneuver.Gate g2=new Maneuver.Gate();g2.factor=2;ok(g2.far(2,401,900,12000,0)&&!g2.far(2,400,900,12000,100),"earlier, city: the symbol appears at 400 m");
        g2=new Maneuver.Gate();g2.factor=2;ok(g2.far(8,1001,900,12000,0)&&!g2.far(8,1000,900,12000,100),"earlier, off-ramp: at 1000 m");
        g2=new Maneuver.Gate();g2.always=true;ok(!g2.far(2,120000,9000,300000,0)&&!g2.far(8,50000,900,120000,100),"always: the next maneuver at any distance");
        g2=new Maneuver.Gate();ok(g2.far(2,201,900,12000,0)&&!g2.far(2,200,900,12000,100),"standard is as before");
        p=new Snapshot.Plan();p.turnWhen='n';p.apply(snap(1,2,90,false,120000,"Teststrasse","",9000,300000),false,false,0,r);ok(!p.last().gated&&r.take().startsWith("row(13,"),"always: the turn arrow 120 km before");
        p=new Snapshot.Plan();p.turnWhen='e';p.apply(snap(1,2,90,false,400,"Teststrasse","",900,12000),false,false,0,r);ok(!p.last().gated&&r.take().startsWith("row(13,"),"earlier: the turn arrow at 400 m");
        p=new Snapshot.Plan();p.apply(snap(1,2,90,false,120000,"Teststrasse","",9000,300000),false,false,0,r);ok(r.take().startsWith("row(11,0,0) dist(120000,"),"straight-ahead arrow always: as before");
        p=new Snapshot.Plan();p.followM=0;p.apply(snap(1,2,90,false,900,"Teststrasse","",900,12000),false,false,0,r);String none=r.take();
        ok(none.startsWith("row(0,0,0) dist(-1,false,0) street(Teststrasse)")&&none.indexOf("rtt(900)")>0&&none.indexOf("state(1)")>0&&p.last().gated,"never: the empty row, no distance, street and time stay");
        p.apply(snap(1,2,90,false,200,"Teststrasse","",880,11300),false,false,1000,r);ok(r.take().startsWith("row(13,"),"never: the turn arrow comes in its band");
        p=new Snapshot.Plan();p.followM=3000;p.apply(snap(1,2,90,false,3001,"Teststrasse","",900,12000),false,false,0,r);ok(r.take().startsWith("row(0,0,0) dist(-1,"),"from 3 km: nothing at 3001 m");
        p.apply(snap(1,2,90,false,3000,"Teststrasse","",900,12000),false,false,1000,r);ok(r.take().startsWith("row(11,0,0) dist(3000,"),"from 3 km: the road symbol at 3000 m");
        p=new Snapshot.Plan();p.followM=0;p.apply(snap(1,3,0,false,9000,"Teststrasse","",900,12000),false,false,0,r);ok(r.take().startsWith("row(11,0,0) dist(9000,"),"a road symbol of the phone itself is not hidden");
        ok(ArrowChain.turnWhen(null)=='s'&&ArrowChain.turnWhen("std\n")=='s'&&ArrowChain.turnWhen("early\n")=='e'&&ArrowChain.turnWhen("next")=='n'&&ArrowChain.turnWhen("x")=='s',"turn arrow: the file is read by its first letter");
        ok(ArrowChain.followMetres(null)==-1&&ArrowChain.followMetres("always")==-1&&ArrowChain.followMetres("5km")==5000&&ArrowChain.followMetres("3km")==3000&&ArrowChain.followMetres("1km")==1000&&ArrowChain.followMetres("never")==0&&ArrowChain.followMetres("?")==-1,"straight-ahead arrow: the file is read by its first letter");}
        // a parade symbol is no frame to hold
        p=new Snapshot.Plan();p.apply(arrow,false,false,0,r);r.take();p.parade(13,64,"#13 L",false,100,r);r.take();
        ok(p.apply(zero,false,false,200,r)==Snapshot.Plan.NO_HOLD&&r.take().length()==0,"state 0 does not bring the old arrow back over a parade symbol");
        // a state out of range is "unknown": never drawn, never held
        Snapshot odd=Snapshot.parse("active=1\nstate=9\ntype=2\nangle=90\ndist=100\nlanes=0\n");
        ok(odd.state==-1&&!odd.publishable()&&odd.ignored==1,"a state out of range is unknown (-1) and not publishable");
        p=new Snapshot.Plan();p.apply(arrow,false,false,0,r);r.take();ok(p.apply(odd,false,false,100,r)==Snapshot.Plan.CLEARED,"an unknown state takes back what was shown");
    }

    /** The distance gate against the extremes: no division by zero, no wrap-around, negative times, huge values, jumps, a car that stands. */
    private static void gateHardening()throws Exception{
        Maneuver.Gate g=new Maneuver.Gate();
        // a distance near the end of the int range must not wrap into a "new step" (it did: lastDist+150 overflowed)
        g.far(2,Integer.MAX_VALUE,900,12000,0);ok(g.top()==Maneuver.Gate.CITY_M,"huge distance: band chosen");
        ok(g.far(2,Integer.MAX_VALUE,900,12000,1000)&&g.top()==Maneuver.Gate.CITY_M,"the same huge distance again: still far, no new step by overflow");
        g=new Maneuver.Gate();g.far(2,Integer.MAX_VALUE-100,600,15000,0);g.far(2,Integer.MAX_VALUE-100,600,15000,1000);ok(g.top()==Maneuver.Gate.HIGHWAY_M,"near the end of the range: no overflow reset of the band");
        // an unknown or zero remaining time and destination: no division by zero, the city band
        g=new Maneuver.Gate();ok(!g.far(2,100,0,0,0)&&!g.far(2,100,-1,-1,1000)&&!g.far(2,100,0,12000,2000)&&!g.far(2,100,59,12000,3000)&&!g.far(2,100,60,12000,4000),"rtt 0, -1 or below 60 s: no estimate, no crash");
        g=new Maneuver.Gate();g.far(2,300,60,12000,0);ok(g.fast(),"12000 m in 60 s = 720 km/h is fast by the rule (no upper limit on the average)");
        g=new Maneuver.Gate();ok(g.far(2,300,Long.MAX_VALUE,Integer.MAX_VALUE,0)&&!g.fast(),"the largest numbers: no overflow in the average speed");
        g=new Maneuver.Gate();g.far(2,300,1,Integer.MAX_VALUE,0);ok(!g.fast(),"remaining 1 s: below 60 s, no estimate");
        // the same instant twice, and time going backwards: no division by zero, no slope
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,5000);g.far(2,1000,-1,-1,5000);g.far(2,990,-1,-1,5000);ok(!g.slow(),"the same millisecond: no slope");
        g.far(2,980,-1,-1,4000);ok(!g.slow(),"time going back: the measurement starts over");
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,Long.MAX_VALUE-1000);g.far(2,990,-1,-1,Long.MIN_VALUE+1000);ok(!g.slow(),"absurd clock values do not make a crawl");
        // a clock that jumps forward in between (the radio sets its time): no crawl is read out of it
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,0);g.far(2,900,-1,-1,3600000);ok(!g.slow(),"100 m in an hour of clock jump is no crawl");
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,0);g.far(2,998,-1,-1,Maneuver.Gate.SLOPE_MAX_MS+1);ok(!g.slow(),"a span longer than the slope limit is not judged");
        g=new Maneuver.Gate();g.far(2,1000,-1,-1,0);g.far(2,998,-1,-1,Maneuver.Gate.SLOPE_MAX_MS);ok(g.slow(),"a span of exactly the limit still is (standing 60 s)");
        // a car that stands at a huge distance: the stop is seen (the "new step" test must not wrap around), the latch stays
        g=new Maneuver.Gate();g.far(2,Integer.MAX_VALUE,900,12000,0);g.far(2,Integer.MAX_VALUE,900,12000,6000);
        ok(g.slow()&&g.top()==Maneuver.Gate.SLOW_M,"standing at a huge distance: the stop is seen, no overflow into a new step");
        g.far(2,Integer.MAX_VALUE,900,12000,7000);ok(g.slow(),"and the latch stays");
        // the lit state ends with the step: the next maneuver 150 m further starts without the hold
        g=new Maneuver.Gate();ok(!g.far(2,100,900,12000,0),"lit at 100 m");ok(g.far(2,250,900,12000,1000),"a new step 150 m further: the old lit state does not carry the symbol into the band of the next one");
        // jumps of the distance
        g=new Maneuver.Gate();g.far(2,300,600,15000,0);ok(g.top()==Maneuver.Gate.HIGHWAY_M,"motorway band");g.far(2,100000,900,12000,1000);ok(g.top()==Maneuver.Gate.CITY_M,"a jump up is a new step: the band is chosen again");
        g=new Maneuver.Gate();g.far(2,100,-1,-1,0);ok(!g.far(2,0,-1,-1,1000),"distance 0: the symbol");
        // a car that stands at the edge of the band: the lit symbol does not flicker with the GPS jitter, and goes only when it is clearly far (new step or more than HOLD_M)
        g=new Maneuver.Gate();ok(!g.far(2,200,600,12000,0),"198..200 m: lit");
        ok(!g.far(2,205,600,12000,1000)&&!g.far(2,198,600,12000,2000)&&!g.far(2,210,600,12000,3000)&&!g.far(2,250,600,12000,4000),"a car standing at the edge: the jitter of up to 50 m leaves the symbol alone");
        ok(g.far(2,251,600,12000,5000),"beyond the hold the symbol goes");
        ok(g.far(2,240,600,12000,6000)&&!g.far(2,200,600,12000,7000),"and has to be inside the band to light again");
        // a car that stands: the band widens to 400 m after 5 s, never narrows inside the step, the symbol stays
        g=new Maneuver.Gate();long t=0;boolean flicker=false;
        for(int i=0;i<40;i++){boolean far=g.far(2,230+(i%3),600,12000,t);if(i>=6&&far)flicker=true;t+=1000;}
        ok(!flicker&&g.slow()&&g.top()==Maneuver.Gate.SLOW_M,"standing at 230 m: from 5 s on the symbol is shown and stays (no flicker for 40 s)");
        // standing and the state file refresh each second with the same numbers: no change at all
        g=new Maneuver.Gate();g.far(2,150,600,12000,0);boolean change=false;for(int i=1;i<30;i++)if(g.far(2,150,600,12000,i*1000L))change=true;ok(!change,"150 m and standing: the symbol never leaves");
        // far and standing: stays the road symbol, then lights when the band widens
        g=new Maneuver.Gate();ok(g.far(2,900,600,12000,0)&&g.far(2,900,600,12000,6000)&&g.far(2,900,600,12000,60000),"900 m and standing: the road symbol, slow or not");
    }

    /** Numbers no route has are written as "unknown" and counted; everything else passes as it is. */
    private static void planClamps()throws Exception{
        Rec r=new Rec();int clamped=Stage.get(Stage.VALUES_CLAMPED);
        Snapshot.Plan p=new Snapshot.Plan();
        p.apply(snap(1,11,1000,false,Snapshot.Plan.MAX_METERS,"Teststrasse","",360000,Snapshot.Plan.MAX_METERS),false,false,0,r);
        is("row(2,0,0) dist(40000000,false,0) street(Teststrasse) rtt(360000) dest(40000000) lanes(0,false) state(1)",r.take(),"the largest sane numbers pass");ok(Stage.get(Stage.VALUES_CLAMPED)==clamped,"nothing clamped");
        p=new Snapshot.Plan();
        p.apply(snap(1,2,90,false,Integer.MAX_VALUE,"Teststrasse","",Integer.MAX_VALUE,Integer.MAX_VALUE),false,false,0,r);
        is("row(11,0,0) dist(-1,false,0) street(Teststrasse) rttUnknown dest(-1) lanes(0,false) state(1)",r.take(),"absurd numbers: unknown; the gate saw the huge distance, so the road symbol and not an arrow");
        ok(Stage.get(Stage.VALUES_CLAMPED)==clamped+3,"three values clamped, counted");
        p=new Snapshot.Plan();clamped=Stage.get(Stage.VALUES_CLAMPED);
        p.apply(snap(1,2,90,false,100,"Teststrasse","",360001,12000),false,false,0,r);ok(r.take().indexOf(" rttUnknown ")>0&&Stage.get(Stage.VALUES_CLAMPED)==clamped+1,"a time of more than 100 hours is unknown");
        p.apply(snap(1,2,90,false,100,"Teststrasse","",360000,12000),false,false,2000,r);ok(r.take().indexOf(" rtt(360000) ")>0,"exactly 100 hours passes");
        p=new Snapshot.Plan();clamped=Stage.get(Stage.VALUES_CLAMPED);
        p.apply(snap(1,2,90,false,40000001,"Teststrasse","",900,40000001),false,false,0,r);ok(r.take().indexOf("dist(-1,")>0&&Stage.get(Stage.VALUES_CLAMPED)==clamped+2,"a distance beyond the earth is unknown");
        // negative and missing numbers are unknown, never a negative time or distance on the cluster
        p=new Snapshot.Plan();clamped=Stage.get(Stage.VALUES_CLAMPED);
        p.apply(Snapshot.parse(route(1,2,90,false,-7,"Teststrasse","",-9,-3,"lanes=0\n")),false,false,0,r);is("row(13,192,2) dist(-1,false,0) street(Teststrasse) rttUnknown dest(-1) lanes(0,false) state(1)",r.take(),"negative numbers of the file read as unknown");
        ok(Stage.get(Stage.VALUES_CLAMPED)==clamped,"those are no clamps");
        // the destination without a time: 0 is the placeholder
        p=new Snapshot.Plan();p.apply(snap(1,2,90,false,100,"Teststrasse","",0,0),false,false,0,r);ok(r.take().indexOf(" rtt(0) ")>0,"0 s and 0 m: arrived, a real 0:00");
    }

    private static void planLanes()throws Exception{
        // up to 6 lanes, status 0..2, several angles; the index inside a row is not the maneuver and not the order
        StringBuffer six=new StringBuffer("active=1\nstate=1\ntype=2\nangle=90\ndist=100\nstreet=Teststrasse\nrtt=60\ndest=900\nlanes=6\n");
        int[] index={3,0,5,1,4,2};int[] status={2,0,1,2,0,1};String[] primary={"-90","0","0","45","180","0"};String[] angles={"-90","0","0,90","-45,45","180","-90,-45,0,45,90"};
        for(int i=0;i<6;i++)six.append("lane").append(i).append('=').append(index[i]).append(',').append(status[i]).append(',').append(primary[i]).append(',').append(angles[i]).append("\n");
        Snapshot s=Snapshot.parse(six.toString());Rec r=new Rec();Snapshot.Plan p=new Snapshot.Plan();
        ok(s.lanes.length==6,"six lanes");
        ok(p.apply(s,false,false,0,r)==Snapshot.Plan.WRITTEN&&r.take().indexOf(" lanes(6,true) state(1)")>0,"six lanes are handed over, switched on, before the property");
        // the order of the lanes is the order of the keys, the index inside a row (3, 0, 5, ...) is another thing than that and than the maneuver index
        ok(s.lanes[0].getLaneDirection()==64&&s.lanes[0].getGuidanceInfo()==2&&s.lanes[0].getLaneSideStreets().length==0,"lane 0 (row index 3): left, to use");
        ok(s.lanes[1].getLaneDirection()==0&&s.lanes[1].getGuidanceInfo()==0&&s.lanes[1].getLaneSideStreets().length==0,"lane 1 (row index 0): straight, not usable");
        ok(s.lanes[2].getLaneDirection()==0&&s.lanes[2].getGuidanceInfo()==1&&s.lanes[2].getLaneSideStreets().length==1&&(s.lanes[2].getLaneSideStreets()[0]&255)==192,"lane 2: straight, also right");
        ok(s.lanes[3].getLaneDirection()==224&&s.lanes[3].getGuidanceInfo()==2&&s.lanes[3].getLaneSideStreets().length==1&&(s.lanes[3].getLaneSideStreets()[0]&255)==32,"lane 3: 45 degrees right (two steps), also 45 left");
        ok(s.lanes[4].getLaneDirection()==128&&s.lanes[4].getGuidanceInfo()==0,"lane 4: back");
        ok(s.lanes[5].getLaneSideStreets().length==4&&s.lanes[5].getGuidanceInfo()==1,"lane 5: straight with four more directions");
        ok(s.lanes[5].getLaneDescription()==15&&s.lanes[5].getLaneType()==0&&s.lanes[5].getLaneMarkingLeft()==0&&s.lanes[5].getLaneMarkingRight()==0,"fixed lane description, type and markings");
        // the lane block does not depend on the maneuver: another maneuver type or angle leaves the lanes as they are
        Snapshot other=Snapshot.parse(six.toString().replace("type=2","type=13").replace("angle=90","angle=-30"));
        ok(other.lanes.length==6&&other.lanes[0].same(s.lanes[0])&&other.lanes[3].same(s.lanes[3]),"lanes do not follow the maneuver");
        // the same lanes are not written twice, a changed one is
        ok(p.apply(Snapshot.parse(six.toString()),false,false,10,r)==Snapshot.Plan.UNCHANGED,"same six lanes: not written again");
        ok(s.lanes[0].same(Snapshot.parse(six.toString()).lanes[0])&&!s.lanes[0].same(s.lanes[1])&&!s.lanes[0].same(null),"lane equality");
        // the lanes are only for the active state; the arrival and the empty frame have none
        ok(p.apply(Snapshot.parse("active=1\nstate=2\nlanes=0\n"),false,false,20,r)==Snapshot.Plan.WRITTEN&&r.take().indexOf(" lanes(0,false) state(1)")>0,"arrival: lanes off");
        // eight lanes still parse (the limit of the file), nine do not
        StringBuffer eight=new StringBuffer("active=1\nstate=1\nlanes=8\n");for(int i=0;i<8;i++)eight.append("lane").append(i).append("=").append(i).append(",1,0\n");
        ok(Snapshot.parse(eight.toString()).lanes.length==8,"eight lanes");
    }

    private static void parade()throws Exception{
        Maneuver.Parade p=new Maneuver.Parade();long t=0;
        ok(p.tick(t,false,true)==Maneuver.Parade.NONE&&!p.running()&&p.progress()==0,"no file: nothing");
        ok(p.tick(t,true,false)==Maneuver.Parade.NONE&&!p.running(),"file there but not allowed: not started");
        ok(p.tick(t,true,true)==Maneuver.Parade.SHOW&&p.running()&&p.main()==1&&p.direction()==0&&p.progress()==1&&p.runs()==1&&p.label().equals("#1 -"),"allowed: starts with element 1, no direction");
        ok(p.tick(t+2499,true,true)==Maneuver.Parade.NONE&&p.main()==1,"2.5 s per step");
        t+=2500;ok(p.tick(t,true,true)==Maneuver.Parade.SHOW&&p.main()==1&&p.direction()==64&&p.label().equals("#1 L")&&p.progress()==2,"left");
        t+=2500;ok(p.tick(t,true,true)==Maneuver.Parade.SHOW&&p.main()==1&&p.direction()==192&&p.label().equals("#1 R"),"right");
        t+=2500;ok(p.tick(t,true,true)==Maneuver.Parade.SHOW&&p.main()==2&&p.direction()==0,"next element");
        // the whole run: 31 elements x 3 directions, each exactly once, then clear, once
        p=new Maneuver.Parade();t=1000;int shows=0;boolean[][] seen=new boolean[32][3];int clears=0;
        for(int i=0;i<200&&clears==0;i++){
            int a=p.tick(t,true,true);
            if(a==Maneuver.Parade.SHOW){shows++;int d=p.direction()==0?0:p.direction()==64?1:2;ok(!seen[p.main()][d],"each symbol once");seen[p.main()][d]=true;ok(p.progress()==shows,"progress counts the steps");}
            if(a==Maneuver.Parade.CLEAR)clears++;
            t+=2500;
        }
        ok(shows==93&&Maneuver.Parade.STEPS==93&&clears==1&&p.done()==1&&p.aborts()==0&&!p.running()&&p.progress()==0,"93 steps, then everything is taken back");
        for(int m=1;m<=31;m++)for(int d=0;d<3;d++)ok(seen[m][d],"element "+m+" direction "+d+" shown");
        ok(!seen[0][0]&&!seen[0][1]&&!seen[0][2],"element 0 is not shown");
        // it does not run again while the file stays, and starts again after the file was gone and came back
        for(int i=0;i<100;i++){t+=2500;ok(p.tick(t,true,true)==Maneuver.Parade.NONE&&!p.running(),"no repetition while the file is there");}
        ok(p.tick(t,false,true)==Maneuver.Parade.NONE&&p.tick(t,true,true)==Maneuver.Parade.SHOW&&p.runs()==2,"file gone and back: runs again");
        // abort by an active route
        p=new Maneuver.Parade();t=0;p.tick(t,true,true);t+=2500;p.tick(t,true,true);
        t+=100;ok(p.tick(t,true,false)==Maneuver.Parade.CLEAR&&!p.running()&&p.aborts()==1&&p.done()==0,"a phone route becomes active: stopped and taken back");
        for(int i=0;i<10;i++){t+=2500;ok(p.tick(t,true,true)==Maneuver.Parade.NONE,"after an abort: not started again while the file stays");}
        ok(p.tick(t,false,true)==Maneuver.Parade.NONE&&p.tick(t,true,true)==Maneuver.Parade.SHOW,"after an abort: file gone and back starts it");
        // abort by the file going away
        t+=100;ok(p.tick(t,false,true)==Maneuver.Parade.CLEAR&&p.aborts()==2,"the file is removed: stopped");
        // abort from outside (kill switch, an error)
        p=new Maneuver.Parade();p.tick(0,true,true);ok(p.abort()&&!p.running()&&p.aborts()==1&&!p.abort()&&p.tick(10,true,true)==Maneuver.Parade.NONE,"abort(): stops once, no restart while the file stays");
        // the clock going back must not stall or skip
        p=new Maneuver.Parade();p.tick(100000,true,true);ok(p.tick(5,true,true)==Maneuver.Parade.NONE&&p.tick(2505,true,true)==Maneuver.Parade.SHOW&&p.progress()==2,"the clock going back: continues from the new time");
        // the parade is drawn through the plan: the symbol, a distance in the bar zone, the label
        Snapshot.Plan plan=new Snapshot.Plan();Rec r=new Rec();
        ok(plan.parade(13,64,"#13 L",false,0,r)==Snapshot.Plan.WRITTEN,"parade symbol written");is("row(13,64,0) dist(150,true,75) street(#13 L) rttUnknown dest(-1) lanes(0,false) state(1)",r.take(),"parade frame: list, values, property last");
        plan.parade(5,0,"#5 -",false,2500,r);is("row(5,0,0) dist(150,false,0) street(#5 -) rttUnknown dest(-1) lanes(0,false) state(1)",r.take(),"element without a bar");
        ok(plan.parade(5,0,"#5 -",false,2600,r)==Snapshot.Plan.UNCHANGED,"same symbol: not written twice");
        ok(plan.takeBack(5000,r)==Snapshot.Plan.CLEARED&&r.take().equals(EMPTY_FRAME)&&!plan.written(),"taken back at the end");
        ok(plan.takeBack(5100,r)==Snapshot.Plan.SKIPPED_EMPTY&&r.take().length()==0,"and not twice");
        // a real frame written after the parade stays when the parade ends
        plan=new Snapshot.Plan();plan.parade(13,64,"#13 L",false,0,r);r.take();
        plan.apply(snap(1,2,90,false,100,"Teststrasse","",900,12000),false,false,100,r);r.take();
        ok(plan.takeBack(200,r)==Snapshot.Plan.SKIPPED_EMPTY&&r.take().length()==0&&plan.written(),"the guidance of an active route is not taken back by the end of the parade");
        // the factory navigation guides: the parade writes nothing and forgets
        plan=new Snapshot.Plan();ok(plan.parade(13,64,"#13 L",true,0,r)==Snapshot.Plan.YIELDED&&r.take().length()==0,"factory navigation guides: no parade");
        plan.parade(13,64,"#13 L",false,10,r);r.take();ok(plan.parade(14,64,"#14 L",true,20,r)==Snapshot.Plan.YIELDED&&plan.takeBack(30,r)==Snapshot.Plan.SKIPPED_EMPTY&&r.take().length()==0,"the factory navigation starts during the parade: nothing of it is wiped");
        // an empty state of the file takes the parade symbol back when no parade runs (the reader holds it back while the parade runs, see Publisher)
        plan=new Snapshot.Plan();plan.parade(13,64,"#13 L",false,0,r);r.take();ok(plan.apply(Snapshot.parse("active=0\nstate=0\n"),false,false,10,r)==Snapshot.Plan.CLEARED,"empty state clears a parade frame");
    }
}
