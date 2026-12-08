package mst2.eu.cluster;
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
        Stage.set(Stage.STARTED,1);Stage.inc(Stage.TICKS);Stage.inc(Stage.TICKS);Stage.inc(Stage.MAP_HIDE_SENT);Stage.inc(99);Stage.set(-1,5);
        String stage=Stage.render(1234);
        ok(stage.startsWith("# mst2-eu stage v1 hmi t=1234\nbundle_started=1\nreader_rounds=2\n"),"stage file head");
        ok(stage.indexOf("\nmap_hide_sent=1\n")>0&&stage.endsWith("boot_confirmed=0\n"),"stage file counters");
        ok(Stage.NAMES.length==Stage.BOOT_CONFIRMED+1&&Stage.get(Stage.TICKS)==2&&Stage.get(99)==0,"stage index range");
        ok(Stage.line(7,"x y").equals("t=7 hmi x y\n"),"stage event line");
        System.out.println("HMI MODEL TESTS PASSED");
    }
}
