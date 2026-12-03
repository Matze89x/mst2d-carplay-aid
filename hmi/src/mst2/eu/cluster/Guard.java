package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/**
 * Counterpart of the boot-loop breaker of the native parts (include/dcc_boot.h): kill switch for the HMI bundle and the confirmation of a boot.
 * The journal is 15 bytes of ASCII ("J1 O 00 - 5483\n": tag, phase, unconfirmed boots, reason, check value); the format and the check value
 * must stay identical to the C side (fixed test vectors in both tests).
 */
final class Guard {
    static final String JOURNAL="/persistence/mst2-eu-boot.dat";
    static final String STATE="/dev/shmem/mst2-eu-boot-state";
    static final String NO_JOURNAL="/dev/shmem/mst2-eu-boot-nojournal";
    private static final String[] KILL={"/dev/shmem/mst2-eu-disable","/sdc0/mst2-eu-disable","/sdc1/mst2-eu-disable"};
    private static boolean confirmed;

    private Guard(){}

    /** true: a kill switch file exists or the breaker has tripped: the bundle stays out of the way. */
    static boolean killed(){
        for(int i=0;i<KILL.length;i++){try{if(new File(KILL[i]).exists())return true;}catch(Throwable ignored){}}
        return false;
    }

    static int check(String text){
        int h=0x5A5A;
        for(int i=0;i<text.length();i++)h=(h*31+text.charAt(i))&0xFFFF;
        return h;
    }

    static String format(char phase,int boots,char reason){
        if(boots>99)boots=99;
        String head="J1 "+phase+" "+(char)('0'+boots/10)+(char)('0'+boots%10)+" "+reason+" ";
        String hex=Integer.toHexString(check(head)).toUpperCase();
        while(hex.length()<4)hex="0"+hex;
        return head+hex+"\n";
    }

    /** phase, boots, reason of a valid record, or null. */
    static Object[] parse(String text){
        if(text==null||text.length()!=15||text.charAt(14)!='\n')return null;
        char phase=text.charAt(3);
        if(phase!='P'&&phase!='O'&&phase!='T')return null;
        char tens=text.charAt(5),ones=text.charAt(6);
        if(tens<'0'||tens>'9'||ones<'0'||ones>'9')return null;
        int boots=(tens-'0')*10+(ones-'0');
        char reason=text.charAt(8);
        if(!format(phase,boots,reason).equals(text))return null;
        return new Object[]{new Character(phase),new Integer(boots),new Character(reason)};
    }

    private static String readAll(String path){
        try{
            File file=new File(path);long length=file.length();
            if(length<=0||length>64)return null;
            byte[] bytes=new byte[(int)length];FileInputStream input=new FileInputStream(file);int used=0;
            try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
            return used==bytes.length?new String(bytes,"US-ASCII"):null;
        }catch(Throwable ignored){return null;}
    }

    /**
     * The radio stayed up: confirm this install in the journal (phase O, 0 boots). Only when the native parts decided to run this boot, only an
     * existing valid journal, never a tripped one, never creates one. Returns true when the journal now says confirmed.
     */
    static boolean confirm(){
        if(confirmed)return true;
        String state=readAll(STATE);
        if(state==null||!state.startsWith("1")||new File(NO_JOURNAL).exists())return false;
        Object[] record=parse(readAll(JOURNAL));
        if(record==null||((Character)record[0]).charValue()=='T')return false;
        if(((Character)record[0]).charValue()=='O'&&((Integer)record[1]).intValue()==0){confirmed=true;return true;}
        try{
            FileOutputStream out=new FileOutputStream(JOURNAL);
            try{out.write(format('O',0,'-').getBytes("US-ASCII"));out.flush();out.getFD().sync();}finally{out.close();}
        }catch(Throwable error){return false;}
        Object[] back=parse(readAll(JOURNAL));
        confirmed=back!=null&&((Character)back[0]).charValue()=='O'&&((Integer)back[1]).intValue()==0;
        if(confirmed)System.out.println("[mst2-eu-rgi] boot confirmed (stayed up)");
        return confirmed;
    }
}
