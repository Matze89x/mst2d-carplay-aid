package mst2.eu.cluster;

import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/* AID2 build: "save the logs to the card" of the menu. An error is seen, the card is put in, the key is pressed: the state files of this very start are copied, no restart needed.
 *
 * Copied are only files of this project (mst2-eu-* in RAM and on the persistence partition) into a new folder <card>/logs-from-menu/run-N; then, when the shell is there, the
 * list of processes and the system log. A card that is not writable is asked once to be (mount -uw, the same words the card script uses). Everything runs in a thread of its
 * own; nothing is deleted and nothing outside that folder is written. An empty folder counts as "no card": without a card the name may still be there.
 *
 * beta.45, nothing private onto the card: the working file of the arrows holds street names while a route runs (lines street=, after=, say=), and the system log of the
 * radio can hold single lines with the position of the car (the GPS sentences the radio sends to the phone). Those lines are left out while copying, and so is every line
 * of the system log with a token shaped like a vehicle identification number (17 characters). The system log is first written to RAM and only the filtered copy reaches the
 * card; a line longer than LINE_MAX is left out as well. The files on the radio itself are not changed. */
final class LogSaver implements Runnable {
    static final String[] CARDS={"/sdc1","/sdc2"},FROM={"/dev/shmem","/persistence"};
    static final String FOLDER="logs-from-menu",ENTRY="run-";
    static final long FILE_MAX=2*1024*1024,ALL_MAX=24*1024*1024;
    static final int NONE=0,SAVING=1,SAVED=2,NO_CARD=3,FAILED=4;
    static final int RAW=0,STATE=1,SYSTEM=2,LINE_MAX=8192;
    /** 0.5.1.13: what is installed ("train version", written by the installer) goes into every saved folder, so a report names its version by itself. */
    static final String MARKER="/extbin/apps/mst2-eu-carplay-maps/.installed",VERSION_NAME="mst2-eu-version.txt";
    static final String STATE_NAME="mst2-eu-rgi.state",SYSTEM_RAW="/dev/shmem/mst2-eu-syslog.tmp",SYSTEM_NAME="dziennik-systemu.txt";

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
                    version(new File(MARKER),into);
                    File raw=new File(SYSTEM_RAW);
                    try{
                        shell("cd "+into.getPath()+" && { pidin; } > procesy.txt 2>&1; sloginfo > "+SYSTEM_RAW+" 2>&1; sync",12000);
                        if(raw.isFile())copy(raw,new File(into,SYSTEM_NAME),SYSTEM);
                    }finally{raw.delete();}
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

    static boolean wanted(String name){return name.startsWith("mst2-eu-")&&!SYSTEM_RAW.endsWith("/"+name)&&!Debug.RAM.endsWith("/"+name);}   // not the empty RAM mark of the debug switch (beta.51)

    /** How a file is copied: the working file of the arrows without its street lines, everything else of this project as it is. */
    static int kind(String name){return STATE_NAME.equals(name)?STATE:RAW;}

    /** true when this line (without its end) must not reach the card. */
    static boolean hidden(byte[] line,int length,int kind){
        if(kind==STATE)return starts(line,length,"street=")||starts(line,length,"after=")||starts(line,length,"say=");
        if(kind!=SYSTEM)return false;
        int run=0;boolean fits=true;
        for(int i=0;i<=length;i++){
            int c=i<length?line[i]&255:' ';
            boolean word=c>='0'&&c<='9'||c>='A'&&c<='Z'||c>='a'&&c<='z';
            if(word){run++;if(c>='a'||c=='I'||c=='O'||c=='Q')fits=false;}
            else{if(run==17&&fits)return true;run=0;fits=true;}
            if(c=='$'&&i+2<length&&(line[i+1]=='G'&&(line[i+2]=='P'||line[i+2]=='N')||line[i+1]=='P'&&line[i+2]=='A'))return true;
            if(c=='N'&&i+3<length&&line[i+1]=='M'&&line[i+2]=='E'&&line[i+3]=='A')return true;
        }
        return false;
    }
    private static boolean starts(byte[] line,int length,String with){
        if(length<with.length())return false;
        for(int i=0;i<with.length();i++)if(line[i]!=(byte)with.charAt(i))return false;
        return true;
    }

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
                if(copy(file,new File(into,names[k]),kind(names[k])))copied++;
            }
        }
        return copied>0?into:null;
    }

    /** The installer's mark as VERSION_NAME into the folder. Only a small plain file is taken; a missing mark is no fault. */
    static boolean version(File marker,File into){
        try{return marker.isFile()&&marker.length()>0&&marker.length()<=256&&copy(marker,new File(into,VERSION_NAME),RAW);}catch(Throwable error){return false;}
    }

    /** Copies a file; kind STATE or SYSTEM: line by line, without the lines that must not reach the card. A copy that fails half way is removed. */
    static boolean copy(File from,File to,int kind){
        FileInputStream in=null;FileOutputStream out=null;boolean whole=false;
        try{
            in=new FileInputStream(from);out=new FileOutputStream(to);
            byte[] data=new byte[16384];long all=0;
            if(kind==RAW){
                for(int n=in.read(data);n>0&&all<=FILE_MAX;n=in.read(data)){out.write(data,0,n);all+=n;}
                out.flush();
            }else{
                BufferedOutputStream clean=new BufferedOutputStream(out,16384);
                byte[] line=new byte[LINE_MAX];int used=0;boolean over=false;
                for(int n=in.read(data);n>0&&all<=FILE_MAX;n=in.read(data)){
                    all+=n;
                    for(int i=0;i<n;i++){
                        byte b=data[i];
                        if(b=='\n'){
                            if(!over&&!hidden(line,used,kind)){clean.write(line,0,used);clean.write('\n');}
                            used=0;over=false;
                        }else if(used<LINE_MAX)line[used++]=b;
                        else over=true;
                    }
                }
                if(used>0&&!over&&!hidden(line,used,kind))clean.write(line,0,used);
                clean.flush();
            }
            out.getFD().sync();
            whole=true;return true;
        }catch(Throwable error){return false;
        }finally{
            if(in!=null)try{in.close();}catch(Throwable ignored){}
            if(out!=null)try{out.close();}catch(Throwable ignored){}
            if(!whole&&kind!=RAW)try{to.delete();}catch(Throwable ignored){}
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
