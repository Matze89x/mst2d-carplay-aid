package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/* AID2 build: "save the logs to the card" of the menu. An error is seen, the card is put in, the key is pressed: the state files of this very start are copied, no restart needed.
 *
 * Copied are only files of this project (mst2-eu-* in RAM and on the persistence partition) into a new folder <card>/logi-z-menu/zapis-N; then, when the shell is there, the
 * list of processes and the system log. A card that is not writable is asked once to be (mount -uw, the same words the card script uses). Everything runs in a thread of its
 * own; nothing is deleted and nothing outside that folder is written. An empty folder counts as "no card": without a card the name may still be there. */
final class LogSaver implements Runnable {
    static final String[] CARDS={"/sdc1","/sdc2"},FROM={"/dev/shmem","/persistence"};
    static final String FOLDER="logi-z-menu",ENTRY="zapis-";
    static final long FILE_MAX=2*1024*1024,ALL_MAX=24*1024*1024;
    static final int NONE=0,SAVING=1,SAVED=2,NO_CARD=3,FAILED=4;

    private static volatile int state=NONE;
    private static volatile String entry="";
    private static boolean busy;
    private final Runnable done;
    private LogSaver(Runnable done){this.done=done;}

    /** Starts once; a second call while it runs does nothing. done is run in the thread of this class when the result is there. */
    static synchronized void start(Runnable done){
        if(busy)return;
        busy=true;state=SAVING;entry="";
        Thread thread=new Thread(new LogSaver(done),"mst2-eu-logs");
        thread.setDaemon(true);thread.start();
    }

    /** "saving", "saved", "nocard", "failed" or an empty text. */
    static String state(){int now=state;return now==SAVING?"saving":now==SAVED?"saved":now==NO_CARD?"nocard":now==FAILED?"failed":"";}
    /** The folder of the last successful save, or an empty text. */
    static String entry(){return entry;}

    public void run(){
        int result=FAILED;
        try{
            Stage.write();
            File card=card(CARDS);
            if(card==null)result=NO_CARD;
            else{
                File into=save(card,FROM);
                if(into==null){shell("mount -uw "+card.getPath(),4000);into=save(card,FROM);}
                if(into!=null){
                    entry=into.getName();result=SAVED;
                    shell("cd "+into.getPath()+" && { pidin; } > procesy.txt 2>&1; sloginfo > dziennik-systemu.txt 2>&1; sync",12000);
                }
            }
        }catch(Throwable error){Stage.event("logs to the card failed: "+error);}
        Stage.event("logs to the card: "+(result==SAVED?entry:result==NO_CARD?"no card":"failed"));
        synchronized(LogSaver.class){state=result;busy=false;}
        try{if(done!=null)done.run();}catch(Throwable ignored){}
    }

    /** The first folder that is a card with something on it, or null. */
    static File card(String[] roots){
        for(int i=0;i<roots.length;i++){
            try{
                File root=new File(roots[i]);
                String[] names=root.isDirectory()?root.list():null;
                if(names!=null&&names.length>0)return root;
            }catch(Throwable ignored){}
        }
        return null;
    }

    static boolean wanted(String name){return name.startsWith("mst2-eu-")&&!name.startsWith("mst2-eu-egg");}

    /** Copies into a new folder. The folder when at least one file arrived whole, else null. */
    static File save(File card,String[] from){
        File all=new File(card,FOLDER);
        if(!all.isDirectory()&&!all.mkdir())return null;
        int number=1;
        while(number<1000&&new File(all,ENTRY+number).exists())number++;
        File into=new File(all,ENTRY+number);
        if(!into.mkdir())return null;
        int copied=0;long left=ALL_MAX;
        for(int i=0;i<from.length;i++){
            String[] names=new File(from[i]).list();
            for(int k=0;names!=null&&k<names.length;k++){
                File file=new File(from[i],names[k]);
                if(!wanted(names[k])||!file.isFile()||file.length()>FILE_MAX||file.length()>left)continue;
                left-=file.length();
                if(copy(file,new File(into,names[k])))copied++;
            }
        }
        return copied>0?into:null;
    }

    private static boolean copy(File from,File to){
        FileInputStream in=null;FileOutputStream out=null;
        try{
            in=new FileInputStream(from);out=new FileOutputStream(to);
            byte[] data=new byte[16384];long all=0;
            for(int n=in.read(data);n>0&&all<=FILE_MAX;n=in.read(data)){out.write(data,0,n);all+=n;}
            out.flush();out.getFD().sync();
            return true;
        }catch(Throwable error){return false;
        }finally{
            if(in!=null)try{in.close();}catch(Throwable ignored){}
            if(out!=null)try{out.close();}catch(Throwable ignored){}
        }
    }

    /** One line for the shell, at most so many milliseconds; what goes wrong here is no failure. */
    private static void shell(String line,int most){
        try{
            Process process=Runtime.getRuntime().exec(new String[]{"/bin/sh","-c",line});
            for(int waited=0;waited<most;waited+=100){
                try{process.exitValue();return;}catch(IllegalThreadStateException runs){Thread.sleep(100);}
            }
            process.destroy();
        }catch(Throwable error){Stage.event("logs to the card: no shell: "+error);}
    }
}
