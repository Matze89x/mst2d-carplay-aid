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

    /* 0.5.3.15 (owner: the lights of the car decide): the low beam counts too. The file says night design when the day/night service says so OR the low beam is
     * on; it says day design when the service says day and the low beam is off or not known. A car that does not deliver the low beam changes nothing: then the
     * service alone counts, as before. beam: 1 on, 0 off, -1 not known. */
    private static int beam=-1,toldBeam;
    private static String written;
    static String combined(int design,int lowBeam){return lowBeam==1?"2":content(design);}

    private static boolean write(String text){
        try{
            FileOutputStream out=new FileOutputStream(file);
            try{out.write((text+"\n").getBytes("ISO-8859-1"));}finally{out.close();}
        }catch(Throwable problem){return false;}
        written=text;
        return true;
    }

    /** design: what the service says, -1 = it could not be asked. true = the value is new and the file is right. A write that fails is tried again at the next call. */
    static synchronized boolean take(int design){
        String text=combined(design,beam);
        if(design==last&&text.equals(written))return false;
        if(!text.equals(written)&&!write(text))return false;
        if(design==last)return false;      // only a write that had failed before was made up for
        last=design;
        if(told<24){told++;Stage.event("map colours: the car's day/night service says "+design+" (1 = day design, 2 = night design), low beam "+beam+" (1 on, 0 off, -1 not known)");}
        return true;
    }

    /** The low beam changed (1 on, 0 off, -1 not known any more). true = the file changed with it. Before the service was asked nothing is written unless the beam is on. */
    static synchronized boolean lowBeam(int now){
        int value=now==1?1:now==0?0:-1;
        if(value==beam)return false;
        beam=value;
        if(toldBeam<24){toldBeam++;Stage.event("map colours: the low beam says "+value+" (1 on, 0 off, -1 not known), day/night service "+(last==NEVER?-1:last));}
        if(last==NEVER&&value!=1)return false;
        String text=combined(last==NEVER?-1:last,beam);
        return !text.equals(written)&&write(text);
    }

    /* 0.5.3.11, a record only and only with the debug file: the low beam as the radio knows it (DSI attribute DIMMEDHEADLIGHT), with the validity number the
     * radio gave, written next to the day/night design so that a log from a car shows both. 0.5.3.15: the value itself counts for the map colours, see lowBeam. */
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

    static synchronized void forget(){last=NEVER;told=0;lastLight=null;toldLight=0;beam=-1;toldBeam=0;written=null;}      // for the tests
}
