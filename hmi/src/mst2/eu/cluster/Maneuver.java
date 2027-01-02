package mst2.eu.cluster;

/**
 * What the cluster is told for one maneuver of the phone: the BAP main element ("which symbol") and the direction byte, taken from the iAP2
 * ManeuverType (0..53), the exit angle, the driving side and (roundabouts) the exit number. Also the distance gate and the symbol parade.
 *
 * Own table, derived from the facts of one source only, written here in an own structure (one packed row per ManeuverType, side rules instead of
 * case lists):
 *   [OUY-T2] ouyangno54 (MIT), icon-match document, table 2 (row by row output of the compiled classes of that project, with the amendments of its
 *            section "changes after v19.10": FORK_2 for keep / slight / change-highway, FORK_3 for the on-ramp, UTURN 25).
 *   [OUY-P]  the glyph parade of the same project (all 32 numbers, three directions each, read off the display of ITS cluster): DRAWN are 2 11 12 13 15 16 19
 *            20 21 22 25, BLANK are 3 4 10 14 17 18. Only elements of the drawn list are used here; the blank ones never.
 *   Direction byte: 0 none, 64 left, 192 right (single directions seen by that project on its own cluster); 128 = back; 16 steps per 22.5 degrees otherwise.
 * What is proven, said ONCE for the whole table (the rows below carry only the short tag "src ouyangno54 (MIT, other cluster type)"): that source proves only the
 * set of drawn symbols (the parade above) and single directions, on ITS cluster, an MFA+ of the PQ stack. Every other detail of a row is read from its table,
 * not seen on a cluster. The AID 12.3 inch of this car is UNBELEGT: nothing of this table is seen on it yet, and the symbol parade on the SD card (see
 * Parade) exists to find out on the real cluster which of the numbers are drawn.
 * Rows marked [Vermutung] are our own conclusion where the source has no row (a side taken from the exit angle or the driving side instead of the
 * instruction text of the phone, an exit number, a left-hand-traffic mirror image).
 */
final class Maneuver {
    final int main,direction;
    Maneuver(int m,int d){main=m;direction=d;}

    /** BAP main elements used (numbers = declaration order of the ManeuverDescriptor enum, confirmed at four points by the stock mapToBAPMainElement). */
    static final int FLAG=2,FOLLOW=11,TURN=13,EXIT_RIGHT=15,EXIT_LEFT=16,FORK_2=19,FORK_3=20,ROUND_RIGHT=21,ROUND_LEFT=22,UTURN=25;
    static final int LEFT=64,RIGHT=192,BACK=128;
    /** Metres at which the countdown bar starts out full [OUY-T2 section 5, "200 m = full"]; farther away it stays full. */
    static final int BAR_FULL_M=200;

    /** Side rules of the table rows. */
    private static final int S_NONE=0,S_LEFT=1,S_RIGHT=2,S_EXIT=3,S_BRANCH=4,S_ROUND=5,S_UTURN=6;
    private static int g(int main,int side){return (main<<4)|side;}

    /**
     * One row per ManeuverType (index = type). Row = main element * 16 + side rule. The tag of each row only names its source and the cluster type that source
     * ran on; what that source proved is said once in the class comment, the row itself is read from its table; our own conclusions are marked [Vermutung].
     *  S_NONE/LEFT/RIGHT  fixed direction of the type; S_EXIT  exit main element and side from the exit angle (else the driving side);
     *  S_BRANCH  fork symbol, side from the exit angle (else none); S_ROUND  roundabout symbol of the traffic side, direction from the exit angle
     *  (else from the exit number); S_UTURN  turn-around, towards the kerb side of the driving side.
     */
    private static final int[] GLYPH={
        g(FOLLOW,S_NONE),             //  0 NoTurn: FOLLOW_STREET | src ouyangno54 (MIT, other cluster type)
        g(TURN,S_LEFT),               //  1 LeftTurn: TURN left | src ouyangno54 (MIT, other cluster type)
        g(TURN,S_RIGHT),              //  2 RightTurn: TURN right | src ouyangno54 (MIT, other cluster type)
        g(FOLLOW,S_NONE),             //  3 StraightAhead: FOLLOW_STREET | src ouyangno54 (MIT, other cluster type)
        g(UTURN,S_UTURN),             //  4 UTurn: UTURN (25 drawn); side towards the kerb of the driving side | src ouyangno54 (MIT, other cluster type) ; mirrored side for left-hand traffic [Vermutung]
        g(FOLLOW,S_NONE),             //  5 FollowRoad: FOLLOW_STREET | src ouyangno54 (MIT, other cluster type)
        g(ROUND_RIGHT,S_ROUND),       //  6 EnterRoundabout: ROUNDABOUT 21 / 22 | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       //  7 ExitRoundabout: ROUNDABOUT 21 / 22 (26 / 27 are not on the drawn list) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle [Vermutung]
        g(EXIT_RIGHT,S_EXIT),         //  8 OffRamp: EXIT 15 / 16 (both drawn) | src ouyangno54 (MIT, other cluster type) ; side from the exit angle, else the driving side [Vermutung]
        g(FORK_3,S_BRANCH),           //  9 OnRamp: FORK_3 (20 drawn, 14 is blank) | src ouyangno54 (MIT, other cluster type) ; side from the exit angle [Vermutung]
        g(FLAG,S_NONE),               // 10 ArriveEndOfNavigation: DIRECTION_TO_DESTINATION (3 and 4 are blank) | src ouyangno54 (MIT, other cluster type)
        g(FLAG,S_NONE),               // 11 StartRoute: DIRECTION_TO_DESTINATION | src ouyangno54 (MIT, other cluster type)
        g(FLAG,S_NONE),               // 12 ArriveAtDestination: DIRECTION_TO_DESTINATION | src ouyangno54 (MIT, other cluster type)
        g(FORK_2,S_LEFT),             // 13 KeepLeft: FORK_2 left | src ouyangno54 (MIT, other cluster type)
        g(FORK_2,S_RIGHT),            // 14 KeepRight: FORK_2 right | src ouyangno54 (MIT, other cluster type)
        g(FOLLOW,S_NONE),             // 15 EnterFerry: FOLLOW_STREET | src ouyangno54 (MIT, other cluster type)
        g(FOLLOW,S_NONE),             // 16 ExitFerry: FOLLOW_STREET | src ouyangno54 (MIT, other cluster type)
        g(FOLLOW,S_NONE),             // 17 ChangeFerry: FOLLOW_STREET | src ouyangno54 (MIT, other cluster type)
        g(UTURN,S_UTURN),             // 18 StartRouteWithUTurn: UTURN | src ouyangno54 (MIT, other cluster type) ; mirrored side for left-hand traffic [Vermutung]
        g(UTURN,S_UTURN),             // 19 UTurnAtRoundabout: UTURN | src ouyangno54 (MIT, other cluster type) ; mirrored side for left-hand traffic [Vermutung]
        g(TURN,S_LEFT),               // 20 LeftTurnAtEndOfRoad: TURN left | src ouyangno54 (MIT, other cluster type)
        g(TURN,S_RIGHT),              // 21 RightTurnAtEndOfRoad: TURN right | src ouyangno54 (MIT, other cluster type)
        g(EXIT_LEFT,S_LEFT),          // 22 HighwayOffRampLeft: EXIT_LEFT | src ouyangno54 (MIT, other cluster type)
        g(EXIT_RIGHT,S_RIGHT),        // 23 HighwayOffRampRight: EXIT_RIGHT | src ouyangno54 (MIT, other cluster type)
        g(FLAG,S_LEFT),               // 24 ArriveAtDestinationLeft: DIRECTION_TO_DESTINATION left | src ouyangno54 (MIT, other cluster type)
        g(FLAG,S_RIGHT),              // 25 ArriveAtDestinationRight: DIRECTION_TO_DESTINATION right | src ouyangno54 (MIT, other cluster type)
        g(UTURN,S_UTURN),             // 26 UTurnWhenPossible: UTURN | src ouyangno54 (MIT, other cluster type) ; mirrored side for left-hand traffic [Vermutung]
        g(FLAG,S_NONE),               // 27 ArriveEndOfDirections: DIRECTION_TO_DESTINATION | src ouyangno54 (MIT, other cluster type)
        g(ROUND_RIGHT,S_ROUND),       // 28 RoundaboutExit1: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 29 RoundaboutExit2: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 30 RoundaboutExit3: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 31 RoundaboutExit4: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 32 RoundaboutExit5: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 33 RoundaboutExit6: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 34 RoundaboutExit7: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 35 RoundaboutExit8: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 36 RoundaboutExit9: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 37 RoundaboutExit10: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 38 RoundaboutExit11: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 39 RoundaboutExit12: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 40 RoundaboutExit13: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 41 RoundaboutExit14: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 42 RoundaboutExit15: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 43 RoundaboutExit16: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 44 RoundaboutExit17: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 45 RoundaboutExit18: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(ROUND_RIGHT,S_ROUND),       // 46 RoundaboutExit19: ROUNDABOUT 21 / 22 (the source draws no exit number) | src ouyangno54 (MIT, other cluster type) ; 21 or 22 from the driving side, direction from the exit angle, else from the exit number [Vermutung]
        g(TURN,S_LEFT),               // 47 SharpLeftTurn: TURN left | src ouyangno54 (MIT, other cluster type)
        g(TURN,S_RIGHT),              // 48 SharpRightTurn: TURN right | src ouyangno54 (MIT, other cluster type)
        g(FORK_2,S_LEFT),             // 49 SlightLeftTurn: FORK_2 left | src ouyangno54 (MIT, other cluster type)
        g(FORK_2,S_RIGHT),            // 50 SlightRightTurn: FORK_2 right | src ouyangno54 (MIT, other cluster type)
        g(FORK_2,S_NONE),             // 51 ChangeHighway: FORK_2, no side | src ouyangno54 (MIT, other cluster type)
        g(FORK_2,S_LEFT),             // 52 ChangeHighwayLeft: FORK_2 left | src ouyangno54 (MIT, other cluster type)
        g(FORK_2,S_RIGHT)             // 53 ChangeHighwayRight: FORK_2 right | src ouyangno54 (MIT, other cluster type)
    };

    /** The symbol for a snapshot, or null: an unknown type (-1, above 53) is NO arrow, never "some" arrow. */
    static Maneuver from(Snapshot s){return from(s.type,s.angle,s.leftHand);}

    static Maneuver from(int type,int angle,boolean leftHand){
        if(type<0||type>=GLYPH.length)return null;
        int row=GLYPH[type],main=row>>4,rule=row&15;boolean known=known(angle);
        switch(rule){
            case S_LEFT:return new Maneuver(main,LEFT);
            case S_RIGHT:return new Maneuver(main,RIGHT);
            case S_UTURN:return new Maneuver(main,leftHand?RIGHT:LEFT);
            case S_EXIT:{
                int side=sideOf(angle);   // LEFT, RIGHT, or 0 when the angle says nothing about a side
                boolean toLeft=side==0?leftHand:side==LEFT;   // no side from the angle: the driving side decides
                return toLeft?new Maneuver(EXIT_LEFT,LEFT):new Maneuver(EXIT_RIGHT,RIGHT);
            }
            case S_BRANCH:return new Maneuver(main,sideOf(angle));
            case S_ROUND:return new Maneuver(leftHand?ROUND_LEFT:ROUND_RIGHT,known?direction(angle):exit(type,leftHand));
            default:return new Maneuver(main,0);
        }
    }

    /** true: the exit angle is a real angle (the state file says 1000 = unknown). */
    static boolean known(int angle){return angle>=-180&&angle<=180;}

    /** The side an exit angle points to: LEFT (negative) or RIGHT (positive), 0 when the angle is unknown (outside -180..180) or exactly straight ahead. */
    private static int sideOf(int angle){
        if(!known(angle)||angle==0)return 0;
        return angle<0?LEFT:RIGHT;
    }

    /**
     * Upper bound of the side-street string, in characters: the loop in sides() stops as soon as the string has this length. It only guards against an absurd
     * list; the state parser keeps 16 roads at most, so a parsed state never reaches it. A limit of the stock for this string is UNBELEGT.
     */
    private static final int MAX_SIDES=17;

    /** Side streets of the junction as direction characters; only where the stock keeps them (see keepsSides), at most MAX_SIDES. */
    static String sides(Snapshot s){
        StringBuffer out=new StringBuffer();
        for(int i=0;i<s.roads.length&&out.length()<MAX_SIDES;i++){
            int a=s.roads[i];
            if(known(a)&&a!=s.angle)out.append((char)direction(a));   // an unknown angle and the own exit angle are no side street
        }
        return out.toString();
    }

    /** The stock throws the side streets away for these main elements (validateManeuverData: 1..5, 8..10, 17..20, 25..31, 34, 35, 38): only the others keep them. */
    static boolean keepsSides(int main){return main==TURN||main==EXIT_RIGHT||main==EXIT_LEFT||main==ROUND_RIGHT||main==ROUND_LEFT;}

    /** The countdown bar belongs to the turn symbols 13..27 only (the stock bar function allows 3..5 and 13..27, 32..35; the source shows it for 13..27). */
    static boolean barAllowed(int main){return main>=13&&main<=27;}

    /**
     * 0..100: 200 m and more = full, 0 = empty. The source of the table sends percent x 255 / 100 for the bar of its own stack; this build sends the percent
     * itself, 0..100, because the stock API of this firmware stores the value unchanged (read in the code of that API, nothing run). How the cluster scales the
     * value is [Vermutung] and UNBELEGT: a cluster that expects 0..255 would draw the bar shorter than the distance says.
     */
    static int barPercent(int distance){if(distance<=0)return 0;return distance>=BAR_FULL_M?100:(int)(((long)distance*100L)/BAR_FULL_M);}

    /**
     * One step of the direction byte is 22.5 degrees = 45 half degrees. Counted in half degrees the border between two steps lies at 22.5, 67.5, ... (an odd
     * multiple of half a step), which a whole angle (an even number of half degrees) never hits: there is no tie to decide, and all of it is whole-number arithmetic.
     */
    private static final int STEP_HALF_DEGREES=45;

    /**
     * Direction byte of an angle in degrees (negative = left): 16 per step of 22.5 degrees, so 64 = left (-90), 192 = right (+90), 128 = back (+-180). Meant for the
     * angles -180..180 (known()); the border angles are pinned in Check (maneuverOutliers).
     */
    static int direction(int a){
        long half=2L*Math.abs((long)a);   // the size of the angle in half degrees
        int steps=(int)((half+STEP_HALF_DEGREES/2)/STEP_HALF_DEGREES);   // the nearest step (whole-number division, rounded to nearest)
        return((a<0?steps:-steps)*16)&255;   // a left angle counts up, a right angle counts down; the byte wraps around
    }

    /** The number of the exit of a roundabout type (type 28 = exit 1 ... type 46 = exit 19); 0 for every other type. */
    private static int exitNumber(int type){return type>=28&&type<=46?type-27:0;}

    /**
     * [Vermutung] Direction byte of a roundabout from the exit number alone. A rule inherited from the file before beta.25 (the same in the MIT forks): nothing in the source of the table and nothing seen in a car backs it for this cluster,
     * and it is needed only when the phone sends no exit angle (an angle always wins). The idea is the way round the circle: the longer it is, the further the
     * arrow turns away from the way in. Exit number 1 = a short way, to the kerb side of the driving side; 2 = straight across (no direction); 3 = the far side;
     * 4 and more = so far round that the exit points back. Left-hand traffic goes round the other way, so the two sides change places.
     */
    private static int exit(int type,boolean leftHand){
        int number=exitNumber(type);
        int kerbSide=leftHand?LEFT:RIGHT,farSide=leftHand?RIGHT:LEFT;
        if(number==0)return 0;
        if(number==1)return kerbSide;
        if(number==2)return 0;
        if(number==3)return farSide;
        return BACK;
    }

    /**
     * The distance gate. SOURCE: the rule set and the thresholds follow the distance gate in CpkNavFeed.java of ouyangno54 (MIT); this class is an own
     * rewrite (own structure and names, no code taken). From that source come: the widths 200 / 400 / 500 m and the order of the rules, the speed hysteresis
     * 75 / 65 km/h on the average speed of the rest of the route (judged from a remaining time of 60 s on), the slow-approach limits 25 / 35 km/h with the
     * spans 3 s (shortest) and 5 s (standing: less than 5 m moved), the set of types that are not gated, the rule that the width inside one maneuver step
     * only grows (latch), and the step jump of 150 m. OWN values, not from that source: HOLD_M, MAX_SPEED (the source has a similar plausibility cut at about 198 km/h; the number is ours) and SLOPE_MAX_MS (60 s; that source restarts its
     * measurement after 20 s), and the approach speed is not smoothed here. The numbers are those of that source for ITS cluster; whether they suit the AID
     * cluster of this car is [Vermutung] / UNBELEGT.
     * Far from the maneuver the cluster shows FOLLOW_STREET (the road you are on); the turn symbol only appears inside the warning width of the situation:
     *   off-ramp types (8, 22, 23)  500 m     on-ramp (9)  200 m     slow approach (jam, red light)  400 m
     *   else by the average speed of the rest of the route (remaining distance / remaining time): 500 m at 75 km/h and more, 200 m below 65 km/h
     *   (hysteresis between).
     * Inside one maneuver step the width may only grow (a lit symbol is not taken away again when the speed estimate flips), the step ends when the
     * distance jumps up by NEW_STEP_JUMP_M. The slow approach is the live slope of the distance: below 25 km/h over at least 3 s (or standing 5 s) = slow,
     * above 35 km/h = not slow. One instance per displayed route, called with every snapshot, never with a clock of its own (tests inject the time).
     * Types that are no turn of their own (no turn, straight, follow road, ferries, start, arrival of the route) show their symbol at any distance.
     * A lit symbol is kept while the distance grows by up to HOLD_M beyond the band (the GPS jitter of a car that stands right at the edge of the band must not
     * make the symbol flicker); an unknown distance (-1) shows the maneuver (nothing to judge by), an absurd one is far.
     * All arithmetic is in long (a distance near the end of the int range must not wrap), the slope of the distance is only judged over a span of at most
     * SLOPE_MAX_MS (a time set by the radio in between, or a long silence of the phone, must not read as a crawl).
     */
    static final class Gate {
        static final int CITY_M=200,SLOW_M=400,HIGHWAY_M=500,NEW_STEP_JUMP_M=150,STILL_M=5,HOLD_M=50;
        static final long SLOPE_MIN_MS=3000,STAND_MS=5000,SLOPE_MAX_MS=60000;
        /** tenths of km/h */
        static final int FAST_ON=750,FAST_OFF=650,SLOW_ON=250,SLOW_OFF=350,MAX_SPEED=2000;
        private int top,lastDist=-1,baseDist=-1;
        private boolean fast,slow,lit;
        /** 0.5.2.13, the menu row "Turn arrow": factor 2 = every width twice as far ("Earlier"); always = the next maneuver at any distance. Set before far(). */
        int factor=1;boolean always;
        private long baseAt;

        void reset(){top=0;lastDist=-1;baseDist=-1;baseAt=0;fast=false;slow=false;lit=false;}

        /** The types that are no maneuver of their own: no gate. */
        static boolean gated(int type){
            return !(type==0||type==3||type==5||type==10||type==11||type==15||type==16||type==17||type==27);
        }

        /** true: the symbol of the maneuver is still too far away and the FOLLOW_STREET symbol is shown instead. */
        boolean far(int type,int distance,long remaining,int destination,long now){
            observe(distance,now);
            if(!gated(type)||distance<0)return false;
            if(always){lit=true;return false;}
            int width=width(type,remaining,destination)*(factor==2?2:1);
            if(width>top)top=width;
            boolean far=(long)distance>(long)top+(lit?HOLD_M:0);
            lit=!far;
            return far;
        }

        /** The widest band used in this step (metres), 0 before the first decision. */
        int top(){return top;}
        boolean slow(){return slow;}
        boolean fast(){return fast;}

        private int width(int type,long remaining,int destination){
            if(type==8||type==22||type==23)return HIGHWAY_M;
            if(type==9)return CITY_M;
            if(slow)return SLOW_M;
            if(destination>0&&remaining>=60){
                int v=(int)(((long)destination*36L)/remaining);   // tenths of km/h
                if(v>=FAST_ON)fast=true;else if(v<=FAST_OFF)fast=false;
            }
            return fast?HIGHWAY_M:CITY_M;
        }

        private void observe(int distance,long now){
            if(distance<0)return;
            if(lastDist>=0&&(long)distance>=(long)lastDist+NEW_STEP_JUMP_M){top=0;slow=false;lit=false;baseDist=-1;}   // the phone moved on to the next maneuver
            lastDist=distance;
            if(baseDist<0||now<baseAt){baseDist=distance;baseAt=now;return;}
            long dt=now-baseAt;
            if(dt<SLOPE_MIN_MS)return;
            if(dt>SLOPE_MAX_MS){baseDist=distance;baseAt=now;return;}   // too long a span to say how fast the car was
            long dd=(long)baseDist-(long)distance;
            if(dd<=-STILL_M){baseDist=distance;baseAt=now;return;}   // the distance grew by 5 m or more: another maneuver or a new route, not a stop (less is the jitter of a standing car)
            int v;
            if(dd<STILL_M){
                if(dt<STAND_MS)return;   // too short to call it a stop
                v=0;
            }else{
                long tenths=(dd*36000L)/dt;
                if(tenths>MAX_SPEED){baseDist=distance;baseAt=now;return;}   // a jump of the distance, not a speed
                v=(int)tenths;
            }
            if(v<=SLOW_ON)slow=true;else if(v>=SLOW_OFF)slow=false;
            baseDist=distance;baseAt=now;
        }
    }

    /**
     * The symbol parade (only to try on the cluster, off by default): every main element 1..31 with the three directions 0, left (64) and right (192),
     * STEP_MS each, once per appearance of the marker file on the SD card (see ParadeSwitch). Pure state machine, the clock is handed in.
     * tick() is called every reader round and returns what the caller has to do: SHOW (draw main() / direction() now), CLEAR (take everything back: the
     * run is over or was stopped) or NONE. A finished or stopped run does not start again until the marker file was seen gone and is there again.
     */
    static final class Parade {
        static final long STEP_MS=2500;
        static final int FIRST=1,LAST=31;
        static final int[] DIRECTIONS={0,LEFT,RIGHT};
        static final int STEPS=(LAST-FIRST+1)*3;
        static final int NONE=0,SHOW=1,CLEAR=2;
        private static final int WAITING=0,RUNNING=1,FINISHED=2;
        private int phase,step,runs,done,aborts;
        private long stepAt;

        /**
         * @param fileThere the marker file exists now
         * @param allowed   nothing forbids the parade: the bundle is not locked, no phone route is active, the factory navigation does not guide
         */
        int tick(long now,boolean fileThere,boolean allowed){
            switch(phase){
                case WAITING:
                    if(!fileThere||!allowed)return NONE;
                    phase=RUNNING;step=0;stepAt=now;runs++;
                    return SHOW;
                case RUNNING:
                    if(!fileThere||!allowed){phase=FINISHED;aborts++;return CLEAR;}
                    if(now<stepAt){stepAt=now;return NONE;}   // the clock went back
                    if(now-stepAt<STEP_MS)return NONE;
                    stepAt=now;step++;
                    if(step>=STEPS){phase=FINISHED;done++;return CLEAR;}
                    return SHOW;
                default:
                    if(!fileThere)phase=WAITING;
                    return NONE;
            }
        }

        /** Stops a running run at once (kill switch, an error); the caller takes the display back. Returns true when a run was stopped. */
        boolean abort(){
            boolean was=phase==RUNNING;
            if(was){phase=FINISHED;aborts++;}
            return was;
        }

        boolean running(){return phase==RUNNING;}
        int main(){return FIRST+step/3;}
        int direction(){return DIRECTIONS[step%3];}
        /** 1..STEPS while running, 0 otherwise (the progress counter of the diagnosis). */
        int progress(){return phase==RUNNING?step+1:0;}
        int runs(){return runs;}
        int done(){return done;}
        int aborts(){return aborts;}
        /** The text line shown with the symbol: "#13 L" = main element 13, left; "-" = no direction, "R" = right. */
        String label(){int d=direction();return "#"+main()+" "+(d==LEFT?"L":d==RIGHT?"R":"-");}
    }
}
