package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/**
 * Counterpart of the boot-loop breaker of the native parts (include/dcc_boot.h): kill switch for the HMI bundle and the confirmation of a boot.
 * The journal is 15 bytes of ASCII ("J1 O 00 - 5483\n": tag, phase, unconfirmed boots, reason, check value); the format and the check value
 * must stay identical to the C side (fixed test vectors in both tests).
 *
 * The kill switch files are the same four as in include/dcc_guard.h (dcc_guard_killed): the three RAM / SD files and, since beta.25, the persistent
 * /persistence/mst2-eu-off (it survives a reset of the unit; only looked for, never created by this bundle).
 *
 * The confirmation of a boot (the radio stayed up) is tried again until it works (Confirmation: first try after 480 reader rounds, then every 40 rounds
 * (10 s), at most 12 tries in all, so no permanent writing): a single failed write must not leave a good boot unconfirmed. "Nothing to do" (already
 * confirmed, breaker tripped, no journal by design, the native parts stayed off this boot) is told apart from a failure and ends the tries at once.
 * AID2 build: a boot that the driver ended by switching the radio off is taken back from the count (takeBack, PowerOff), so short trips no longer trip the breaker.
 * A tripped breaker (journal phase T) is made visible with one event line, see reportTrip().
 */
final class Guard {
    static final String JOURNAL="/persistence/mst2-eu-boot.dat";
    static final String STATE="/dev/shmem/mst2-eu-boot-state";
    static final String NO_JOURNAL="/dev/shmem/mst2-eu-boot-nojournal";
    /** The persistent switch (the working Delphi system has the same one). Existence only, never created here. */
    static final String PERSISTENT_OFF="/persistence/mst2-eu-off";
    /** The kill switch files, the same list as dcc_guard_killed() of the native parts. */
    static final String[] KILL={"/dev/shmem/mst2-eu-disable","/sdc0/mst2-eu-disable","/sdc1/mst2-eu-disable",PERSISTENT_OFF};
    /** The one event line of a tripped breaker (the same words as the native parts). */
    static final String TRIP_EVENT="PROTECTION TRIPPED: boot-loop breaker, all parts off";
    /** Results of one try to confirm the boot (confirmStep). */
    static final int CONFIRM_RETRY=0,CONFIRM_DONE=1,CONFIRM_NOTHING=2;
    private static boolean confirmed,tripReported;

    private Guard(){}

    /** true: a kill switch file exists or the breaker has tripped (the native part then creates the RAM file): the bundle stays out of the way. */
    static boolean killed(){return anyExists(KILL);}

    /** true: at least one of the files exists. Existence only (open and close are not needed), nothing is ever created. */
    static boolean anyExists(String[] paths){
        for(int i=0;i<paths.length;i++){try{if(new File(paths[i]).exists())return true;}catch(Throwable ignored){}}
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
     * (Kept for callers that only want yes or no; the state reader uses confirmStep() through Confirmation to tell "nothing to do" from a failure.)
     */
    static boolean confirm(){return confirmStep()==CONFIRM_DONE;}

    /** One try: CONFIRM_DONE (the journal says confirmed), CONFIRM_NOTHING (nothing to do, trying again does not help) or CONFIRM_RETRY (failed or not decidable yet). */
    static int confirmStep(){
        if(confirmed)return CONFIRM_DONE;
        int result=confirmStep(STATE,JOURNAL,NO_JOURNAL);
        if(result==CONFIRM_DONE){confirmed=true;System.out.println("[mst2-eu-rgi] boot confirmed (stayed up)");}
        return result;
    }

    /**
     * The decision of one try, with the three files as parameters (so the model test can use its own files).
     *   RETRY    the verdict file of the native parts is not there (yet); the journal is missing, damaged or being rewritten right now; the write failed
     *            or the read-back differs
     *   NOTHING  the native parts stayed off this boot (verdict not "1"); no journal by design (the RAM mark says so); the breaker has tripped (phase T)
     *   DONE     the journal says O with 0 boots and no take-back digit, already or after this write (format and check value exactly as the C side)
     */
    static int confirmStep(String statePath,String journalPath,String noJournalPath){
        String state=readAll(statePath);
        if(state==null)return CONFIRM_RETRY;
        if(!state.startsWith("1")||new File(noJournalPath).exists())return CONFIRM_NOTHING;
        Object[] record=parse(readAll(journalPath));
        if(record==null)return CONFIRM_RETRY;
        char phase=((Character)record[0]).charValue();
        if(phase=='T')return CONFIRM_NOTHING;
        // beta.51: only a clean record is "already confirmed"; after a take-back it reads "O 00 <digit>" and the digit has to be cleared by this write
        if(phase=='O'&&((Integer)record[1]).intValue()==0&&((Character)record[2]).charValue()=='-')return CONFIRM_DONE;
        try{
            FileOutputStream out=new FileOutputStream(journalPath);
            try{out.write(format('O',0,'-').getBytes("US-ASCII"));out.flush();out.getFD().sync();}finally{out.close();}
        }catch(Throwable error){return CONFIRM_RETRY;}
        Object[] back=parse(readAll(journalPath));
        return back!=null&&((Character)back[0]).charValue()=='O'&&((Integer)back[1]).intValue()==0&&((Character)back[2]).charValue()=='-'?CONFIRM_DONE:CONFIRM_RETRY;
    }

    /** At most this many boots in a row may be taken back (counted in the "reason" character of the journal, which the C side keeps and a confirmed boot clears). */
    static final int TAKE_BACKS=9;

    /**
     * The driver switched the radio off before the boot was confirmed (PowerOff): this boot is no sign of a crash and is taken back from the count. Only when the native parts
     * decided to run this boot, only a valid journal with an open boot, never a tripped one, never creates one. After TAKE_BACKS in a row without one confirmed boot the
     * boots count again: a radio that crashes and starts with the ignition off must not go on for ever. True: written and read back.
     */
    static boolean takeBack(){return !confirmed&&takeBack(STATE,JOURNAL,NO_JOURNAL);}

    static boolean takeBack(String statePath,String journalPath,String noJournalPath){
        String state=readAll(statePath);
        if(state==null||!state.startsWith("1")||new File(noJournalPath).exists())return false;
        Object[] record=parse(readAll(journalPath));
        if(record==null)return false;
        char phase=((Character)record[0]).charValue(),reason=((Character)record[2]).charValue();
        int boots=((Integer)record[1]).intValue(),before=reason>='1'&&reason<='9'?reason-'0':0;
        if(phase=='T'||boots<=0||before>=TAKE_BACKS)return false;
        String wanted=format(phase,boots-1,(char)('1'+before));
        try{
            FileOutputStream out=new FileOutputStream(journalPath);
            try{out.write(wanted.getBytes("US-ASCII"));out.flush();out.getFD().sync();}finally{out.close();}
        }catch(Throwable error){return false;}
        return wanted.equals(readAll(journalPath));
    }

    /** true: the text is a valid journal record of phase T (the breaker tripped: every part stays off until the install is renewed). */
    static boolean isTripped(String journalText){
        Object[] record=parse(journalText);
        return record!=null&&((Character)record[0]).charValue()=='T';
    }

    /**
     * Makes a tripped breaker visible: when the journal says phase T, ONE event line (TRIP_EVENT) goes to the shared event log and the counter
     * protection_tripped_seen is set; every further call does nothing. Only reads the journal, never writes it. Returns true when this call wrote the line.
     */
    static boolean reportTrip(){
        if(tripReported)return false;
        boolean wrote=reportTrip(readAll(JOURNAL));
        if(wrote)System.out.println("[mst2-eu-rgi] "+TRIP_EVENT);
        return wrote;
    }

    /** The same with the journal text given (model test). The line is written once per run of the bundle, however often this is asked. */
    static synchronized boolean reportTrip(String journalText){
        if(tripReported||!isTripped(journalText))return false;
        tripReported=true;
        Stage.set(Stage.PROTECTION_TRIPPED_SEEN,1);
        Stage.event(TRIP_EVENT);
        return true;
    }

    /**
     * Schedule and bookkeeping of the repeated confirmation. The first try is due at tick <code>first</code> (480 rounds of 250 ms: two minutes up),
     * a failed try is repeated EVERY_TICKS later (40 rounds: 10 s), at most MAX_TRIES tries in all; then it gives up (counter and one event line) and
     * never writes again. DONE and NOTHING end it at once. Counters: boot_confirm_tries (tries made), boot_confirm_gave_up (1 = gave up),
     * boot_confirmed (1 = the journal says confirmed).
     */
    static final class Confirmation {
        static final int EVERY_TICKS=40,MAX_TRIES=12;
        private int next,tries;
        private boolean ended,gaveUp;

        Confirmation(int first){next=first;}

        /** true: a try is due at this tick (never again after it ended). */
        boolean due(int ticks){return !ended&&ticks>=next;}

        /** Makes the try that is due: the journal is looked at, the counters follow; "nothing to do" because of a tripped breaker makes that visible. */
        void attempt(int ticks){
            int result;
            try{result=confirmStep();}catch(Throwable error){result=CONFIRM_RETRY;}
            result(ticks,result);
            if(result==CONFIRM_NOTHING){try{reportTrip();}catch(Throwable ignored){}}
        }

        /** Takes the result of the try made at this tick. */
        void result(int ticks,int result){
            if(ended)return;
            tries++;
            Stage.set(Stage.BOOT_CONFIRM_TRIES,tries);
            if(result==CONFIRM_DONE){
                ended=true;
                Stage.set(Stage.BOOT_CONFIRMED,1);
                if(tries>1)Stage.event("boot confirmed (stayed up) at try "+tries);
            }else if(result==CONFIRM_NOTHING){
                ended=true;
            }else if(tries>=MAX_TRIES){
                ended=true;gaveUp=true;
                Stage.set(Stage.BOOT_CONFIRM_GAVE_UP,1);
                Stage.event("boot confirmation given up after "+tries+" tries");
            }else{
                next=ticks+EVERY_TICKS;
            }
        }

        boolean ended(){return ended;}
        boolean gaveUp(){return gaveUp;}
        int tries(){return tries;}
    }
}
