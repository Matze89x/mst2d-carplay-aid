package mst2.eu.cluster;

import de.vw.mib.asl.api.system.ASLSystemAPI;
import de.vw.mib.asl.api.system.ASLSystemFactory;
import org.dsi.ifc.cartimeunitslanguage.ClockDate;
import org.dsi.ifc.cartimeunitslanguage.ClockTime;

/* AID2 build: the clock and the ignition of the car, asked every few seconds on the radio's own thread, for the record of the drive (DriveLog). Called by the reader; an
 * answer that does not come leaves the old values. beta.46: the colours of the map do not go by this clock any more; they follow the day/night design of the car (dcc_night.h).
 * beta.50: that design is asked here too, from the radio's day/night service, and handed on by CarNight. */
final class CarState {
    private static final int ROUNDS=20;                       // of the reader, 250 ms each: every 5 s
    private static volatile boolean asked;
    private static volatile String clock="";                  // "2026-12-27 14:17", or empty
    private static volatile int ignition=-1;                  // 0 off, 1 on, -1 not known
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
            String text="";
            if(system.isTimeDateValid()){
                ClockDate date=system.getCurrentDate();
                ClockTime time=system.getCurrentTime();
                if(date!=null&&time!=null)text=date.year+"-"+two(date.month)+"-"+two(date.day)+" "+two(time.hours)+":"+two(time.minutes);
            }
            clock=text;
            int design=-1;      // beta.50: the day/night design of the car, for the map colours "car directly" and for the record (CarNight)
            try{design=system.getDayNightService().getDayNightModeSensorValue();}catch(Throwable unknown){}
            CarNight.take(design);
        }catch(Throwable error){
            if(!failed){failed=true;Stage.event("clock of the car: not known here: "+error);}
        }finally{asked=false;}
    }
}
