package mst2.eu.cluster;

/* The few things the menu (package mst2.eu.menu, own folder third_party/tetesh-mod-menu, own licence) may ask of this bundle. Never throws. */
public final class MenuBridge {
    private static int failures;
    private MenuBridge(){}

    public static boolean killed(){try{return Guard.killed();}catch(Throwable error){return true;}}
    public static void event(String text){try{Stage.event(text);}catch(Throwable ignored){}}
    public static synchronized void failure(){if(failures<Integer.MAX_VALUE)failures++;}
    public static synchronized int failures(){return failures;}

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
