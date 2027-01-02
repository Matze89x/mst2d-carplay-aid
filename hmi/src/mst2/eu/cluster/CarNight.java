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

    /* 0.5.3.11, a record only and only with the debug file (CarLight asks): the low beam as the radio knows it (DSI attribute DIMMEDHEADLIGHT). Nothing uses it
     * for the map colours; it is written next to the day/night design so that a log from a car shows whether the two agree. */
    static String lightFile="/dev/shmem/mst2-eu-light.car";
    private static String lastLight;
    private static int toldLight;

    /** "1 V" low beam on, "0 V" off; V = the validity number the radio gave with it. */
    static String lightContent(boolean on,int validity){return (on?"1":"0")+" "+validity;}

    /** true = the value is new and was written. A write that fails is tried again at the next message. */
    static synchronized boolean light(boolean on,int validity){
        String content=lightContent(on,validity);
        if(content.equals(lastLight))return false;
        try{
            FileOutputStream out=new FileOutputStream(lightFile);
            try{out.write((content+"\n").getBytes("ISO-8859-1"));}finally{out.close();}
        }catch(Throwable problem){return false;}
        lastLight=content;
        if(toldLight<24){toldLight++;Stage.event("car light: the low beam says "+content+" (1 = on, then the radio's validity number) while the day/night service says "+(last==NEVER?-1:last));}
        return true;
    }

    static synchronized void forget(){last=NEVER;told=0;lastLight=null;toldLight=0;}      // for the tests
}
