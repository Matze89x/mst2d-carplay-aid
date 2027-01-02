package mst2.eu.cluster;

/* The few things the menu (package mst2.eu.menu, own folder third_party/tetesh-mod-menu, own licence) may ask of this bundle. Never throws. */
public final class MenuBridge {
    private static int failures;
    private MenuBridge(){}

    public static boolean killed(){try{return Guard.killed();}catch(Throwable error){return true;}}
    /** true: the debug file is on the card (0.5.2.7: the menu asks before it looks at screens for its record). */
    public static boolean debug(){try{return Debug.on();}catch(Throwable error){return false;}}
    public static void event(String text){try{Stage.event(text);}catch(Throwable ignored){}}
    public static synchronized void failure(){if(failures<Integer.MAX_VALUE)failures++;}
    public static synchronized int failures(){return failures;}

    /** Settings the phone hears only when it connects were changed: the radio ends the connection and starts it again. */
    public static void reconnect(){try{Reconnect.request();}catch(Throwable error){event("reconnect: not possible here: "+error);}}

    /** Copies the state files of this start to the card in the reader; done is run from another thread. */
    public static void saveLogs(Runnable done){try{LogSaver.start(done);}catch(Throwable error){event("logs to the card: not possible here: "+error);}}
    /** "saving", "saved", "nocard", "failed" or an empty text; and the folder of the last save. */
    public static String logState(){try{return LogSaver.state();}catch(Throwable error){return "";}}
    public static String logEntry(){try{return LogSaver.entry();}catch(Throwable error){return "";}}


    /** 0.5.3.14: a zoom row of the menu was pressed (above 0 in, below 0 out): the same way as the zoom keys of the steering wheel. */
    public static void zoom(int steps){try{int go=WheelZoom.menuSteps(steps,WheelZoom.switchHead());if(go!=0){Stage.inc(Stage.ZOOM_MENU);WheelZoom.asked(go);}}catch(Throwable error){event("zoom from the menu: not possible here: "+error);}}

    /** 0.5.3.24: the tile of the main menu wants the App-Connect page of the radio. Asked for the way the radio's own parts ask for a content.
     *  false: not asked - a phone is connected (that content is the CarPlay screen itself then), or it is not possible here. */
    public static boolean appConnect(){
        try{
            if(ClusterCarPlay.connectedState()!=ClusterCarPlay.CONN_NO)return false;      // not known counts as connected
            if(!Asl.enqueue(new Runnable(){public void run(){ScreenDoor.request(ContentGate.CARPLAY_CONTENT);}}))return false;
            event("tile: the App-Connect page is asked for");
            return true;
        }catch(Throwable error){event("tile: the way to App-Connect is not possible here: "+error);return false;}
    }

    /** Pairs of key and value for the status page of the menu. */
    public static String[] status(){
        String track="";
        try{track=TrackText.shown();}catch(Throwable ignored){}
        String guidance="0";
        try{guidance=Integer.toString(Stage.get(Stage.STATE_PUBLISHED));}catch(Throwable ignored){}
        String cover="none";
        try{cover=TrackText.coverState();}catch(Throwable ignored){}
        return new String[]{"status.protection",killed()?"on":"off","status.guidance",guidance,"status.track",track,"status.cover",cover,"status.failures",Integer.toString(failures())};
    }
}
