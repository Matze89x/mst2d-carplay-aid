package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/** 0.5.2.10: the rule of the automatic map view and its two files. */
public final class AutoViewCheck {
    private static int n;
    private static void ok(boolean value,String what){n++;if(!value)throw new RuntimeException(what);}
    private static void put(File f,String t)throws Exception{FileOutputStream o=new FileOutputStream(f);o.write(t.getBytes("US-ASCII"));o.close();}
    private static String get(File f)throws Exception{if(!f.isFile())return null;byte[] b=new byte[16];FileInputStream i=new FileInputStream(f);int k=i.read(b);i.close();return k<=0?"":new String(b,0,k,"US-ASCII");}
    public static void main(String[] args)throws Exception{
        // 0.5.2.21: the whole circle. With "Automatic" the phone starts with its cards; while it draws cards the arrows of the radio are held back. Turn data that
        // may be drawn must still lead to the map alone - else the cards would stay for ever and the cluster would never get its arrows.
        {AutoView.Rule loop=new AutoView.Rule();char view='c';long t=0;
        for(int i=0;i<10;i++,t+=2000){boolean heldBack=view=='c';loop.note(AutoView.arrowsPossible(true,heldBack),t);char w=loop.tick(true,t);if(w=='m'||w=='c')view=w;}
        ok(view=='m',"automatic, turn data arrive while the phone draws its cards: the map alone is asked for (the arrows are not waited for)");
        boolean heldNow=view=='c';ok(!heldNow,"and with the map alone the arrows are no longer held back");
        for(int i=0;i<3;i++,t+=2000){loop.note(AutoView.arrowsPossible(false,false),t);char w=loop.tick(true,t);if(w=='m'||w=='c')view=w;}
        ok(view=='m',"no turn data for a few seconds: the map alone stays");
        for(int i=0;i<4;i++,t+=2000){loop.note(AutoView.arrowsPossible(false,false),t);char w=loop.tick(true,t);if(w=='m'||w=='c')view=w;}
        ok(view=='c',"more than ten seconds without turn data: the cards of the phone again");
        ok(!AutoView.arrowsPossible(false,true)&&!AutoView.arrowsPossible(false,false),"no turn data: no arrows possible");}
        AutoView.Rule r=new AutoView.Rule();
        ok(r.tick(false,0)==0,"not automatic: nothing");
        ok(r.tick(true,0)=='c'&&r.tick(true,2000)==0,"automatic, no arrows yet: the map with instructions, told once");
        r.note(true,3000);ok(r.tick(true,4000)=='m'&&r.tick(true,6000)==0,"arrows of the radio: the map alone at once, told once");
        r.note(false,7000);ok(r.tick(true,8000)==0&&r.tick(true,16000)==0,"arrows gone for less than ten seconds: nothing changes");
        r.note(true,16500);r.note(false,17000);ok(r.tick(true,26000)==0,"a gap starts anew after arrows came back");
        ok(r.tick(true,27000)=='c'&&r.tick(true,29000)==0,"ten seconds without arrows: back to the instructions of the phone");
        r.note(false,30000);ok(r.tick(true,31000)==0,"taken back again: nothing new");
        r.note(true,32000);ok(r.tick(true,32000)=='m',"arrows again: the map alone");
        ok(r.tick(false,33000)=='x'&&r.tick(false,34000)==0,"the choice changed: the file goes, once");
        ok(r.tick(true,35000)=='m',"automatic again while the arrows are shown: the map alone");
        r=new AutoView.Rule();r.note(false,0);ok(r.tick(true,1)=='c',"first tick without arrows: instructions at once, no wait");

        File dir=new File(System.getProperty("java.io.tmpdir"),"autoview-"+System.currentTimeMillis());ok(dir.mkdirs(),"folder");
        File choice=new File(dir,"cards.mode"),fixed=new File(dir,"fixed.mode"),file=new File(dir,"cards.auto");
        AutoView.CHOICE=choice.getPath();AutoView.CHOICE_FIXED=fixed.getPath();AutoView.FILE=file.getPath();
        ok(!AutoView.automatic(),"no file: not automatic");
        put(choice,"c\n");AutoView.guidance(true);AutoView.poll(false);ok(!file.exists(),"another choice: nothing is written");
        put(choice,"auto\n");ok(AutoView.automatic(),"the menu says auto");
        AutoView.poll(false);ok("m\n".equals(get(file)),"automatic with arrows: m in the file");
        file.delete();AutoView.poll(false);ok(!file.exists(),"nothing new: not written again");
        put(choice,"m\n");AutoView.poll(false);ok(!file.exists()&&!AutoView.automatic(),"the choice left automatic");
        choice.delete();put(fixed," auto\n");ok(AutoView.automatic(),"no RAM file: the copy in the own folder counts");
        AutoView.poll(false);ok("m\n".equals(get(file)),"written again after the choice came back");
        AutoView.poll(true);ok(!file.exists(),"protection switch: the file goes");
        file.delete();choice.delete();fixed.delete();dir.delete();
        System.out.println("AUTO VIEW TESTS PASSED ("+n+" checks)");
    }
}
