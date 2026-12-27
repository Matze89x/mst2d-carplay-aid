package mst2.eu.cluster;

import de.vw.mib.asl.api.system.ASLSystemAPI;
import de.vw.mib.asl.api.system.ASLSystemFactory;
import org.dsi.ifc.cartimeunitslanguage.ClockDate;
import org.dsi.ifc.cartimeunitslanguage.ClockTime;

/* AID2 build: the clock and the ignition of the car, asked every few seconds on the radio's own thread. For the colours of the map (DayNight) and the record of the drive
 * (DriveLog). Called by the reader; an answer that does not come leaves the old values. */
final class CarState {
    private static final int ROUNDS=20;                       // of the reader, 250 ms each: every 5 s
    private static volatile boolean asked;
    private static volatile String clock="";                  // "2026-12-27 14:17", or empty
    private static volatile int ignition=-1;                  // 0 off, 1 on, -1 not known
    private static int value=-2,told;                         // ASL thread
    private static boolean failed;
    private CarState(){}

    static String clock(){return clock;}
    static int ignition(){return ignition;}

    static void poll(int round){
        if(round%ROUNDS!=7||asked)return;
        asked=true;
        if(!Asl.enqueue(new Runnable(){public void run(){look();}}))asked=false;
    }

    private static String two(int n){return n<10?"0"+n:Integer.toString(n);}

    private static void look(){
        try{
            ASLSystemAPI system=ASLSystemFactory.getSystemApi();
            ignition=system.getClampSignalService().isCurrentClamp15Activated()?1:0;
            int now=DayNight.UNKNOWN;
            String text="",more="";
            if(system.isTimeDateValid()){
                ClockDate date=system.getCurrentDate();
                ClockTime time=system.getCurrentTime();
                if(date!=null&&time!=null){
                    now=DayNight.look(date.year,date.month,date.day,time.hours,time.minutes);
                    text=date.year+"-"+two(date.month)+"-"+two(date.day)+" "+two(time.hours)+":"+two(time.minutes);
                    more=" zone "+time.timeZone+" summer "+time.summerTime;
                }
            }
            clock=text;
            if(now!=value&&DayNight.write(DayNight.FILE,now)){
                value=now;
                if(told<12){
                    told++;
                    String sensor="?";
                    try{sensor=Integer.toString(system.getDayNightService().getDayNightModeSensorValue());}catch(Throwable unknown){}
                    Stage.event("map colours: "+(now==DayNight.DAY?"day":now==DayNight.NIGHT?"night":"no valid clock")+" by the clock of the car, "+text+more+", the radio's own value "+sensor);
                }
            }
        }catch(Throwable error){
            if(!failed){failed=true;Stage.event("clock of the car: not known here: "+error);}
        }finally{asked=false;}
    }
}
