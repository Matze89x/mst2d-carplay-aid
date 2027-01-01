package mst2.eu.cluster;

import java.util.Hashtable;

/* AID2 build: which messages the instrument cluster sends to the radio (no firmware classes: unit tested on the host).
 *
 * The reason: nobody knows yet what the VIEW key of the steering wheel makes the cluster say. Every message is told apart by its key (control unit, function,
 * type). A key is written down the first time and again when its value changed, at most PER_KEY times, all together at most LINES lines of LINE characters.
 * Thread safe; the text is taken out whole (it is small) and written by the caller. */
final class ViewLog {
    static final int PER_KEY=14,LINES=260,LINE=110;
    private final Hashtable last=new Hashtable(),count=new Hashtable();
    private final StringBuffer text=new StringBuffer(4096);
    private int lines,all;
    private boolean fresh;

    /** true: a line was written. */
    synchronized boolean note(long ms,String key,String value){
        all++;
        if(value.equals(last.get(key)))return false;
        last.put(key,value);
        int[] n=(int[])count.get(key);
        if(n==null){n=new int[1];count.put(key,n);}
        if(n[0]>=PER_KEY||lines>=LINES)return false;
        n[0]++;lines++;fresh=true;
        String line=ms+" "+key+" "+value;
        text.append(line.length()>LINE?line.substring(0,LINE):line).append('\n');
        return true;
    }

    /** The whole text when it changed since the last call, else null. */
    synchronized String take(){
        if(!fresh)return null;
        fresh=false;
        return "# messages of the cluster: milliseconds, unit/function/type, value; seen "+all+"\n"+text;
    }

    /** 0.5.1.11: the view of the cluster as its service names it (factory names of DCDisplayViewConfiguration), with the validity the radio gives. */
    static String view(int view,int validity){
        String name=view==0?"unknown":view==1?"normal":view==2?"large":view>=3&&view<=12?"display view "+(view-2):"not named";
        return view+" ("+name+") validity "+validity;
    }

    /** 0.5.1.12: what the CarPlay part is told about the view (dcc_viewarea.h): "1" normal, "2" large, "0" anything else (not known: nothing is changed). */
    static String carFile(int view){return view==1?"1":view==2?"2":"0";}

    /** The first bytes of a byte sequence; none for the phone units, they may hold names and numbers. */
    static String bytes(int unit,byte[] data){
        if(data==null)return "none";
        StringBuffer out=new StringBuffer("len=").append(data.length);
        if(unit!=50)return out.toString();
        for(int i=0;i<data.length&&i<4;i++)out.append(' ').append(Integer.toHexString((data[i]&255)|256).substring(1));
        return out.toString();
    }
}
