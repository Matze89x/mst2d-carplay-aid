package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;

/* AID2 build: play and pause for the phone.
 *
 * The radio's own way (DSICarplay.postButtonEvent) knows next, back, select and the telephone keys only: play (19), pause (18) and play/pause (15) reach the CarPlay
 * program, but it sends the phone an empty key report for them. The CarPlay part of this project adds the three keys to the button device the phone is told about
 * and sends them itself (dcc_playkey.h). Between the two stands one RAM file of 11 bytes: a count of eight digits that goes up by one per key, a blank, the letter
 * of the key and a line feed. After a new start of the HMI the count goes on where the file stands, so the first key is not taken for an old one.
 * Off: /dev/shmem/mst2-eu-feat-playkey with "0" as first character (read by the CarPlay part, from the next connection on). */
final class PlayKey {
    static final char PLAY='p',PAUSE='s',TOGGLE='t';
    static String file="/dev/shmem/mst2-eu-playkey";
    private static int count=-1;
    private PlayKey(){}

    static String text(int count,char letter){
        String s="0000000"+count;
        return s.substring(s.length()-8)+" "+letter+"\n";
    }

    /** The count of a file, 0 when it is not one of ours. */
    static int count(String text){
        if(text.length()<9||text.charAt(8)!=' ')return 0;
        int value=0;
        for(int i=0;i<8;i++){char c=text.charAt(i);if(c<'0'||c>'9')return 0;value=value*10+c-'0';}
        return value;
    }

    private static int before(){
        FileInputStream in=null;
        try{
            File there=new File(file);
            if(!there.isFile())return 0;
            in=new FileInputStream(there);
            byte[] data=new byte[11];
            int n=in.read(data);
            return n<=0?0:count(new String(data,0,n,"US-ASCII"));
        }catch(Throwable ignored){return 0;
        }finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    static synchronized void send(char letter){
        if(count<0)count=before();
        count=(count+1)%100000000;
        KombiStreamRecovery.writeAtomic(file,text(count,letter));
    }
}
