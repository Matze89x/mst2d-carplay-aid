package mst2.eu.cluster;

import java.io.FileOutputStream;

/**
 * The zoom keys of the steering wheel for the phone's map (AID2 build, no firmware classes: unit tested on the host).
 *
 * The cluster asks the radio for a map scale step (BAP MapScale); the stock code hands it to the navigation service, where NavigationGate passes it on and tells
 * this class. steps: above 0 in, below 0 out, 127 / -128 = the key is held (in / out) until 0 comes. The steps are counted, both counts go into a RAM file of
 * always 18 bytes ("%08d %08d\n", see dcc_zoom.h), and the CarPlay part turns them into zoom commands for the phone. A held key counts one step every
 * HOLD_GAP_MS, at most HOLD_MAX of them, should the 0 never come. Never throws: the stock call must not suffer.
 */
final class WheelZoom implements Runnable {
    static final String FILE="/dev/shmem/mst2-eu-zoom";
    static final int HOLD_IN=127,HOLD_OUT=-128,HOLD_MAX=12,STEP_MAX=8;
    static final long HOLD_GAP_MS=250;
    private static final WheelZoom SHARED=new WheelZoom(FILE);

    private final String path;
    private int in,out,held,left;
    private boolean running;

    WheelZoom(String path){this.path=path;}

    static void asked(int steps){SHARED.steps(steps);}

    /* 0.5.3.14: the two zoom rows of the menu. The CarPlay part turns the counts round when the menu choice says "the keys the other way round" (u) and ignores
     * them when it says off (x or 0), see dcc_zoom.h. A row named "in" must zoom in whatever that choice says, so the step is turned here first. */
    static final String SWITCH="/dev/shmem/mst2-eu-feat-zoom";
    /** The steps to count for a press in the menu: head = first character of the switch file, null = no file. 0 = nothing (off, or no step). */
    static int menuSteps(int steps,String head){
        if(steps==0||"x".equals(head)||"0".equals(head))return 0;
        int one=steps>0?1:-1;
        return "u".equals(head)?-one:one;
    }
    static String switchHead(){
        java.io.FileInputStream in=null;
        try{in=new java.io.FileInputStream(SWITCH);int c=in.read();return c<0?null:String.valueOf((char)c);}
        catch(Throwable none){return null;}
        finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    synchronized void steps(int steps){
        try{
            Stage.inc(Stage.ZOOM_CALLS);Stage.set(Stage.ZOOM_LAST,steps);
            if(steps==HOLD_IN||steps==HOLD_OUT){
                held=steps==HOLD_IN?1:-1;left=HOLD_MAX;
                if(!running){
                    running=true;
                    try{Thread t=new Thread(this,"mst2-eu-zoom");t.setDaemon(true);t.start();}
                    catch(Throwable problem){running=false;held=0;add(steps==HOLD_IN?1:-1);}
                }
                return;
            }
            held=0;
            if(steps!=0)add(steps>STEP_MAX?STEP_MAX:steps<-STEP_MAX?-STEP_MAX:steps);
        }catch(Throwable ignored){Stage.inc(Stage.ZOOM_ERRORS);}
    }

    /** One step of a held key; false when the key is not held any more (or for too long). */
    synchronized boolean beat(){
        if(held==0||left<=0){held=0;running=false;return false;}
        left--;add(held);
        return true;
    }

    public void run(){
        try{while(beat())Thread.sleep(HOLD_GAP_MS);}
        catch(Throwable problem){synchronized(this){held=0;running=false;}}
    }

    private void add(int steps){
        if(steps>0)in=(in+steps)%100000000;else out=(out-steps)%100000000;
        Stage.set(Stage.ZOOM_IN,in);Stage.set(Stage.ZOOM_OUT,out);
        try{
            FileOutputStream file=new FileOutputStream(path);
            try{file.write(text(in,out).getBytes("US-ASCII"));}finally{file.close();}
        }catch(Throwable problem){Stage.inc(Stage.ZOOM_ERRORS);}
    }

    static String text(int in,int out){return digits(in)+" "+digits(out)+"\n";}
    private static String digits(int value){String s="0000000"+value;return s.substring(s.length()-8);}
}
