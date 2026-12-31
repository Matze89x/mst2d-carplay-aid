package mst2.eu.cluster;

import java.io.FileOutputStream;

/* beta.50: the day/night design of the car as the radio's own day/night service tells it (DSI attribute DISPLAYDAYNIGHTDESIGN; 1 = day design, 2 = night
 * design, as logged in cars up to beta.45), handed to the CarPlay part in a RAM file on every change (dcc_night.h, DCC_NIGHT_CAR_FILE). The CarPlay part uses it
 * only with the menu choice "car directly"; with the debug file every change is logged, whatever the menu says. Nothing here asks the car: CarState does. */
final class CarNight {
    static String file="/dev/shmem/mst2-eu-night.car";
    private static final int NEVER=Integer.MIN_VALUE;
    private static int last=NEVER,told;
    private CarNight(){}

    /** The file content for a value of the service: "1" day design, "2" night design, "0" anything else (not known). */
    static String content(int design){return design==1?"1":design==2?"2":"0";}

    /** design: what the service says, -1 = it could not be asked. true = the value is new and was written. A write that fails is tried again at the next call. */
    static synchronized boolean take(int design){
        if(design==last)return false;
        try{
            FileOutputStream out=new FileOutputStream(file);
            try{out.write((content(design)+"\n").getBytes("ISO-8859-1"));}finally{out.close();}
        }catch(Throwable problem){return false;}
        last=design;
        if(told<24){told++;Stage.event("map colours: the car's day/night service says "+design+" (1 = day design, 2 = night design)");}
        return true;
    }

    static synchronized void forget(){last=NEVER;told=0;}      // for the tests
}
