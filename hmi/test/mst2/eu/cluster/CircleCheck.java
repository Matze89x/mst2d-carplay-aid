package mst2.eu.cluster;

/**
 * 0.5.2.22: the whole circle of the map view, for every combination of the menu. The parts were each tested alone; the fault of 0.5.2.10 to 0.5.2.20 sat between
 * them (two rules that waited for each other). Here the real rules of the HMI run together, tick by tick, as they do in the radio:
 *   the menu choice (c = with instructions, m = map only, auto) -> what the receiver part asks of the phone (cards or map alone)
 *   -> its word in the instructions file ("carplay" while the phone draws cards) -> the hold-back of the arrow part (ClusterRules.instructionsCarplay)
 *   -> what is written to the cluster (Snapshot.Plan) -> what the automatic view hears (AutoView.arrowsPossible, AutoView.Rule) -> the next choice of the form.
 * The two lines of the receiver part are mirrored here (dcc_mapurl.h: "auto" takes m only from the file of the HMI, else the cards; the word is "native" for the
 * map alone, "carplay" otherwise); native/delphi-qnx has its own host tests for them.
 * All data are synthetic.
 */
public final class CircleCheck {
    private static int n;
    private static void ok(boolean value,String what){n++;if(!value)throw new RuntimeException(what);}

    private static final String ROUTE="active=1\nstate=1\ntype=2\nangle=90\nlht=0\nroads=-90,0\ndist=150\nstep=1000\nstreet=Teststrasse\nafter=Beispielweg\nrtt=900\ndest=12000\neta=-1\nmstate=3\njunction=-1\nlanes=0\n";
    private static final String NOTHING="active=0\nstate=0\n";

    /** What reached the cluster, as the stock calls would see it. */
    private static final class Seen implements Snapshot.Sink {
        int rows,distances,times,destinations,routeState=-1,distance=-1,destination=-1;long remaining=-1;String street="";
        public void maneuverRow(int main,int direction,String sides){rows++;}
        public void distanceToNextManeuver(int d,boolean barOn,int bar){distances++;distance=d;}
        public void turnToInfo(String s,String sign){street=s;}
        public void remainingTime(long seconds){times++;remaining=seconds;}
        public void remainingTimeUnknown(){remaining=-1;}
        public void distanceToDestination(int meters){destinations++;destination=meters;}
        public void laneGuidance(LaneData[] lanes,boolean on){}
        public void routeState(int value){routeState=value;}
    }

    /** One drive of 40 s with fixed conditions; returns what the phone draws and what the cluster holds at the end. */
    private static final class Drive {
        boolean phoneCards,clusterHas;char firstForm,lastForm;int changes;Seen seen=new Seen();
        Drive(char choice,boolean arrowsOn,boolean turnData,boolean factoryGuides)throws Exception{
            AutoView.Rule rule=new AutoView.Rule();Snapshot.Plan plan=new Snapshot.Plan();char autoFile=0;char form=0;
            for(long t=1000000L;t<1040000L;t+=250){
                // the receiver part: which form of the second display it asks of the phone, and its word
                char cards=choice=='a'?(autoFile=='m'?'m':'c'):choice;
                if(cards!=form){if(form!=0)changes++;else firstForm=cards;form=cards;}
                boolean heldBack=ClusterRules.holdBack(ClusterRules.instructionsCarplay(cards=='m'?"native\n":"carplay\n"));
                // the arrow part
                if(arrowsOn&&turnData){
                    Snapshot state=Snapshot.parse(ROUTE);
                    plan.apply(state,heldBack,factoryGuides,t,seen);
                    rule.note(AutoView.arrowsPossible(state.publishable(),heldBack),t);
                }else{
                    plan.apply(Snapshot.parse(NOTHING),heldBack,factoryGuides,t,seen);
                    rule.note(AutoView.arrowsPossible(false,heldBack),t);
                }
                // the automatic view, every 2 s
                if((t-1000000L)%2000==0){char w=rule.tick(choice=='a',t);if(w=='m'||w=='c')autoFile=w;else if(w=='x')autoFile=0;}
            }
            lastForm=form;phoneCards=form=='c';clusterHas=plan.last()!=null;
        }
    }

    public static void main(String[] args)throws Exception{
        char[] choices={'c','m','a'};String[] names={"with instructions","map only","automatic"};
        for(int c=0;c<3;c++)for(int a=0;a<2;a++)for(int d=0;d<2;d++)for(int f=0;f<2;f++){
            boolean arrowsOn=a==1,turnData=d==1,factory=f==1;char choice=choices[c];
            Drive x=new Drive(choice,arrowsOn,turnData,factory);
            String what=names[c]+", arrows of the radio "+(arrowsOn?"on":"off")+", turn data "+(turnData?"yes":"no")+", factory navigation "+(factory?"guides":"idle");
            // 0.5.2.22: the cards of the phone and our values at the same time only where it was chosen by hand ("with instructions"), never with automatic
            ok(!(x.phoneCards&&x.clusterHas)||choice=='c',"twice only by own choice - "+what);
            // what the phone draws
            boolean wantCards=choice=='c'||(choice=='a'&&!(arrowsOn&&turnData));
            ok(x.phoneCards==wantCards,"the phone draws "+(wantCards?"its cards":"the map alone")+" - "+what);
            // what the cluster gets from us
            boolean wantCluster=arrowsOn&&turnData&&!factory;   // 0.5.2.22: whatever the map shows
            ok(x.clusterHas==wantCluster,"the cluster "+(wantCluster?"gets":"does not get")+" our values - "+what);
            if(wantCluster)ok(x.seen.rows>0&&x.seen.distance==150&&x.seen.remaining==900&&x.seen.destination==12000&&x.seen.routeState==1&&x.seen.street.length()>0,
                "arrow, distance, street, remaining time, remaining distance and route state are all written - "+what);
            else ok(x.seen.rows==0&&x.seen.distances==0&&x.seen.times==0&&x.seen.destinations==0,"nothing of ours is written - "+what);
            // nobody is left without any guidance display while turn data arrive, unless it was chosen: "map only" with the arrows switched off, or the factory guides
            if(turnData&&!factory&&!(choice=='m'&&!arrowsOn))ok(x.phoneCards||x.clusterHas,"somebody shows the guidance - "+what);
            // the form settles: at most one change (automatic: cards -> map alone), no flipping
            ok(x.changes<=1&&(choice=='a'||x.changes==0),"the form does not flip - "+what);
        }
        // automatic, the order of things: it starts with the cards, then the map alone, and only then the cluster gets its values
        Drive auto=new Drive('a',true,true,false);
        ok(auto.firstForm=='c'&&auto.lastForm=='m'&&auto.changes==1&&auto.clusterHas,"automatic: cards first, then the map alone with the values in the cluster");
        System.out.println("CIRCLE TESTS PASSED ("+n+" checks)");
    }
}
