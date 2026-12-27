package mst2.eu.cluster;
/** Stand-in: takes the log lines of the menu. */
public final class MenuBridge{
    public static String log="";public static int failures;
    public static void event(String s){log+=s+"\n";}
    public static void failure(){failures++;}
}
