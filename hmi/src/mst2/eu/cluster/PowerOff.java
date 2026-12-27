package mst2.eu.cluster;

/* Tells a boot that the driver ended (short trip, radio switched off normally) from one that crashed, for the boot-loop breaker (Guard.takeBack).
 *
 * The breaker counts every boot that did not stay up two minutes. A car that is started for a minute three times in a row looked the same as a radio that crashes three
 * times in a row, and the mod switched itself off. Here: the radio itself says "off" (its power state) while the ignition is off, and that for a while. A crash never does.
 * Counted in looks, not in time: the radio sets its clock while it starts. Pure: no file, no class of the radio. One thread. */
final class PowerOff {
    static final int LOOK_TICKS=2;                // every 2nd round of the reader: twice a second
    static final int SEEN=3,UNSEEN=20;            // off for 1.5 s after it was on in this boot; 10 s when it was never on (a radio still starting says "off" for a moment)
    private boolean on,ended;
    private int looks;

    /** state: 0 off, 1 off but the clock is shown, 2 on, anything else or -1 = not known yet. ignition: true unless the radio surely says it is off. True once: this boot was ended by switching off. */
    boolean look(int state,boolean ignition){
        if(ended)return false;
        if(state==2||state>5)on=true;                    // 6 to 8: on with limits
        if((state!=0&&state!=1)||ignition){looks=0;return false;}
        if(++looks<(on?SEEN:UNSEEN))return false;
        ended=true;
        return true;
    }
}
