package mst2.eu.cluster;

import java.io.File;
import java.io.RandomAccessFile;

/* AID2 build: is the sun up? For the colours of the phone's map in the cluster (native part: dcc_night.h).
 *
 * The radio has a value of its own for day and night, but it follows the lights of the car: it said night at 11:20 and at 14:17. So the clock and the date of the car are asked
 * and the height of the sun is reckoned for the middle of Europe (52 N, 19 E, central European time with the summer time of the EU); night begins about a quarter of an hour
 * after sunset. The answer goes into the RAM file FILE: "1" night, "0" day, "-" not known (no valid clock): then the radio's value counts. Pure except for write(). */
final class DayNight {
    static final String FILE="/dev/shmem/mst2-eu-night.clock";
    static final int DAY=0,NIGHT=1,UNKNOWN=-1;
    private static final double LATITUDE=52,LONGITUDE=19,ZONE=15,HEIGHT=-3;      // degrees; the sun this far below the horizon: dark
    private static final int[] BEFORE={0,31,59,90,120,151,181,212,243,273,304,334};

    private DayNight(){}

    /** Day of the week, 0 = Sunday. */
    static int weekday(int year,int month,int day){
        int[] t={0,3,2,5,0,3,5,1,4,6,2,4};
        if(month<3)year--;
        return (year+year/4-year/100+year/400+t[month-1]+day)%7;
    }

    /** Summer time of the EU, to the day. */
    static boolean summer(int year,int month,int day){
        if(month<3||month>10)return false;
        if(month>3&&month<10)return true;
        int last=31-weekday(year,month,31);
        return month==3?day>=last:day<last;
    }

    /** Minutes of the day (clock of the car) at which it gets light and dark. */
    static int[] borders(int year,int month,int day){
        double r=Math.PI/180;
        int n=BEFORE[month-1]+day;
        double sun=-23.44*r*Math.cos(2*Math.PI*(n+10)/365),b=2*Math.PI*(n-81)/364;
        double noon=720+(ZONE-LONGITUDE)*4-(9.87*Math.sin(2*b)-7.53*Math.cos(b)-1.5*Math.sin(b));
        double half=Math.acos((Math.sin(HEIGHT*r)-Math.sin(LATITUDE*r)*Math.sin(sun))/(Math.cos(LATITUDE*r)*Math.cos(sun)))/r*4;
        int shift=summer(year,month,day)?60:0;
        return new int[]{(int)(noon-half)+shift,(int)(noon+half)+shift};
    }

    static int look(int year,int month,int day,int hour,int minute){
        if(year<2020||year>2099||month<1||month>12||day<1||day>31||hour<0||hour>23||minute<0||minute>59)return UNKNOWN;
        int[] light=borders(year,month,day);
        int now=hour*60+minute;
        return now>=light[0]&&now<light[1]?DAY:NIGHT;
    }

    /** One character, written over the old one: the reader never finds the file empty. */
    static boolean write(String path,int value){
        try{
            RandomAccessFile file=new RandomAccessFile(new File(path),"rw");
            try{file.write(value==DAY?'0':value==NIGHT?'1':'-');}finally{file.close();}
            return true;
        }catch(Throwable error){return false;}
    }
}
