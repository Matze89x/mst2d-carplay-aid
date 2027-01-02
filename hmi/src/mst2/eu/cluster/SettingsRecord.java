package mst2.eu.cluster;

/* 0.5.3.12, a record only, and only with the debug file: every setting of the menu with the value that counts right now, in one RAM file. The card script copies
 * every mst2-eu-* file of the RAM disk, so a log folder from a car then shows all settings at one glance, also the ones nobody changed (a log folder held them
 * only as single files, and not the unchanged ones). Looked at once a minute, written on a change. Fixed words and numbers only. Changes no setting. */
final class SettingsRecord {
    static final String FILE="/dev/shmem/mst2-eu-settings.txt";
    static final int EVERY=30;                    // rounds of the switchboard (2 s each)
    private static String last;
    private static int round;
    private SettingsRecord(){}

    /** true = the text is new and was written to path. A write that fails is tried again at the next look. */
    static synchronized boolean take(String text,String path){
        if(text==null||text.equals(last))return false;
        try{
            java.io.FileOutputStream out=new java.io.FileOutputStream(path);
            try{out.write(text.getBytes("ISO-8859-1"));}finally{out.close();}
        }catch(Throwable problem){return false;}
        last=text;
        return true;
    }

    /** Every 2 s from the switchboard. */
    static void poll(){
        if(!Debug.on())return;
        synchronized(SettingsRecord.class){if(round++%EVERY!=0)return;}
        take(mst2.eu.menu.MenuSettings.summary(),FILE);
    }

    static synchronized void forget(){last=null;round=0;}      // for the tests
}
