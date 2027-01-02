package mst2.eu.cluster;

/**
 * The state file of the RGI part (/dev/shmem/mst2-eu-rgi.state, written in place by the native relay, read here) and what is written to the stock
 * cluster values from it. Keys, one "key=value" per line, unknown keys are skipped:
 *   active state type angle lht roads dist step street after rtt dest eta mstate junction lanes laneK
 * Reading is tolerant for every value of a scalar key: a value that is missing the contract's range (or no number at all) takes the default of
 * the key and is counted (ignored), the rest of the file is still used. Strict (the whole file is refused, the old state stays) are only the things that
 * can come from a torn write: no "active" key, a final line without its newline in an active file, and the lane block (count, rows). A file of an
 * older relay without the newer keys (state, after, eta, mstate, junction) is read as before; its state is derived from "active".
 *
 * Plan / Frame / Sink: what is written for a snapshot, pure and host testable (the stock calls are behind Sink, see Publisher).
 */
final class Snapshot {
    /** The state file is held this long without any sign of life; only a safety net for a dead relay, the relay itself hides the guidance (HIDE_MS 45 s). */
    static final long STALE_MS=60000;
    /** RouteGuidanceState of the last 0x5201 as the relay writes it (-1 = a value outside 0..6 in the file). */
    static final int ROUTE_NONE=0,ROUTE_SET=1,ROUTE_ARRIVED=2,ROUTE_LOADING=3,ROUTE_LOCATING=4,ROUTE_REROUTING=5,ROUTE_TO_ROUTE=6;

    boolean active,leftHand;
    int state,type=-1,angle=1000,distance=-1,step=0,destination=-1,maneuverState=-1,junction=-1;
    long remaining=-1,eta=-1;
    String road="",after="",say="";
    /** 0.5.2.19: the app of the phone that sends the route data ("" = not named) and its word on turn data (1 yes, 0 no, -1 not said). Never drawn. */
    String app="";int appGuides=-1;
    int[] roads=new int[0];
    LaneData[] lanes=new LaneData[0];
    /** true: parsed from the file (false: the empty snapshot of Publisher.clear()) */
    boolean fromFile;
    /** how many values of scalar keys were refused and replaced by the default of the key */
    int ignored;

    /**
     * true: the guidance may be drawn (route set, rerouting or "no route" with the last symbol held, or just arrived). State 0 counts as long as the relay still says
     * active: it keeps the verdict of the moment state 0 began for END_HOLD_MS (3 s) so that a short 1 -> 0 -> 1 of the phone does not blank the cluster; when the
     * hold is over the relay says not active and the symbol is taken back.
     */
    boolean publishable(){return active&&(state==ROUTE_NONE||state==ROUTE_SET||state==ROUTE_REROUTING||state==ROUTE_ARRIVED);}

    /** true: an active state has shown no sign of life for STALE_MS (the clock going back is no stale). */
    static boolean stale(boolean active,long now,long accepted){return active&&now-accepted>STALE_MS;}

    static Snapshot parse(String text) throws Exception {
        Snapshot s=new Snapshot();s.fromFile=true;String[] lines=split(text,'\n');String[] laneRows=new String[8];int laneCount=0;boolean sawActive=false,sawState=false;
        for(int i=0;i<lines.length;i++){String line=lines[i];int eq=line.indexOf('=');if(eq<=0)continue;String key=line.substring(0,eq),value=line.substring(eq+1);
            if(key.equals("active")){s.active=one(value);sawActive=true;}
            else if(key.equals("state")){sawState=true;s.state=(int)s.number(value,0,6,-1);}   // a state out of range is "unknown" (-1): it is never drawn and holds nothing
            else if(key.equals("type"))s.type=(int)s.number(value,-1,53,-1);
            else if(key.equals("angle"))s.angle=(int)s.number(value,-1000,1000,1000);
            else if(key.equals("lht"))s.leftHand=s.number(value,0,1,0)==1;
            else if(key.equals("roads"))s.roads=s.numbers(value);
            else if(key.equals("dist"))s.distance=(int)s.number(value,-1,Integer.MAX_VALUE,-1);
            else if(key.equals("step"))s.step=(int)s.number(value,0,Integer.MAX_VALUE,0);
            else if(key.equals("street"))s.road=s.text(value);
            else if(key.equals("after"))s.after=s.text(value);
            else if(key.equals("say"))s.say=s.text(value);
            else if(key.equals("rtt"))s.remaining=s.number(value,-1,2147483647L,-1);
            else if(key.equals("dest"))s.destination=(int)s.number(value,-1,Integer.MAX_VALUE,-1);
            else if(key.equals("eta"))s.eta=s.number(value,-1,99999999999L,-1);
            else if(key.equals("mstate"))s.maneuverState=(int)s.number(value,-1,255,-1);
            else if(key.equals("junction"))s.junction=(int)s.number(value,-1,1,-1);
            else if(key.equals("lanes"))laneCount=integer(value,0,8);
            else if(key.equals("app"))s.app=value.length()>31?value.substring(0,31):value;   // 0.5.2.19: only for the yes/no record (FlagTrace cleans it)
            else if(key.equals("apprg"))s.appGuides=(int)s.number(value,0,1,-1);
            else if(key.startsWith("lane")&&digits(key.substring(4))){int slot=integer(key.substring(4),0,7);if(laneRows[slot]!=null)throw new Exception("duplicate lane");laneRows[slot]=value;}
        }
        if(!sawActive)throw new Exception("missing active");
        if(!sawState)s.state=s.active?ROUTE_SET:ROUTE_NONE;   // a file of an older relay: "active" meant a route that is set
        if(s.active&&!text.endsWith("\n"))throw new Exception("incomplete state");   // the writer ends every line; a missing end is a torn write
        if(s.active){s.lanes=new LaneData[laneCount];for(int i=0;i<laneCount;i++){if(laneRows[i]==null)throw new Exception("missing lane");s.lanes[i]=LaneData.parse(laneRows[i]);}}
        return s;
    }
    private static boolean digits(String text){if(text.length()==0)return false;for(int i=0;i<text.length();i++)if(text.charAt(i)<'0'||text.charAt(i)>'9')return false;return true;}
    private static boolean one(String text) throws Exception {int n=integer(text,0,1);return n==1;}
    private static int integer(String text,int min,int max)throws Exception{long n=longValue(text,min,max);return(int)n;}
    private static long longValue(String text,long min,long max)throws Exception{long n;try{n=Long.parseLong(text.trim());}catch(NumberFormatException e){throw new Exception("bad number");}if(n<min||n>max)throw new Exception("number range");return n;}
    /** A value of a scalar key: the number, or the default (counted) when it is no number or outside the range. */
    private long number(String text,long min,long max,long fallback){try{return longValue(text,min,max);}catch(Exception e){ignored++;return fallback;}}
    /** The side road angles: a list with any bad entry is dropped as a whole (counted). */
    private int[] numbers(String text){try{return numbers(text,16,-1000,1000);}catch(Exception e){ignored++;return new int[0];}}
    static int[] numbers(String text,int max,int min,int high)throws Exception{if(text.length()==0)return new int[0];String[] parts=split(text,',');if(parts.length>max)throw new Exception("too many values");int[] out=new int[parts.length];for(int i=0;i<out.length;i++)out[i]=integer(parts[i],min,high);return out;}
    /** A text value: cut at 120 characters; a control character makes the whole value void (counted). */
    private String text(String value){if(value.length()>120)value=value.substring(0,120);for(int i=0;i<value.length();i++)if(value.charAt(i)<32||value.charAt(i)==127){ignored++;return "";}return value.trim();}
    private static String[] split(String text,char separator){int count=1;for(int i=0;i<text.length();i++)if(text.charAt(i)==separator)count++;String[] out=new String[count];int start=0;for(int i=0;i<count;i++){int end=text.indexOf(separator,start);if(end<0)end=text.length();out[i]=text.substring(start,end);start=end+1;}return out;}

    // ------------------------------------------------------------------------------------------------------------------------------------------------
    // what is written
    // ------------------------------------------------------------------------------------------------------------------------------------------------

    /**
     * The stock write surface, in the order a frame is written (see Frame.writeTo): the maneuver list row (list 751) first, then the BAP values, the
     * route state (property 732) last. The property 731 (lane guidance in the settings) is never written, only read by the stock.
     */
    interface Sink {
        /** list 751, the first row: main element, direction, side street characters (z-level 0). (0,0,"") is the empty row of the stock. */
        void maneuverRow(int main,int direction,String sides);
        /** updateBapDistanceToNextManeuver(distance, 0, barOn, bar): metres, the stock function converts to km / miles itself; bar 0..100 */
        void distanceToNextManeuver(int distance,boolean barOn,int bar);
        /** updateBapTurnToInfo(street, sign) */
        void turnToInfo(String street,String sign);
        /** updateBapTimeToDestinationRTT(seconds): fills the remaining time and, with the radio clock, the arrival time */
        void remainingTime(long seconds);
        /** updateBapTimeToDestination2(-1, -1, 0): remaining time and arrival time INVALID (RTT(-1) would be a VALID 0:00 by integer division) */
        void remainingTimeUnknown();
        /** updateBapDistanceToDestination(meters, 255, false): unit 255 = the radio converts; -1 = invalid */
        void distanceToDestination(int meters);
        /** updateBapLaneGuidance(lanes, on) */
        void laneGuidance(LaneData[] lanes,boolean on);
        /** property 732 (route guidance state): 1 = a route is shown, 0 = none; always the LAST write of a frame */
        void routeState(int value);
    }

    /** Everything written for one display state; compared for equality so that nothing is written twice. */
    static final class Frame {
        int main,direction,distance=-1,bar,destination=-1,routeState;
        boolean barOn;
        /** true: the "follow the road" symbol is shown only because the maneuver is still far away (the distance gate) */
        boolean gated;
        String sides="",street="",sign="";
        long remaining=-1;
        LaneData[] lanes=new LaneData[0];

        boolean same(Frame o){
            if(o==null||main!=o.main||direction!=o.direction||distance!=o.distance||bar!=o.bar||barOn!=o.barOn||destination!=o.destination||routeState!=o.routeState||remaining!=o.remaining||gated!=o.gated)return false;
            if(!sides.equals(o.sides)||!street.equals(o.street)||!sign.equals(o.sign)||lanes.length!=o.lanes.length)return false;
            for(int i=0;i<lanes.length;i++)if(!lanes[i].same(o.lanes[i]))return false;
            return true;
        }

        void writeTo(Sink sink){
            sink.maneuverRow(main,direction,sides);
            sink.distanceToNextManeuver(distance,barOn,bar);
            sink.turnToInfo(street,sign);
            if(remaining>=0)sink.remainingTime(remaining);else sink.remainingTimeUnknown();
            sink.distanceToDestination(destination);
            sink.laneGuidance(lanes,lanes.length>0);
            sink.routeState(routeState);
        }

        /** The empty values (nothing shown, route state 0), written when what was shown before has to be taken back. */
        static void clear(Sink sink){
            sink.maneuverRow(0,0,"");
            sink.distanceToNextManeuver(-1,false,0);
            sink.turnToInfo("","");
            sink.remainingTimeUnknown();
            sink.distanceToDestination(-1);
            sink.laneGuidance(new LaneData[0],false);
            sink.routeState(0);
        }
    }

    /**
     * The decision "what is written now" for a snapshot, with its memory (only used on the ASL thread, one instance for the bundle).
     * Rules:
     *   - nothing is written while the factory navigation itself guides (nor taken back: it owns the values then); the memory of what we wrote is dropped;
     *   - a snapshot that is not publishable (file inactive, or state 3, 4, 6) takes back what was written (once) and writes nothing when nothing was written;
     *   - state 1: arrow by Maneuver and the distance gate, the numbers of the phone; state 5 (rerouting) and state 0 (no route, kept active by the relay for its
     *     END_HOLD_MS): the last frame is held (arrow and numbers as they were) until the relay says "not active"; state 2 (arrived): the destination flag for the
     *     time the relay keeps it active (it is what a following state 0 holds);
     *   - the street line: by default the street the maneuver leads into (0x5202 "after"), else the current street, else the last non-empty line of the same route
     *     (forgotten after STREET_FORGET_MS of nothing shown); with currentFirst the current street comes first, then "after", then the last one;
     *   - the remaining time is written INVALID when the phone did not give one (-1, or 0 without a known remaining distance);
     *   - an unchanged frame is not written again inside REFRESH_MS (less the thread jitter); after that it is (the refresh of the values that the stock code may have overwritten).
     */
    static final class Plan {
        /** The reader refreshes about every REFRESH_MS; a frame that is the same and not older than REFRESH_MS minus the jitter of the two threads is not written again. */
        static final long REFRESH_MS=1000,JITTER_MS=100,STREET_FORGET_MS=30000;
        /** results of apply() */
        static final int SKIPPED_EMPTY=0,WRITTEN=1,CLEARED=2,UNCHANGED=3,YIELDED=4,SUPPRESSED=5,NO_HOLD=6;
        /** Numbers no route has (more than the circumference of the earth in metres, more than 100 hours in seconds) are written as "unknown", counted (values_clamped). */
        static final int MAX_METERS=40000000;
        static final long MAX_SECONDS=360000;
        final Maneuver.Gate gate=new Maneuver.Gate();
        /** The street line rule: false = the street the maneuver leads into first (default), true = the current street first (ASL thread only; the Publisher sets it before each job). */
        boolean currentFirst;
        /** AID2 build: true = the whole instruction of the phone in the street line when it gave one (not with currentFirst); the file mst2-eu-feat-fulltext "0" switches it off. */
        boolean fullText=true;
        /**
         * AID2 build, the file mst2-eu-feat-lines: what happens to a text longer than PART_CHARS characters. a = its parts one after the other in the same line, PART_MS each,
         * e = the whole text at once (cut at LINE_BYTES). Seen in the car: the cluster has one line only; a second text is put behind the first with a "/", a line
         * break is ignored.
         */
        char lines='a';
        /** 0.5.2.13, two rows of the menu. turnWhen: 's' the widths as before, 'e' twice as far, 'n' always the next maneuver.
         *  followM: the symbol "follow the road" while the maneuver is far: -1 always (as before), 0 never, else only from that many metres on.
         *  Where it is not shown the row is the empty one and the distance to the maneuver is "unknown"; street, remaining time and destination stay. */
        char turnWhen='s';int followM=-1;
        static final int PART_CHARS=28,MAX_PARTS=4;
        static final long PART_MS=3000;
        private String partsOf="";
        private String[] parts={""};
        private long partsAt;
        private boolean written;
        private Frame last,held;
        private long lastAt,clearedAt;
        private boolean cleared,paradeShown;
        private String street="";
        private int fallbackKind;

        boolean written(){return written;}
        /** the frame written last (null when nothing is shown) */
        Frame last(){return last;}

        int apply(Snapshot s,boolean suppressed,boolean factoryGuides,long now,Sink sink){
            boolean show=s.publishable();
            if(show&&suppressed)return SUPPRESSED;   // the phone draws the guidance itself: nothing active is published
            if(factoryGuides){
                if(written||last!=null){written=false;last=null;held=null;paradeShown=false;gate.reset();}   // the factory navigation owns the values now
                if(show)Stage.inc(Stage.PUBLISH_YIELDED_FACTORY);
                return YIELDED;
            }
            if(!show){
                if(!written)return SKIPPED_EMPTY;
                clear(now,sink);
                if(s.fromFile)Stage.inc(Stage.GUIDANCE_HIDDEN);
                return CLEARED;
            }
            Frame frame;
            if(s.state==ROUTE_SET)frame=held=frameFor(s,now);
            else if(s.state==ROUTE_REROUTING||s.state==ROUTE_NONE){
                if(held==null)return NO_HOLD;   // nothing was drawn before: nothing to hold
                frame=held;Stage.inc(s.state==ROUTE_NONE?Stage.END_HELD:Stage.REROUTE_HELD);
            }else{frame=held=arrival(s,now);Stage.inc(Stage.ARRIVAL_SHOWN);}
            return write(frame,now,sink,true);
        }

        /** One symbol of the parade (see Maneuver.Parade): the symbol, a distance inside the bar zone, its number as text; returns the result like apply(). */
        int parade(int main,int direction,String label,boolean factoryGuides,long now,Sink sink){
            if(factoryGuides){
                if(written||last!=null){written=false;last=null;held=null;paradeShown=false;gate.reset();}
                Stage.inc(Stage.PUBLISH_YIELDED_FACTORY);
                return YIELDED;
            }
            Frame f=new Frame();f.main=main;f.direction=direction;f.distance=150;f.barOn=Maneuver.barAllowed(main);f.bar=f.barOn?Maneuver.barPercent(150):0;f.street=label;f.routeState=1;
            held=null;
            int result=write(f,now,sink,false);
            paradeShown=true;
            return result;
        }

        /** Takes back what the parade drew, and only that: a frame of the real guidance written after it stays. Returns CLEARED or SKIPPED_EMPTY. */
        int takeBack(long now,Sink sink){
            if(!written||!paradeShown)return SKIPPED_EMPTY;
            clear(now,sink);
            return CLEARED;
        }

        private int write(Frame frame,long now,Sink sink,boolean guidance){
            if(last!=null&&last.same(frame)&&now>=lastAt&&now-lastAt<REFRESH_MS-JITTER_MS){Stage.inc(Stage.PUBLISH_UNCHANGED_SKIPPED);return UNCHANGED;}
            written=true;paradeShown=false;   // before the writes: a frame that fails half way is taken back by the next clear
            frame.writeTo(sink);
            last=frame;lastAt=now;
            if(guidance&&frame.remaining<0)Stage.inc(Stage.RTT_INVALIDATED);   // the frames of the parade have no time on purpose
            return WRITTEN;
        }

        private void clear(long now,Sink sink){
            Frame.clear(sink);
            written=false;last=null;held=null;paradeShown=false;gate.reset();cleared=true;clearedAt=now;
        }

        private Frame frameFor(Snapshot s,long now){
            Frame f=new Frame();f.routeState=1;
            Maneuver m=Maneuver.from(s);
            gate.factor=turnWhen=='e'?2:1;gate.always=turnWhen=='n';
            boolean far=gate.far(s.type,s.distance,s.remaining,s.destination,now);   // also when the type is unknown: the gate follows the distance (an absurd distance is far)
            boolean hidden=m!=null&&far&&(followM==0||(followM>0&&s.distance>followM));
            if(m==null)Stage.inc(Stage.MANEUVER_UNMAPPED);   // no arrow: the empty row (0,0)
            else if(hidden){f.gated=true;Stage.inc(Stage.GATE_FAR_PUBLISHES);}   // no symbol yet: the empty row
            else if(far){f.main=Maneuver.FOLLOW;f.direction=0;f.gated=true;Stage.inc(Stage.GATE_FAR_PUBLISHES);}
            else{f.main=m.main;f.direction=m.direction;if(Maneuver.keepsSides(f.main))f.sides=Maneuver.sides(s);}
            f.distance=hidden?-1:meters(s.distance);
            if(m!=null&&!far&&f.distance>0&&Maneuver.barAllowed(f.main)){f.barOn=true;f.bar=Maneuver.barPercent(f.distance);}
            f.street=street(s,now);
            if(fullText&&!currentFirst){String all=instruction(s);if(all.length()>0)f.street=all;}
            f.street=lines=='a'?part(f.street,now):fit(f.street);
            f.remaining=timeKnown(s)?seconds(s.remaining):-1;
            f.destination=meters(s.destination);
            f.lanes=s.lanes;
            return f;
        }

        private Frame arrival(Snapshot s,long now){
            Frame f=new Frame();f.routeState=1;f.main=Maneuver.FLAG;
            f.street=street(s,now);f.remaining=timeKnown(s)?seconds(s.remaining):-1;f.destination=meters(s.destination);
            return f;
        }

        /** The remaining time is known when the phone gave one; 0 without a known remaining distance is the placeholder of the first messages of a route. */
        private static boolean timeKnown(Snapshot s){return s.remaining>0||(s.remaining==0&&s.destination>=0);}

        /** A distance in metres for the cluster: -1 = unknown (also for a number no route has). */
        private static int meters(int value){
            if(value<0)return -1;
            if(value>MAX_METERS){Stage.inc(Stage.VALUES_CLAMPED);return -1;}
            return value;
        }
        /** A time in seconds for the cluster (the caller knows it is known): -1 = unknown for a number no route has. */
        private static long seconds(long value){
            if(value>MAX_SECONDS){Stage.inc(Stage.VALUES_CLAMPED);return -1;}
            return value;
        }

        /** What the radio passes on of the street line (TurnToInfo_Status: 76 bytes of UTF-8, the rest is cut off). */
        static final int LINE_BYTES=76;

        /**
         * The instruction of the phone for the street line: its text, with the street behind it when the text does not name it; "" = the phone gave nothing that says
         * more than the street. The memory of the street line is not touched: an old instruction must never stand next to a new arrow.
         */
        static String instruction(Snapshot s){
            if(s.say.length()==0||s.after.indexOf(s.say)>=0)return "";
            return s.after.length()==0||s.say.indexOf(s.after)>=0?s.say:s.say+", "+s.after;
        }

        /** The part of the text that is due now. A text that was not shown before starts with its first part; the part changes with the next write (about one a second). */
        private String part(String text,long now){
            if(!text.equals(partsOf)||now<partsAt){partsOf=text;partsAt=now;parts=split(text);}
            return parts[(int)((now-partsAt)/PART_MS%parts.length)];
        }

        /** The text in parts of up to PART_CHARS characters, cut at words and about equally long; one long word stays whole, more than MAX_PARTS parts are cut off. */
        static String[] split(String text){
            String[] best=split(text,PART_CHARS);
            for(int most=PART_CHARS-1;most>0&&best.length>1;most--){
                String[] next=split(text,most);
                if(next.length>best.length)break;
                best=next;
            }
            if(best.length<=MAX_PARTS)return best;
            String[] cut=new String[MAX_PARTS];
            System.arraycopy(best,0,cut,0,MAX_PARTS);
            cut[MAX_PARTS-1]+="...";
            return cut;
        }
        private static String[] split(String text,int most){
            java.util.Vector out=new java.util.Vector();
            String rest=text.trim();
            while(rest.length()>most){
                int at=rest.lastIndexOf(' ',most);
                if(at<=0)at=rest.indexOf(' ');
                if(at<=0)break;
                String first=rest.substring(0,at).trim();
                if(first.endsWith(","))first=first.substring(0,first.length()-1);
                if(first.length()>0)out.addElement(fit(first));
                rest=rest.substring(at+1).trim();
            }
            if(rest.length()>0||out.size()==0)out.addElement(fit(rest));
            String[] parts=new String[out.size()];
            out.copyInto(parts);
            return parts;
        }

        /** Cut at a word so that the text and three dots fit into LINE_BYTES. */
        static String fit(String text){
            final int most=LINE_BYTES;
            if(bytes(text,text.length())<=most)return text;
            int end=text.length();
            while(end>0&&bytes(text,end)>most-3)end--;
            if(end>0&&text.charAt(end-1)>=0xd800&&text.charAt(end-1)<0xdc00)end--;   // never half a character
            int word=text.lastIndexOf(' ',end);
            if(word>end/2)end=word;
            while(end>0&&(text.charAt(end-1)==' '||text.charAt(end-1)==','))end--;
            return text.substring(0,end)+"...";
        }
        private static int bytes(String text,int end){
            int n=0;
            for(int i=0;i<end;i++){char c=text.charAt(i);n+=c<0x80?1:c<0x800?2:c>=0xd800&&c<0xe000?2:3;}
            return n;
        }

        /**
         * The street line. Default: the street the maneuver leads into (after), else the current street, else the last non-empty line of the route. currentFirst:
         * the current street, else after, else the last one. The memory is forgotten after STREET_FORGET_MS of nothing shown. Counted when the line switches to a
         * fallback (once per switch, not per frame).
         */
        private String street(Snapshot s,long now){
            if(cleared&&(now<clearedAt||now-clearedAt>STREET_FORGET_MS))street="";
            cleared=false;
            String first=currentFirst?s.road:s.after,second=currentFirst?s.after:s.road;
            String chosen;int kind;
            if(first.length()>0){chosen=first;kind=0;}
            else if(second.length()>0){chosen=second;kind=1;}
            else if(street.length()>0){chosen=street;kind=2;}
            else{chosen="";kind=0;}
            if(kind!=fallbackKind&&kind!=0)Stage.inc(Stage.STREET_FALLBACK_USED);
            fallbackKind=kind;
            if(chosen.length()>0)street=chosen;
            return chosen;
        }
    }

    /**
     * The freshness of the state file, one reader round at a time (pure, the clock handed in). The relay rewrites the file at every message of the phone and keeps
     * it for HIDE_MS itself; this is only the net under it: an ACTIVE file that neither changed its text nor its modification time for STALE_MS is taken back, and
     * stays taken back until the text or the modification time changes (it is NOT parsed and published again at once, which would only make the symbol blink).
     */
    static final class Watch {
        static final int NOTHING=0,PARSE=1,REFRESH=2,STALE=3;
        static final long REFRESH_MS=1000;
        private String previous="";
        private long accepted,published,seenModified;
        private boolean active,stalled;

        /** @param modified modification time of the file (0 = the file system has none) */
        int tick(String text,long modified,long now){
            if(modified!=0&&modified!=seenModified){
                seenModified=modified;
                if(text.equals(previous)){
                    if(active){accepted=now;Stage.inc(Stage.RGI_MTIME_REFRESHES);}   // rewritten with equal content: a sign of life
                    else if(stalled){stalled=false;previous="";}   // the relay is writing again
                }
            }
            if(!text.equals(previous))return PARSE;
            if(Snapshot.stale(active,now,accepted)){active=false;stalled=true;return STALE;}
            if(active&&(now<published||now-published>=REFRESH_MS))return REFRESH;
            return NOTHING;
        }

        /** The text was parsed and sent. */
        void parsed(String text,boolean isActive,long now){previous=text;accepted=now;published=now;active=isActive;stalled=false;}
        /** The same state was sent again (the 1 s refresh). */
        void refreshed(long now){published=now;}
        /** A read or a parse failed: an active state that was not seen for STALE_MS is taken back (true), the next good read is parsed whatever it holds. */
        boolean failed(long now){
            if(!Snapshot.stale(active,now,accepted))return false;
            active=false;previous="";stalled=false;return true;
        }
        /** The bundle goes idle: forget everything. */
        void reset(){active=false;previous="";stalled=false;}
        boolean active(){return active;}
    }
}
