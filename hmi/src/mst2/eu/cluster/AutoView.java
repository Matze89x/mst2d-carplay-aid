package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/** 0.5.2.10: the choice "Automatic" of the menu row "Map view".
 *
 * While the radio shows its own arrows (turn data of the phone arrive and are drawn by the cluster) the instruction card of the phone says the same a second
 * time in the middle of the map. With "Automatic" the phone is then asked for the map alone; when no turn data arrive (a map app that sends none, the arrows
 * switched off, no route) it is asked for the map with its instruction cards. The receiver part reads the result from the RAM file FILE (one letter, m or c)
 * when the file of the menu row says "auto"; it notices a change while a session runs and tells the phone the new form of the second display.
 *
 * To the map alone at once; back to the cards only after BACK_MS without arrows, so that a short gap (new route, a silent stretch) does not flip the picture.
 * Nothing is written while the choice is not "Automatic". */
final class AutoView {
    static String CHOICE="/dev/shmem/mst2-eu-cards.mode",CHOICE_FIXED="/extbin/apps/mst2-eu-carplay-maps/cards.mode",FILE="/dev/shmem/mst2-eu-cards.auto";
    static final long BACK_MS=10000;
    private static final int NOTES=6;
    private static final Rule RULE=new Rule();
    private static int notes;
    private AutoView(){}

    /** The pure rule: what is to be written now. */
    static final class Rule {
        private boolean arrows;private long since=-1;private char told;
        /** The radio shows its arrows now (true) or took them back (false). */
        synchronized void note(boolean shown,long now){if(since<0||shown!=arrows){arrows=shown;since=now;}}
        /** 'm' or 'c': write this letter; 'x': the choice is not automatic any more, remove the file; 0: nothing new. */
        synchronized char tick(boolean automatic,long now){
            if(!automatic){char was=told;told=0;return was!=0?'x':0;}
            char want=arrows?'m':told==0||since<0||now-since>=BACK_MS?'c':told;
            if(want==told)return 0;
            told=want;return want;
        }
    }

    /** 0.5.2.21: what counts as "the radio can show its arrows": turn data of the phone that may be drawn arrive. Whether they are held back right now
     *  because the phone draws its own cards (heldBack) must NOT count: with "Automatic" the phone starts with its cards, the arrows are held back for
     *  exactly that reason, and a rule that waited for shown arrows would never leave the cards (the fault of 0.5.2.10 to 0.5.2.20, found by reading). */
    static boolean arrowsPossible(boolean drawable,boolean heldBack){return drawable;}

    /** 0.5.3.7: does the radio have a symbol to draw for this state? The rule of the owner: a statement of the phone is either in the cluster or in the map,
     *  never nowhere. "Turn data arrive" (publishable) is not enough for that: a route whose maneuver type the radio has no symbol for (unknown, -1, above
     *  the table) gives an empty row, and a state that only holds the last frame (no route any more, rerouting) holds nothing when nothing was drawn before.
     *  In those cases the cards of the phone must stay. before: the answer for the state before this one (what a held frame goes back to). */
    static boolean symbolFor(Snapshot s,boolean before){
        if(s==null||!s.publishable())return false;
        if(s.state==Snapshot.ROUTE_ARRIVED)return true;                       // the destination flag
        if(s.state==Snapshot.ROUTE_SET)return Maneuver.from(s)!=null;         // an arrow, or "follow the road" while the turn is far
        return before;                                                       // ROUTE_NONE / ROUTE_REROUTING: the last frame is held, if there was one
    }
    private static boolean lastSymbol;
    /** The chain hands a state over (why = ArrowChain.WHY_NONE when it is one that may be drawn). */
    static boolean drawable(Snapshot s,int why){return drawable(s,why,null);}
    /** 0.5.3.8: shown = the frame the cluster has right now. With the menu choice "Straight-ahead arrow: never / from 5, 3, 1 km" the plan writes NO symbol
     *  while the turn is far (the driver's own choice for the cluster). Then the statement must be in the map: the cards of the phone are asked for, and the
     *  map alone again as soon as the arrow of the turn is written. The frame is the one of the state before (it is written on another thread); the ten
     *  seconds the rule waits before it goes back to the cards are far longer than that. */
    static boolean drawable(Snapshot s,int why,Snapshot.Frame shown){lastSymbol=why==ArrowChain.WHY_NONE&&symbolFor(s,lastSymbol);return lastSymbol&&!hiddenByChoice(shown);}
    /** true: the frame is the empty row of a turn that is still far, hidden by the menu choice (not the empty row of an unknown type). */
    static boolean hiddenByChoice(Snapshot.Frame shown){return shown!=null&&shown.gated&&shown.main==0;}
    /** What was shown is taken back. */
    static void forget(){lastSymbol=false;}

    /** From the arrow chain: turn data that the radio can show arrive (true) or what was shown is taken back (false). Never throws. */
    static void guidance(boolean shown){try{RULE.note(shown,System.currentTimeMillis());}catch(Throwable ignored){}}

    /** Every 2 s from the switchboard. */
    static void poll(boolean killed){
        try{
            char what=RULE.tick(!killed&&automatic(),System.currentTimeMillis());
            if(what==0)return;
            if(what=='x'){new File(FILE).delete();return;}
            if(!write(FILE,what+"\n"))return;
            if(notes++<NOTES)Stage.event("automatic view: "+(what=='m'?"map only, the radio shows its arrows":"map with instructions, no arrows of the radio"));
        }catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
    }

    /** true: the menu row "Map view" says automatic (the RAM file first, the copy in the own folder second, as the receiver part reads it). */
    static boolean automatic(){
        int c=first(CHOICE);
        if(c<0)c=first(CHOICE_FIXED);
        return c=='a'||c=='A';
    }

    /** Through a temporary file and a rename where that works, so that the receiver part never reads half a file.
     *  0.5.3.19: where the rename does not work the file is written directly. A log of 0.5.2 from a car with "Automatic" showed neither this file nor the
     *  note of the first write, although the round ran and the choice said auto: most likely a file in /dev/shmem cannot be renamed on the radio (our other writers there write directly or fall back to it), so nothing was ever
     *  written and the phone kept its instruction cards beside the arrow of the cluster. The file is two bytes; the reader takes the first one. */
    static boolean canRename=true;                       // for the tests: false = behave like the RAM folder of the radio
    private static boolean write(String path,String text){
        try{
            byte[] bytes=text.getBytes("US-ASCII");
            File file=new File(path),tmp=new File(path+".tmp");
            try{
                FileOutputStream out=new FileOutputStream(tmp);
                try{out.write(bytes);}finally{out.close();}
                if(canRename&&tmp.renameTo(file))return true;
            }catch(Throwable noTemporaryFile){}
            tmp.delete();
            FileOutputStream direct=new FileOutputStream(file);
            try{direct.write(bytes);}finally{direct.close();}
            return true;
        }catch(Throwable ignored){return false;}
    }

    private static int first(String path){
        FileInputStream in=null;
        try{
            File file=new File(path);
            if(!file.isFile())return -1;
            in=new FileInputStream(file);
            int c=in.read();
            while(c==' '||c=='\t'||c=='\r'||c=='\n')c=in.read();
            return c;
        }catch(Throwable ignored){return -1;
        }finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }
}
