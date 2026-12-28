package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/* AID2 build: the record of the last drive. Everything this project writes down lies in RAM and is gone when the radio goes off, and in daily use no card is there to take it.
 *
 * Here: every 10 s one line about the picture (kept in memory, the last 20 minutes). Written to flash only when the ignition goes off after a drive with CarPlay, and when the map
 * broke off, was given up or lost: then at most every 5 minutes and SAVES times in one start of the radio. One file per start, FILE; the one of the start before is FILE.1. Both
 * together stay below 200 KB. In it: the lines, then the ends of the event logs and the state files. The menu ("save the logs to the card") and the card script copy them, the
 * uninstall removes them. The idea of a recorder that survives the ignition is costyn33l's (MST2-Delphi-CP-AA-Maps-Waze-on-VC), the code is our own. One thread. */
final class DriveLog {
    static final String FILE="/persistence/mst2-eu-drive.log",RAM="/dev/shmem";
    static final int EVERY=40,LINES=120,SAVES=6;              // rounds of the reader; lines kept
    static final long PAUSE_MS=300000;
    /** name, bytes taken from its end */
    static final Object[][] PARTS={{"mst2-eu-stage-events.log",new Integer(24000)},{"mst2-eu-hmi-events.log",new Integer(16000)},{"mst2-eu-carrier.state",new Integer(8000)},
        {"mst2-eu-rate.state",new Integer(1000)},{"mst2-eu-stage-airplay.txt",new Integer(16000)},{"mst2-eu-stage-gate.txt",new Integer(16000)},{"mst2-eu-recovery.state",new Integer(3000)},
        {"mst2-eu-output.health",new Integer(500)},{"mst2-eu-menu.conf",new Integer(1000)}};

    private final String file,ram;
    private final String[] ring=new String[LINES];
    private int next,kept,saves,breaks=-1;
    private boolean rotated,drove,failed;
    private int ignition=-1;
    private long savedAt;

    DriveLog(String file,String ram){this.file=file;this.ram=ram;}

    /** The number behind "name=" at the start of a line, -1 when it is not there. */
    static long number(String text,String name){
        String key=name+"=";
        int at=text.startsWith(key)?0:text.indexOf("\n"+key);
        if(at<0)return -1;
        if(at>0||!text.startsWith(key))at++;
        long n=0;int i=at+key.length(),first=i;
        for(;i<text.length()&&i<first+12&&text.charAt(i)>='0'&&text.charAt(i)<='9';i++)n=n*10+(text.charAt(i)-'0');
        return i==first?-1:n;
    }

    /** The last bytes of a file as text; empty when it is not there. */
    static String tail(File file,int most){
        FileInputStream in=null;
        try{
            if(!file.isFile())return "";
            long skip=file.length()-most;
            in=new FileInputStream(file);
            while(skip>0){long n=in.skip(skip);if(n<=0)break;skip-=n;}
            byte[] data=new byte[most];int used=0;
            while(used<most){int n=in.read(data,used,most-used);if(n<0)break;used+=n;}
            return new String(data,0,used,"ISO-8859-1");
        }catch(Throwable error){return "";
        }finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    /** One look: connected = CarPlay is there, clock = date and time or empty, key = ignition 0 off, 1 on, -1 not known, ms = a clock for the pauses. true: something was written. */
    boolean look(boolean connected,String clock,int key,long ms){
        String carrier=tail(new File(ram,"mst2-eu-carrier.state"),16000),rate=tail(new File(ram,"mst2-eu-rate.state"),1000),lost=tail(new File(ram,"mst2-eu-map.lost"),4);
        if(connected){
            drove=true;
            ring[next]=clock+" way="+number(carrier,"state")+" units="+number(carrier,"units_out")+" extra="+number(carrier,"extra_made")+" breaks="+number(carrier,"leaves")+" backlog="+number(carrier,"leave_backlog")
                +" ring="+number(carrier,"ring_backlog_packets")+" read_kb="+number(rate,"read_kb")+" waits="+number(rate,"waits")+" waited_ms="+number(rate,"waited_ms")+(lost.startsWith("1")?" LOST":"");
            next=(next+1)%LINES;if(kept<LINES)kept++;
        }
        long now=number(carrier,"leave_backlog")+number(carrier,"leave_dropped")+number(carrier,"hard_exits");      // -3 when there is no such file
        int count=(int)(now<0?0:now)+(lost.startsWith("1")?1:0);
        boolean trouble=breaks>=0&&count>breaks;
        breaks=count;
        boolean off=ignition==1&&key==0;
        if(key>=0)ignition=key;
        if(!drove)return false;
        if(off){drove=false;return save("ignition off",clock);}
        if(!trouble||saves>=SAVES||(saves>0&&ms>=savedAt&&ms-savedAt<PAUSE_MS))return false;
        saves++;savedAt=ms;
        return save("the map broke off",clock);
    }

    private boolean save(String why,String clock){
        if(!Debug.on())return false;   // no debug marker: no record of the drive
        File now=new File(file),before=new File(file+".1"),fresh=new File(file+".tmp");
        try{
            StringBuffer text=new StringBuffer(8192);
            text.append("# record of the drive, ").append(clock).append(", written because: ").append(why).append('\n');
            for(int i=0;i<kept;i++)text.append(ring[(next+LINES-kept+i)%LINES]).append('\n');
            FileOutputStream out=new FileOutputStream(fresh);
            try{
                out.write(text.toString().getBytes("ISO-8859-1"));
                for(int i=0;i<PARTS.length;i++){
                    String name=(String)PARTS[i][0],part=tail(new File(ram,name),((Integer)PARTS[i][1]).intValue());
                    if(part.length()>0)out.write(("\n===== "+name+"\n"+part).getBytes("ISO-8859-1"));
                }
                out.flush();out.getFD().sync();
            }finally{out.close();}
            if(!rotated){rotated=true;if(now.exists()){before.delete();now.renameTo(before);}}
            now.delete();
            if(!fresh.renameTo(now))throw new Exception("rename");
            return true;
        }catch(Throwable error){
            fresh.delete();
            if(!failed){failed=true;Stage.event("record of the drive: not written: "+error);}
            return false;
        }
    }
}
