package mst2.eu.cluster;

import java.io.File;
import java.io.FileOutputStream;

/**
 * Diagnosis counters of the HMI bundle (beta.15), the counterpart of include/dcc_stage.h of the native parts.
 *
 *   /dev/shmem/mst2-eu-stage-hmi.txt      "# mst2-eu stage v1 hmi t=&lt;ms since the bundle started&gt;" then one name=value per line, rewritten every 2 s
 *   /dev/shmem/mst2-eu-stage-events.log   shared with the native parts, one line per event, append only, stops at EVENT_LIMIT bytes
 *                                         ("t=&lt;ms since the bundle started&gt; hmi &lt;text&gt;": the time base differs from the native parts, the ORDER of the
 *                                         lines in the file is the common timeline)
 *   /dev/shmem/mst2-eu-hmi-events.log     the same lines of this bundle alone, stops at OWN_LIMIT bytes
 *
 * Values of the beta.25 counters: carrier_mode_now / carrier_alive_now 0 or 1; cp_connected_state 0 unknown, 1 CarPlay not connected, 2 connected;
 * map_owner_mode 0 idle, 1 hides the cluster map renderer through the map DSI, 2 hides it through the stock events (fall back); map_owner_hidden_now 0 or 1.
 *
 * Counters of the instructions file /dev/shmem/mst2-eu-instructions (written by the native part, read here every 2 s): instructions_reads counts the reads that found the
 * file (a missing file is no read), instructions_carplay_now is 1 while the file begins with "carplay" (the guidance of the phone is then not published), instructions_clears
 * counts the withdrawals requested at the change to "carplay" (once per change; publish_clears counts the empty values really written).
 *
 * Counters of the boot protection (Guard): boot_confirm_tries counts the tries to confirm the boot in the journal (the first one after 480 reader rounds, then one every
 * 10 s while it fails, at most 12); boot_confirm_gave_up is 1 when all tries failed (then nothing is written any more); boot_confirmed is 1 when the journal says confirmed;
 * protection_tripped_seen is 1 when the journal says phase T (the breaker tripped: every part stays off), the event line "PROTECTION TRIPPED: ..." is written once.
 *
 * Counters of the native cluster arrows (appended after the boot protection ones): state_fields_ignored counts the values of the state file that were out of
 * their range and replaced by the default of the key; rgi_state_now is the RouteGuidanceState of the last state file read (0..6); guidance_hidden counts the
 * times what was shown was taken back because the file said "not active" or a state that draws nothing (0, 3, 4, 6); publish_unchanged_skipped counts the
 * writes saved because nothing changed (the 1 s refresh still writes); publish_yielded_factory counts the writes skipped because the factory navigation
 * guides itself; rtt_invalidated counts the frames written with the remaining time INVALID (the phone gave none); street_fallback_used counts the
 * switches of the street line to the last street or the street after the maneuver; maneuver_unmapped counts the snapshots whose maneuver type has no row
 * (no arrow is drawn); gate_far_publishes counts the frames with the "follow the road" symbol because the maneuver is beyond the warning distance;
 * reroute_held counts the frames held during a reroute; arrival_shown counts the arrival frames.
 * The symbol parade: parade_file_now is 1 while the marker file on the SD card exists, parade_runs the runs started, parade_step_now the step of the run
 * (1..93, 0 = no run), parade_done the runs that came to an end, parade_aborts the runs stopped early, parade_errors the exceptions caught (a run ends at one).
 * The arrow chain of the reader (ArrowChain, HmiTrace): switch_off_active is 1 while the file /dev/shmem/mst2-eu-feat-arrows says "0" (nothing is published, what was
 * shown is taken back once); turnto_mode is 0 (street line = the street the maneuver leads into) or 1 (the current street first, file mst2-eu-feat-turnto "c");
 * the clears_* counters are the withdrawals of what was shown, by reason: clears_state0 (the relay says not active in state 0), clears_silence (the relay hid it
 * after the silence of the phone or the hold times, or the state file went stale), clears_switch, clears_instructions (the display offer says carplay),
 * clears_disconnect (CarPlay is not connected), clears_other (states 3, 4, 6: the phone calculates, locates or drives to the route); guidance_errors counts the
 * exceptions of the arrow part, guidance_selfoff is 1 when 5 of them came within 60 s (the arrow part is then off for the rest of the run, the video part goes on); the same two
 * counters (1 and 1) also say that the arrow part could not be built at its first use (ArrowChain.Slot); gates_errors counts the failures of the cluster gate parts and of whole
 * reader rounds that threw (ArrowChain.RoundCatcher: counted, one pause, the loop goes on);
 * arrows_sent counts the states handed to the Publisher that may be drawn; values_clamped counts the absurd numbers (a distance or a time no route has) written as
 * "unknown"; hmi_trace_lines / hmi_trace_resets / hmi_trace_errors are the lines written to /dev/shmem/mst2-eu-hmi.trace, the restarts of that file at 16 KiB and the
 * failed writes; end_held counts the frames held while the phone says "no route" but the relay still keeps the guidance active (its 3 s hold, state 0).
 * Numbers only, no text of the phone.
 *
 * Only counts and fixed words, never data of the phone or of the car. A failing write is ignored; nothing here can disturb the bundle.
 * The counters are plain ints written from the reader thread and the ASL thread; a torn read in the diagnosis does not matter.
 */
final class Stage {
    static final String FILE="/dev/shmem/mst2-eu-stage-hmi.txt";
    static final String EVENTS="/dev/shmem/mst2-eu-stage-events.log";
    static final int EVENT_LIMIT=96000;      // 0.5.1.2: was 24000, the same number as DCC_STAGE_EVENT_LIMIT (dcc_stage.h); the drive record still takes the last 24000 bytes (DriveLog)
    /* The events of this bundle alone, so that a full shared file does not hide them; the native parts write a lot in the first minutes. */
    static final String OWN_EVENTS="/dev/shmem/mst2-eu-hmi-events.log";
    static final int OWN_LIMIT=60000;

    static final int STARTED=0,TICKS=1,STATE_READ_OK=2,STATE_READ_FAILED=3,STATE_CHANGES=4,STATE_PUBLISHED=5,STATE_STALE_RESETS=6,PUBLISH_OK=7,PUBLISH_ERRORS=8,
        VIDEO_HEADER_OK=9,VIDEO_HEADER_BAD=10,VIDEO_SEQUENCE_CHANGES=11,VIDEO_ACTIVE_NOW=12,VIDEO_STALE_RESETS=13,MAP_HIDE_SENT=14,MAP_SHOW_SENT=15,
        MAP_DISPATCH_ERRORS=16,KILL_SWITCH_SEEN=17,BOOT_CONFIRMED=18,SWITCH_SENT=19,SWITCH_OVERRIDE=20,SWITCH_STATE=21,SWITCH_ERRORS=22,
        NAV_PROXY_STATE=23,NAV_PROXY_INSTALLS=24,NAV_PROXY_ERRORS=25,NAV_PROXY_NOTIFIES=26,
        CP_PROXY_STATE=27,CP_PROXY_INSTALLS=28,CP_PROXY_ERRORS=29,CP_PROXY_NOTIFIES=30,CP_PROXY_SUPPRESSED=31,
        REC_STATE=32,REC_ERRORS=33,REC_RATE_SEEN=34,REC_CYCLES=35,REC_TAKEOVERS=36,REC_REENABLES=37,REC_SYNC_REQUESTS=38,REC_UNAVAILABLE=39,
        REC_GFX_STATE=40,REC_DATA_RATE=41,REC_SYNC_STUCK=42,REC_STOP_RESTORES=43,GATES_KILL_SEEN=44,GATES_ERRORS=45,
        SWITCH_GATE=46,SWITCH_FLAG=47,SWITCH_FLAG_SET=48,SWITCH_NAV_STATE=49,SWITCH_IC_STATE=50,SWITCH_AVAILABLE=51,
        /* beta.25 */
        CARRIER_READ_OK=52,CARRIER_READ_FAILED=53,CARRIER_MODE_NOW=54,CARRIER_ALIVE_NOW=55,VIDEO_LEASE_EXTENDED=56,VIDEO_RELEASED_DISCONNECTED=57,
        REC_CARRIER_EPISODES=58,REC_SYNC_IMMEDIATE=59,REC_IMMEDIATE_TICKS=60,
        NAV_EARLY_NOW=61,NAV_EARLY_STARTS=62,NAV_PROXY_REPAIRS=63,CP_PROXY_REPAIRS=64,CP_CONNECTED_STATE=65,CLUSTER_SWITCH_OFF=66,
        RGI_MTIME_REFRESHES=67,PUBLISH_EMPTY_SKIPPED=68,PUBLISH_CLEARS=69,
        OWNER_MODE=70,OWNER_HIDDEN_NOW=71,OWNER_MASKED=72,OWNER_PASSED=73,OWNER_ACKS=74,OWNER_ERRORS=75,OWNER_FALLBACKS=76,OWNER_RESTORES=77,
        SWITCH_SUPPRESSED=78,SWITCH_WAKES=79,SWITCH_SUPPRESS_CLEARED=80,VIDEO_KEEPALIVE_BITS=81,
        /* appended: the instructions file of the native part */
        INSTRUCTIONS_READS=82,INSTRUCTIONS_CARPLAY_NOW=83,INSTRUCTIONS_CLEARS=84,
        /* appended: the repeated confirmation of a boot and the visible trip of the breaker (Guard) */
        BOOT_CONFIRM_TRIES=85,BOOT_CONFIRM_GAVE_UP=86,PROTECTION_TRIPPED_SEEN=87,
        /* appended: native cluster arrows (what is written for the guidance of the phone, see Snapshot.Plan and Publisher) */
        STATE_FIELDS_IGNORED=88,RGI_STATE_NOW=89,GUIDANCE_HIDDEN=90,PUBLISH_UNCHANGED_SKIPPED=91,PUBLISH_YIELDED_FACTORY=92,
        RTT_INVALIDATED=93,STREET_FALLBACK_USED=94,MANEUVER_UNMAPPED=95,GATE_FAR_PUBLISHES=96,REROUTE_HELD=97,ARRIVAL_SHOWN=98,
        /* appended: the symbol parade (only to try on the cluster, see ParadeSwitch) */
        PARADE_FILE_NOW=99,PARADE_RUNS=100,PARADE_STEP_NOW=101,PARADE_DONE=102,PARADE_ABORTS=103,PARADE_ERRORS=104,
        /* appended: the arrow chain of the reader (switches, withdrawals by reason, own error window, trace) */
        SWITCH_OFF_ACTIVE=105,TURNTO_MODE=106,CLEARS_STATE0=107,CLEARS_SILENCE=108,CLEARS_SWITCH=109,CLEARS_INSTRUCTIONS=110,CLEARS_DISCONNECT=111,CLEARS_OTHER=112,
        GUIDANCE_ERRORS=113,GUIDANCE_SELFOFF=114,ARROWS_SENT=115,VALUES_CLAMPED=116,HMI_TRACE_LINES=117,HMI_TRACE_RESETS=118,HMI_TRACE_ERRORS=119,END_HELD=120,
        /* appended: the zoom keys of the steering wheel for the phone's map (WheelZoom) */
        ZOOM_CALLS=121,ZOOM_LAST=122,ZOOM_IN=123,ZOOM_OUT=124,ZOOM_ERRORS=125,
        /* appended (0.5.3.10): title of the phone for the cluster (TrackText): changes the reader saw, titles handed to the cluster function, errors */
        TRACK_CHANGES=126,TRACK_HANDED=127,TRACK_ERRORS=128,
        /* appended (0.5.3.13): the title asked to go out once more after the cover part changed the source it tells the cluster */
        TRACK_RESENT=129,
        /* appended (0.5.3.14): presses of the two zoom rows of the menu that were passed on */
        ZOOM_MENU=130;
    static final String[] NAMES={"bundle_started","reader_rounds","state_reads_ok","state_reads_failed","state_changes","state_published","state_stale_resets",
        "publish_ok","publish_errors","video_header_ok","video_header_bad","video_sequence_changes","video_active_now","video_stale_resets","map_hide_sent",
        "map_show_sent","map_dispatch_errors","kill_switch_seen","boot_confirmed","map_switch_sent","map_switch_override","map_switch_state","map_switch_errors",
        "nav_proxy_state","nav_proxy_installs","nav_proxy_errors","nav_proxy_notifies",
        "cp_proxy_state","cp_proxy_installs","cp_proxy_errors","cp_proxy_notifies","cp_proxy_suppressed",
        "recovery_state","recovery_errors","recovery_rate_seen","recovery_cycles","recovery_takeovers","recovery_reenables","recovery_sync_requests","recovery_unavailable",
        "recovery_gfx_state","recovery_data_rate","recovery_sync_stuck_cycles","recovery_stop_restores","gates_kill_seen","gates_errors",
        "map_switch_gate","map_switch_flag","map_switch_flag_set","map_switch_nav_state","map_switch_ic_state","map_switch_available",
        "carrier_file_ok","carrier_file_failed","carrier_mode_now","carrier_alive_now","video_lease_extended","video_released_disconnected",
        "recovery_carrier_episodes","recovery_sync_immediate","recovery_immediate_ticks",
        "nav_early_mask_now","nav_early_mask_starts","nav_proxy_repairs","cp_proxy_repairs","cp_connected_state","cluster_switch_off",
        "rgi_mtime_refreshes","publish_empty_skipped","publish_clears",
        "map_owner_mode","map_owner_hidden_now","map_owner_masked","map_owner_passed","map_owner_acks","map_owner_errors","map_owner_fallbacks","map_owner_restores",
        "map_switch_suppressed","map_switch_wakes","map_switch_suppress_cleared","video_keepalive_bits",
        "instructions_reads","instructions_carplay_now","instructions_clears",
        "boot_confirm_tries","boot_confirm_gave_up","protection_tripped_seen",
        "state_fields_ignored","rgi_state_now","guidance_hidden","publish_unchanged_skipped","publish_yielded_factory",
        "rtt_invalidated","street_fallback_used","maneuver_unmapped","gate_far_publishes","reroute_held","arrival_shown",
        "parade_file_now","parade_runs","parade_step_now","parade_done","parade_aborts","parade_errors",
        "switch_off_active","turnto_mode","clears_state0","clears_silence","clears_switch","clears_instructions","clears_disconnect","clears_other",
        "guidance_errors","guidance_selfoff","arrows_sent","values_clamped","hmi_trace_lines","hmi_trace_resets","hmi_trace_errors","end_held",
        "zoom_calls","zoom_last_steps","zoom_in_count","zoom_out_count","zoom_errors",
        "track_changes","track_handed","track_errors","track_resent","zoom_menu"};
    private static final int[] VALUES=new int[NAMES.length];
    private static final long START=System.currentTimeMillis();

    private Stage(){}

    static void inc(int index){if(index>=0&&index<VALUES.length&&VALUES[index]<Integer.MAX_VALUE)VALUES[index]++;}
    static void set(int index,int value){if(index>=0&&index<VALUES.length)VALUES[index]=value;}
    static int get(int index){return index>=0&&index<VALUES.length?VALUES[index]:0;}

    /** The text of the counter file for a time (milliseconds since the bundle started). */
    static String render(long ms){
        StringBuffer text=new StringBuffer(512);
        text.append("# mst2-eu stage v1 hmi t=").append(ms).append('\n');
        for(int i=0;i<NAMES.length;i++)text.append(NAMES[i]).append('=').append(VALUES[i]).append('\n');
        return text.toString();
    }

    static void write(){
        if(!Debug.on())return;
        try{
            FileOutputStream out=new FileOutputStream(FILE);
            try{out.write(render(System.currentTimeMillis()-START).getBytes("US-ASCII"));}finally{out.close();}
        }catch(Throwable ignored){}
    }

    static String line(long ms,String text){return "t="+ms+" hmi "+text+"\n";}

    /** Events that happen before the debug marker is found or given up (see Debug) are kept and written when it is found. */
    private static final StringBuffer PENDING=new StringBuffer();
    private static final int PENDING_MAX=8000;

    static void event(String text){
        String line=line(System.currentTimeMillis()-START,text);
        synchronized(PENDING){
            int debug=Debug.now();
            if(debug==Debug.OFF){PENDING.setLength(0);return;}
            if(debug==Debug.OPEN){if(PENDING.length()+line.length()<=PENDING_MAX)PENDING.append(line);return;}
            if(PENDING.length()>0){line=PENDING.toString()+line;PENDING.setLength(0);}
        }
        append(EVENTS,EVENT_LIMIT,line);
        append(OWN_EVENTS,OWN_LIMIT,line);
    }

    private static void append(String path,int limit,String line){
        try{
            if(new File(path).length()>=limit)return;
            FileOutputStream out=new FileOutputStream(path,true);
            try{out.write(line.getBytes("US-ASCII"));}finally{out.close();}
        }catch(Throwable ignored){}
    }
}
