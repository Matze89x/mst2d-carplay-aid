package mst2.eu.cluster;

/* AID2 build: one key at a time, short, long or twice (no firmware classes: unit tested on the host).
 *
 * The radio tells a key with a state: 0 let go, 1 pressed, 2 pressed twice, 3 to 5 held for longer and longer. Not every key gets the states 2 to 5, so the times are
 * measured here too. A short press is only certain TWICE_MS after the key was let go; pending() says so and settle() gives it out. */
final class KeyGesture {
    static final int RELEASED=0,PRESSED=1,TWICE=2,LONG_FIRST=3,LONG_LAST=5;
    static final long LONG_MS=700,TWICE_MS=450;
    static final char SHORT_KEY='s',LONG_KEY='l',DOUBLE_KEY='d';

    private String down="",last="";                  // the key that is held; the key of the short press that is not certain yet
    private long downAt,lastAt;
    private boolean told,second;

    /** The gesture that is complete with this message ("4/52/l" = keyboard 4, key 52, long), or null. */
    synchronized String key(int keyboard,int key,int state,long now){
        String id=keyboard+"/"+key;
        if(state==PRESSED){
            if(id.equals(down))return null;             // told once more
            second=id.equals(last)&&now-lastAt<TWICE_MS;
            last="";down=id;downAt=now;told=false;
            return null;
        }
        if(state==TWICE||state>=LONG_FIRST&&state<=LONG_LAST){
            if(id.equals(down)&&told)return null;
            last="";down=id;downAt=now;told=true;second=false;
            return id+"/"+(state==TWICE?DOUBLE_KEY:LONG_KEY);
        }
        if(state!=RELEASED||!id.equals(down))return null;
        down="";
        if(told){told=false;return null;}
        if(now-downAt>=LONG_MS)return id+"/"+LONG_KEY;
        if(second){second=false;return id+"/"+DOUBLE_KEY;}
        last=id;lastAt=now;
        return null;
    }

    /** true: a short press waits for settle(). */
    synchronized boolean pending(){return last.length()>0;}

    /** The short press, once no second one can follow; else null. */
    synchronized String settle(long now){
        if(last.length()==0||now-lastAt<TWICE_MS)return null;
        String id=last;
        last="";
        return id+"/"+SHORT_KEY;
    }
}
