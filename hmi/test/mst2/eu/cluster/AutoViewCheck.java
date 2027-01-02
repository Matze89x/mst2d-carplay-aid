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
    private static final class NullSink implements Snapshot.Sink {
        public void maneuverRow(int main,int direction,String sides){}
        public void distanceToNextManeuver(int distance,boolean barOn,int bar){}
        public void turnToInfo(String street,String sign){}
        public void remainingTime(long seconds){}
        public void remainingTimeUnknown(){}
        public void distanceToDestination(int meters){}
        public void laneGuidance(LaneData[] lanes,boolean on){}
        public void routeState(int value){}
    }
    private static String st(int active,int state,int type,int dist){return "active="+active+"\nstate="+state+"\ntype="+type+"\nangle=90\nlht=0\nroads=-90,0\ndist="+dist+"\nstep=1000\nstreet=Teststrasse\nafter=Beispielweg\nrtt=900\ndest=12000\neta=-1\nmstate=3\njunction=-1\nlanes=0\n";}

    /** 0.5.3.7: the list of all situations. One row: name, the state of the phone, whether a drawn state came before, and where the statement must be:
     *  'k' in the cluster (a symbol is written there, the phone is asked for the map alone), 'm' in the map (nothing is written, the cards of the phone stay).
     *  Each row is checked twice: the rule of the automatic view, and what the real plan writes for the cluster - the two must agree. */
    private static void situations()throws Exception{
        Object[][] rows={
            {"no route, relay silent",                       st(0,0,-1,-1),   Boolean.FALSE,"m"},
            {"route is calculated (state 3)",                st(1,3,-1,-1),   Boolean.FALSE,"m"},
            {"the phone locates (state 4)",                  st(1,4,-1,-1),   Boolean.FALSE,"m"},
            {"on the way to the route (state 6)",            st(1,6,11,20),   Boolean.FALSE,"m"},
            {"route set, type not known yet (-1)",           st(1,1,-1,300),  Boolean.FALSE,"m"},
            {"route set, a type above the table (99)",       st(1,1,99,300),  Boolean.FALSE,"m"},
            {"route set, right turn near",                   st(1,1,2,150),   Boolean.FALSE,"k"},
            {"route set, right turn far (follow the road)",  st(1,1,2,9000),  Boolean.FALSE,"k"},
            {"route set, right turn, no distance (start)",   st(1,1,2,-1),    Boolean.FALSE,"k"},
            {"route set, roundabout",                        st(1,1,6,200),   Boolean.FALSE,"k"},
            {"route set, follow the road",                   st(1,1,5,4000),  Boolean.FALSE,"k"},
            {"arrived (state 2)",                            st(1,2,12,0),    Boolean.FALSE,"k"},
            {"rerouting after a drawn turn",                 st(1,5,2,150),   Boolean.TRUE, "k"},
            {"rerouting, nothing drawn before",              st(1,5,2,150),   Boolean.FALSE,"m"},
            {"route ended, last frame held",                 st(1,0,2,150),   Boolean.TRUE, "k"},
            {"route ended, nothing drawn before",            st(1,0,2,150),   Boolean.FALSE,"m"},
            {"a route of an app the relay does not pass on", st(0,1,2,150),   Boolean.FALSE,"m"},
        };
        for(int i=0;i<rows.length;i++){
            String name=(String)rows[i][0];Snapshot s=Snapshot.parse((String)rows[i][1]);boolean before=((Boolean)rows[i][2]).booleanValue();boolean cluster="k".equals(rows[i][3]);
            ok(AutoView.symbolFor(s,before)==cluster,"situation \""+name+"\": the rule says "+(cluster?"cluster":"map"));
            Snapshot.Plan plan=new Snapshot.Plan();long t=36000000L;
            if(before)plan.apply(Snapshot.parse(st(1,1,2,150)),false,false,t,new NullSink());
            plan.apply(s,false,false,t+1000,new NullSink());
            boolean symbol=plan.last()!=null&&plan.last().main!=0;
            ok(symbol==cluster,"situation \""+name+"\": the plan "+(cluster?"writes a symbol":"writes no symbol")+" for the cluster");
        }
        // 0.5.3.8: the menu choice for the straight-ahead arrow. name, choice (metres; -1 always, 0 never), distance of the turn, where the statement must be
        Object[][] far={
            {"straight-ahead arrow always, turn far",        new Integer(-1),  new Integer(9000),"k"},
            {"straight-ahead arrow never, turn far",         new Integer(0),   new Integer(9000),"m"},
            {"straight-ahead arrow never, turn near",        new Integer(0),   new Integer(150), "k"},
            {"straight-ahead arrow from 3 km, turn at 9 km", new Integer(3000),new Integer(9000),"m"},
            {"straight-ahead arrow from 3 km, turn at 2 km", new Integer(3000),new Integer(2000),"k"},
            {"straight-ahead arrow from 3 km, turn near",    new Integer(3000),new Integer(150), "k"},
        };
        for(int i=0;i<far.length;i++){
            String name=(String)far[i][0];boolean cluster="k".equals(far[i][3]);
            Snapshot s=Snapshot.parse(st(1,1,2,((Integer)far[i][2]).intValue()));
            Snapshot.Plan plan=new Snapshot.Plan();plan.followM=((Integer)far[i][1]).intValue();
            plan.apply(s,false,false,36000000L,new NullSink());
            boolean symbol=plan.last()!=null&&plan.last().main!=0;
            ok(symbol==cluster,"situation \""+name+"\": the plan "+(cluster?"writes a symbol":"writes no symbol"));
            AutoView.forget();
            ok(AutoView.drawable(s,ArrowChain.WHY_NONE,plan.last())==cluster,"situation \""+name+"\": the rule says "+(cluster?"cluster":"map"));
        }
        {Snapshot.Plan plan=new Snapshot.Plan();plan.apply(Snapshot.parse(st(1,1,-1,300)),false,false,36000000L,new NullSink());
        ok(!AutoView.hiddenByChoice(plan.last())&&!AutoView.hiddenByChoice(null),"the empty row of an unknown type is not \"hidden by choice\", and no frame is not either");}
        // the whole way with "never": far -> the cards of the phone after ten seconds; near -> the map alone at once
        {AutoView.forget();AutoView.Rule rule=new AutoView.Rule();Snapshot.Plan plan=new Snapshot.Plan();plan.followM=0;char view=0;long t=0;Snapshot.Frame shown=null;
        for(int i=0;i<8;i++,t+=2000){Snapshot s=Snapshot.parse(st(1,1,2,9000));rule.note(AutoView.drawable(s,ArrowChain.WHY_NONE,shown),t);plan.apply(s,false,false,36000000L+t,new NullSink());shown=plan.last();char w=rule.tick(true,t);if(w=='m'||w=='c')view=w;}
        ok(view=='c',"never, the turn stays far: the cards of the phone are shown");
        {Snapshot s=Snapshot.parse(st(1,1,2,150));plan.apply(s,false,false,36000000L+t,new NullSink());shown=plan.last();t+=2000;rule.note(AutoView.drawable(s,ArrowChain.WHY_NONE,shown),t);char w=rule.tick(true,t);if(w=='m'||w=='c')view=w;}
        ok(view=='m',"never, the turn is near and its arrow is written: the map alone at once");}
        // the chain of calls keeps the answer of the state before, and a take-back forgets it
        AutoView.forget();
        ok(!AutoView.drawable(Snapshot.parse(st(1,5,2,150)),ArrowChain.WHY_NONE),"rerouting first: no symbol");
        ok(AutoView.drawable(Snapshot.parse(st(1,1,2,150)),ArrowChain.WHY_NONE)&&AutoView.drawable(Snapshot.parse(st(1,5,2,150)),ArrowChain.WHY_NONE),"a turn, then rerouting: the held symbol counts");
        ok(!AutoView.drawable(Snapshot.parse(st(1,1,-1,150)),ArrowChain.WHY_NONE)&&!AutoView.drawable(Snapshot.parse(st(1,5,2,150)),ArrowChain.WHY_NONE),"an unknown type ends it, also for what is held after");
        ok(AutoView.drawable(Snapshot.parse(st(1,1,2,150)),ArrowChain.WHY_NONE),"a turn again");AutoView.forget();
        ok(!AutoView.drawable(Snapshot.parse(st(1,0,2,150)),ArrowChain.WHY_NONE),"taken back: nothing is held any more");
        ok(!AutoView.drawable(Snapshot.parse(st(1,1,2,150)),ArrowChain.WHY_OTHER),"a state the chain does not draw: no symbol");
    }

    public static void main(String[] args)throws Exception{
        situations();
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
        // 0.5.3.19: the RAM folder of the radio cannot rename a file; the letter must arrive all the same
        AutoView.canRename=false;put(choice,"auto\n");AutoView.guidance(true);AutoView.poll(false);
        ok("m\n".equals(get(file))&&!new File(dir,"cards.auto.tmp").exists(),"no rename possible: the letter is written directly, nothing is left behind");
        AutoView.canRename=true;put(choice,"m\n");AutoView.poll(false);ok(!file.exists(),"and the choice left automatic again");
        choice.delete();put(fixed," auto\n");ok(AutoView.automatic(),"no RAM file: the copy in the own folder counts");
        AutoView.poll(false);ok("m\n".equals(get(file)),"written again after the choice came back");
        AutoView.poll(true);ok(!file.exists(),"protection switch: the file goes");
        file.delete();choice.delete();fixed.delete();dir.delete();
        System.out.println("AUTO VIEW TESTS PASSED ("+n+" checks)");
    }
}
