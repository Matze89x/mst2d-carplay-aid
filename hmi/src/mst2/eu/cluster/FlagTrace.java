package mst2.eu.cluster;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.TimeZone;

/**
 * 0.5.2.19: the yes/no record of the arrow part: /dev/shmem/mst2-eu-hmi.flags (RAM, never /persistence), written only with the debug file, by the reader thread.
 * It says which places of the cluster were served, which app of the phone guides and whether a route is active there. One line per change, at most one per
 * second, and one as a sign of life every 60 s:
 *   c=HHMMSS nav=F ps=N app=NAME arg=F st=F sg=F ln=F rs=F cp=F map=F
 * F is y, n or - (not known). nav = the reader part says the guidance of the phone is to be shown, ps = route state of the phone (0 none, 1 set, 2 arrived,
 * 3 loading, 4 locating, 5 rerouting, 6 on the way to the route; -1 unknown), app = the app that sends the route data (letters, digits, dot, dash, _ for
 * anything else; - = not named), arg = that app says it gives turn data, st = a street was handed to the cluster, sg = a sign text, ln = lanes,
 * rs = the route state of the cluster is "a route is shown", cp = the radio was told "the phone guides" (the note "navigation on the mobile device"),
 * map = the phone owns the map place of the cluster.
 * NEVER a street, a destination or a coordinate: yes/no marks, one number and the name of the app only. At 8 KiB the file is emptied and goes on with "R".
 */
final class FlagTrace {
    static final String FILE="/dev/shmem/mst2-eu-hmi.flags";
    static final int LIMIT=8192;
    static final long MIN_GAP_MS=1000,HEARTBEAT_MS=60000;

    private final String path;
    private final TimeZone zone;
    private String lastText;
    private long lastAt,failedAt;
    private boolean started,failed;

    FlagTrace(String path,TimeZone zone){this.path=path;this.zone=zone;}

    static char mark(boolean value){return value?'y':'n';}
    /** The name of the app as it may stand in the line: the characters the reader part lets pass, a space becomes _, at most 31; nothing = "-". */
    static String app(String name){
        if(name==null||name.length()==0)return "-";
        StringBuffer out=new StringBuffer();
        for(int i=0;i<name.length()&&i<31;i++){char c=name.charAt(i);out.append((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='-'?c:'_');}
        return out.toString();
    }
    /** The marks of one look (without the clock). state = the last state read from the reader part (null = none), shown = what was handed to the cluster. */
    static String marks(Snapshot state,Snapshot.Frame shown,String extra){
        return "nav="+(state==null?'-':mark(state.active))+" ps="+(state==null?-1:state.state)+" app="+app(state==null?null:state.app)
            +" arg="+(state==null||state.appGuides<0?'-':mark(state.appGuides==1))
            +" st="+mark(shown!=null&&shown.street.length()>0)+" sg="+mark(shown!=null&&shown.sign.length()>0)+" ln="+mark(shown!=null&&shown.lanes.length>0)
            +" rs="+mark(shown!=null&&shown.routeState==1)+" "+(extra==null?"cp=- map=-":extra);
    }

    /** One look. Writes a line when the marks changed (at most one per MIN_GAP_MS) or when HEARTBEAT_MS passed. Returns true when a line was written. */
    boolean observe(long now,String marks){
        if(failed&&now>=failedAt&&now-failedAt<HEARTBEAT_MS)return false;
        boolean back=started&&now<lastAt;
        boolean changed=lastText==null||!marks.equals(lastText);
        boolean gap=!started||back||now-lastAt>=MIN_GAP_MS;
        boolean beat=started&&(back||now-lastAt>=HEARTBEAT_MS);
        if(!(changed&&gap)&&!beat)return false;
        if(!append("c="+HmiTrace.clock(now,zone)+" "+marks)){failed=true;failedAt=now;return false;}
        failed=false;started=true;lastText=marks;lastAt=now;
        return true;
    }

    private boolean append(String text){
        if(!Debug.on())return true;   // no debug file: nothing is written, and that is no failure
        try{
            byte[] bytes=(text+"\n").getBytes("US-ASCII");
            File file=new File(path);
            long size=file.exists()?file.length():0;
            if(size+bytes.length>LIMIT){
                FileOutputStream restart=new FileOutputStream(path);
                try{restart.write("R\n".getBytes("US-ASCII"));}finally{restart.close();}
            }
            FileOutputStream out=new FileOutputStream(path,true);
            try{out.write(bytes);}finally{out.close();}
            return true;
        }catch(IOException problem){
            Stage.inc(Stage.HMI_TRACE_ERRORS);
            return false;
        }
    }
}
