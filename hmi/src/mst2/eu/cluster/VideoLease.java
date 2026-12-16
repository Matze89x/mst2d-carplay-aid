package mst2.eu.cluster;

/* Is the phone video in the shared slot alive? (no firmware classes, no I/O: unit tested on the host; written from the measured behaviour of the
 * working Delphi system.)
 *
 * The video part writes one header per access unit into the slot (sequence, flags, length, ...). A new sequence is a new picture, so the phone is
 * there. A picture that does not change is not sent again (the phone sends no new picture for an unchanged map picture, e.g. when the car stands),
 * so the sequence stands still and the lease would run out although the phone is fine. The rules, strongest evidence first:
 *   - a new picture (new sequence) is always live and starts the count of idle time again, whatever the other signals say;
 *   - a counter in the upper 16 bits of the flags (the native video part counts the keepalives of the phone there; zero or unchanged means nothing)
 *     is a sign of life as well and starts the count again;
 *   - while the native video part says that its carrier session is running (CarrierState.alive: fresh state file, session_now=1, state TAKEOVER) the
 *     phone is there even without new pictures, and the lease is held for CARRIER_HOLD_MAX_MS without a sign of life. That is an upper limit: if
 *     neither a picture nor a change of the keepalive counter arrives for that long, the lease ends although the carrier file still looks alive
 *     (a stuck native session must not hold the cluster map for ever). The carrier session is stronger evidence than the "disconnected" verdict below, so it is NOT shortened to DISCONNECTED_STALE_MS (the verdict comes from isCarPlayActive() of
 *     the radio and can be wrong, while the carrier file is written by the native video part itself, from its own running session). A phone that is
 *     pulled out ends that session: the file then says so (or goes stale) and the lease is released by the rules below at once;
 *   - without a carrier session the lease is held for STALE_MS; when CarPlay is known to be disconnected it is only held for DISCONNECTED_STALE_MS
 *     (a phone that was pulled out does not always leave a stop flag). A new picture always wins, so a wrong "disconnected" can only shorten a
 *     lease, never prevent one;
 *   - the moment the carrier session is no longer alive (stale file, session over) the normal limit applies at once. */
final class VideoLease {
    static final long STALE_MS=2500,CARRIER_HOLD_MAX_MS=120000,DISCONNECTED_STALE_MS=1500;
    static final int FLAG_ACTIVE=1;

    private int sequence,keepalive;
    private long accepted;
    private boolean active,extended;

    /** One good read of the slot header. flags is the flag word as read (the upper 16 bits are the optional keepalive counter). */
    synchronized void sample(int newSequence,int flags,int length,boolean carrierAlive,boolean disconnected,long now){
        if(newSequence!=sequence){
            sequence=newSequence;
            keepalive=flags>>>16;
            active=(flags&FLAG_ACTIVE)!=0&&length>0;
            accepted=now;
            extended=false;
            Stage.inc(Stage.VIDEO_SEQUENCE_CHANGES);
        }else{
            int count=flags>>>16;
            if(active&&(flags&FLAG_ACTIVE)!=0&&count!=0&&count!=keepalive){keepalive=count;accepted=now;extended=false;Stage.inc(Stage.VIDEO_KEEPALIVE_BITS);}
        }
        expire(carrierAlive,disconnected,now);
    }

    /** No good read (or time passed): the lease may have run out. */
    synchronized void expire(boolean carrierAlive,boolean disconnected,long now){
        if(!active)return;
        long idle=now>=accepted?now-accepted:0;   // a clock that went back counts as "just now"
        long limit=STALE_MS;
        if(carrierAlive)limit=CARRIER_HOLD_MAX_MS;   // the native session is the stronger evidence: "disconnected" does not shorten it
        else if(disconnected)limit=DISCONNECTED_STALE_MS;
        if(idle>limit){
            active=false;
            Stage.inc(Stage.VIDEO_STALE_RESETS);
            if(disconnected&&!carrierAlive&&idle<=STALE_MS)Stage.inc(Stage.VIDEO_RELEASED_DISCONNECTED);
        }else if(idle>STALE_MS&&carrierAlive&&!extended){
            extended=true;
            Stage.inc(Stage.VIDEO_LEASE_EXTENDED);
        }
    }

    synchronized boolean active(){return active;}
    synchronized int sequence(){return sequence;}
    synchronized void reset(){sequence=0;keepalive=0;accepted=0;active=false;extended=false;}
}
