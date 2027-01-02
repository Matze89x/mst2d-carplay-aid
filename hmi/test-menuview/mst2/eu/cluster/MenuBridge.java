package mst2.eu.cluster;
/** Stand-in: takes the log lines of the menu. */
public final class MenuBridge{
    public static String log="";public static int failures;public static boolean debug;
    public static boolean debug(){return debug;}
    public static void event(String s){log+=s+"\n";}
    public static void failure(){failures++;}
    public static int reconnects;
    public static void reconnect(){reconnects++;}
    public static int zoomed;
    public static void zoom(int steps){zoomed+=steps;}
}
