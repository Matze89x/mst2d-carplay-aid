package mst2.eu.cluster;

/* AID2 build: how far the track of the phone has played, for the progress bar of the MEDIA screen.
 * The phone tells the position when something happens (play, pause, a jump, another track) and now and then in between, a little early or late each time; between two messages
 * it is counted here. Taking every value as it comes made one second on the screen long and the next one short (in the car on 2026-12-27). So: a value that is far off (SMALL_MS),
 * the first one, one of another track and one after a pause is taken at once; a small difference only makes the count run a little faster or slower (1/SHARE) until it is gone.
 * LEAD_MS stands for the way of a message from the phone to the screen (an estimate). The time comes from outside in milliseconds and may jump (the radio sets its clock while
 * it runs): such a step counts as one look. Pure: no file, no class of the radio. One thread. */
final class TrackClock {
    static final long STEP_MS=250,LEAD_MS=250,STEP_MAX_MS=5000,JUST_TOLD_MS=3000,SMALL_MS=1500,SHARE=10;
    private String track="";
    private long told=-1,toldAge,at=-1,last=-1,owed,rest;
    private boolean ran;

    /** The position in milliseconds, -1 = not known. May be called as often as wanted. */
    long look(NowPlaying now,long time){
        long step=last<0?0:time-last;
        if(step<0||step>STEP_MAX_MS)step=STEP_MS;
        last=time;
        if(now==null||!now.usable()){track="";told=-1;toldAge=0;ran=false;return jump(-1);}
        String name=now.title+"\n"+now.artist+"\n"+now.album;
        boolean other=!name.equals(track),runs=now.playback==NowPlaying.PLAYING,even=ran&&runs&&!other;
        track=name;ran=runs;
        toldAge+=step;
        long lead=runs?LEAD_MS:0;
        if(now.elapsed!=told){
            told=now.elapsed;toldAge=0;
            long says=told>=0?told+lead:told,off=says-(at+step);
            if(told>=0&&at>=0&&even&&off<SMALL_MS&&off>-SMALL_MS){at+=step;owed=off;rest=0;}      // the phone is right, but the way there is even
            else jump(says);
        }else if(other&&told>=0&&toldAge>=JUST_TOLD_MS)jump(lead);                 // the next track, and the old position is still in the file
        else if(at>=0&&runs){
            at+=step;
            rest+=step;
            long pay=rest/SHARE;rest-=pay*SHARE;
            if(pay>Math.abs(owed))pay=Math.abs(owed);
            if(owed<0)pay=-pay;
            at+=pay;owed-=pay;
        }
        if(now.duration>0&&at>now.duration)at=now.duration;
        return at;
    }

    private long jump(long to){at=to;owed=0;rest=0;return to;}

    /** How long to wait until the second on the screen changes, at most max; max as well while nothing plays. */
    long untilNext(long max){
        if(at<0||!ran)return max;
        long left=1000-at%1000+5;
        return left>=max?max:left<15?15:left;
    }
}
