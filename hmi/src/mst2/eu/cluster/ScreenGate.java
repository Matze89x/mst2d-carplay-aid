package mst2.eu.cluster;

import de.vw.mib.asl.api.carplay.ASLCarPlayAPI;
import de.vw.mib.asl.api.carplay.ASLCarPlayFactory;
import de.vw.mib.asl.internal.carplay.api.impl.ASLCarplayServicesImpl;
import de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling;
import de.vw.mib.asl.internal.carplay.common.CarPlayGlobalProperies;
import de.vw.mib.asl.internal.carplay.common.CarPlayHMIRequestParameterConfiguration;
import de.vw.mib.asl.internal.carplay.common.CarPlayModeHandling;
import de.vw.mib.asl.internal.carplay.target.DSIHandler;
import de.vw.mib.asl.internal.carplay.target.HsmTarget;

import java.io.File;
import java.io.FileInputStream;
import java.lang.reflect.Field;

import org.dsi.ifc.carplay.AppState;
import org.dsi.ifc.carplay.Resource;

/* AID2 build: the CarPlay screen does not open by itself.
 *
 * Stock behaviour: the phone may take the main screen at any time, for example when play is pressed on the phone. It tells the radio "the screen is mine now"
 * (updateMode); when another screen of the radio is shown, the CarPlay part asks the HMI to change to the CarPlay screen (event 6100008). The APP key goes another
 * way: the HMI shows the CarPlay screen first and the phone is asked for its picture then. The start of a connection opens the screen through the HMI too.
 *
 * Here the handler of these messages is replaced by a subclass. A message that says "the screen is the phone's" while another screen is shown is handed to the
 * stock code with "the CarPlay screen is visible", so everything else in it (sound, navigation, speech, the answer to the phone) works as always, only the change of
 * the screen is left out. Afterwards the radio takes the screen back, as it does when the driver leaves the CarPlay screen. Nothing is held in the first seconds of
 * a connection. While Siri listens or a call runs the screen is not taken back, the radio may stay on its own screen meanwhile.
 *
 * Choice of the owner, first character of SWITCH: o (or no file) = only connecting and the APP key open the screen; i = Siri and calls may open it as well;
 * f = as from the factory. When the phone asks for the screen again and again, the radio stops taking it back for a while, but it still does not open.
 *
 * The radio itself opens the CarPlay screen as well when the sound changes to CarPlay: see ContentGate and ScreenDoor.
 *
 * The sound: the phone may own the main sound and say "music" while the radio has no sound connection for it (its request was turned down in the middle, in the car on
 * 2026-12-27 after the CD and the phone took the sound from each other). Then nothing is heard, the phone waits for ever and even the RADIO key does not take the sound back,
 * because the radio takes it only when it closes a connection. The stock part looks for such a state every 5 s, but not for this one. The way out is its own
 * takeMainAudio: the phone hears that it was interrupted, and play starts it anew. See restart() and stuck().
 *
 * ASL thread only (the messages of the phone arrive on it). In the car (2026-12-27) it held the screen while Siri asked for it. */
final class ScreenGate {
    static final String SWITCH="/dev/shmem/mst2-eu-feat-autoscreen";
    static final int RADIO=1,PHONE=2,SPEECH_PHONE=2,ERROR_LIMIT=3,NOTES=70,UNTAKE_SOUND=6,NO_APP_STATE=0;
    static final long QUIET_START_MS=20000,TAKE_GAP_MS=1500,WINDOW_MS=10000;
    static final int WINDOW_TAKES=5,MUSIC=2,MUSIC_CONNECTION=162,CONNECTED=3,RESTARTS=6;
    static final long STUCK_MS=4000,RESTART_GAP_MS=15000,PLAY_AFTER_MS=900;

    private static HsmTarget target;
    private static Handler ours;
    private static DSIHandler stock;
    private static int errors,tries,notes,heldAll;
    private static volatile char mode='o';
    private static boolean talks;                              // Siri listens or a call runs
    private static long connectedAt;
    private static int soundType,restarts;                     // the kind of sound the phone told last
    private static long stuckAt,restartAt;
    private static volatile int turn;                          // goes up when a delayed play must not be sent any more
    private ScreenGate(){}

    static final class Handler extends DSIHandler {
        private final CarPlayGlobalProperies state;
        private final CarPlayModeHandling modes;
        private final CarPlayAudiohandling audio;
        private long lastTake,windowStart;
        private int takes,sound;
        private String before="";

        Handler(HsmTarget target,CarPlayGlobalProperies state,CarPlayModeHandling modes,CarPlayAudiohandling audio){
            super(target,state,modes,audio);
            this.state=state;this.modes=modes;this.audio=audio;
        }

        public void handledsiCarPlayupdateMode(Resource[] resources,AppState[] states){
            boolean hold=false;
            int speech=0;
            try{
                int screen=modes.getMainScreenType(resources),plays=modes.getMainAudioSource(resources);
                if(plays==PHONE&&sound!=PHONE)ScreenDoor.sound();
                sound=plays;
                talks=modes.getSpeechType(states)==SPEECH_PHONE||Reconnect.calling();
                speech=modes.getSpeechType(states);
                boolean talk=speech==SPEECH_PHONE||Reconnect.calling();
                hold=hold(mode,screen,state.getCurrentScreenSource(),state.isCanvasVisible(),talk,since());
                note("screen="+screen+" was="+state.getCurrentScreenSource()+" shown="+(state.isCanvasVisible()?1:0)+" sound="+plays+" speech="+speech+(hold?" held":""));
            }catch(Throwable error){hold=false;failed("look",error);}
            if(!hold){super.handledsiCarPlayupdateMode(resources,states);return;}
            state.setCanvasVisible(true);
            try{super.handledsiCarPlayupdateMode(resources,states);}
            finally{state.setCanvasVisible(false);}
            try{
                state.setDoEdgeDelayExecution(false);
                state.setCurrentScreenSource(RADIO);
                if(heldAll++==0)Stage.event("screen gate: the phone wanted the screen, the radio stays on its own");
                if(speech!=SPEECH_PHONE&&!Reconnect.calling()&&mayTake(System.currentTimeMillis()))modes.takeScreen("");
            }catch(Throwable error){failed("take",error);}
        }

        public void handledsiCarPlayUpdateMainAudioType(int type){
            note("sound type="+type);
            soundType=type;
            super.handledsiCarPlayUpdateMainAudioType(type);
        }

        /** Not more often than every TAKE_GAP_MS and not more than WINDOW_TAKES times in WINDOW_MS. */
        boolean mayTake(long now){
            if(now<windowStart||now-windowStart>=WINDOW_MS){windowStart=now;takes=0;}
            if(lastTake!=0&&now>=lastTake&&now-lastTake<TAKE_GAP_MS||takes>=WINDOW_TAKES)return false;
            lastTake=now;takes++;
            return true;
        }

        private void note(String text){
            if(notes>=NOTES||text.equals(before))return;
            before=text;notes++;
            Stage.event("screen gate: "+text);
        }
    }

    /** true: this message must not open the CarPlay screen. since: milliseconds since the phone connected, below 0 = not connected. */
    static boolean hold(char mode,int screen,int was,boolean shown,boolean talk,long since){
        if(mode=='f'||screen!=PHONE||shown||was!=RADIO||since<QUIET_START_MS)return false;
        return mode!='i'||!talk;
    }

    /** true: the phone is connected for longer than the first seconds, and the owner wants the screen to stay (ContentGate). */
    static boolean settled(){return mode!='f'&&since()>=QUIET_START_MS;}

    /** true: the CarPlay screen must not open by itself now (ScreenDoor). */
    static boolean guards(){return settled()&&(mode!='i'||!talks);}

    private static long since(){return connectedAt==0?-1:System.currentTimeMillis()-connectedAt;}

    private static void failed(String where,Throwable error){
        errors++;
        if(errors<=ERROR_LIMIT)Stage.event("screen gate: "+where+" failed: "+error+(errors==ERROR_LIMIT?", switched off":""));
    }

    private static char choice(){
        FileInputStream in=null;
        try{
            File file=new File(SWITCH);
            if(!file.isFile())return 'o';
            in=new FileInputStream(file);
            int c=in.read();
            return c=='i'||c=='f'?(char)c:'o';
        }catch(Throwable ignored){return 'o';
        }finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    private static Field field(Class type,Class wanted)throws Exception{
        Field[] all=type.getDeclaredFields();
        for(int i=0;i<all.length;i++)if(all[i].getType()==wanted){all[i].setAccessible(true);return all[i];}
        throw new Exception("no "+wanted.getName()+" in "+type.getName());
    }

    /** Every 2 s from the switchboard; the work is done on the ASL thread. */
    static void poll(final boolean killed){
        mode=choice();
        Asl.enqueue(new Runnable(){public void run(){look(killed);}});
    }

    private static void look(boolean killed){
        ContentGate.look(killed);
        ScreenDoor.look(killed);
        try{
            if(ClusterCarPlay.connectedState()!=ClusterCarPlay.CONN_YES){connectedAt=0;soundType=0;stuckAt=0;restarts=0;}
            else if(connectedAt==0)connectedAt=System.currentTimeMillis();
            if(killed||errors>=ERROR_LIMIT){remove();return;}
            watchSound(System.currentTimeMillis());
            if(target==null){
                if(tries>=150)return;
                tries++;
                ASLCarPlayAPI api=ASLCarPlayFactory.getCarPlayApi();
                Object service=api==null?null:api.getServices();
                if(!(service instanceof ASLCarplayServicesImpl))return;
                HsmTarget found=(HsmTarget)field(ASLCarplayServicesImpl.class,HsmTarget.class).get(service);
                if(found==null)return;
                target=found;
            }
            Field slot=field(HsmTarget.class,DSIHandler.class);
            Object now=slot.get(target);
            if(now==null||now==ours)return;
            if(now.getClass()!=DSIHandler.class)throw new Exception("another handler: "+now.getClass().getName());
            CarPlayGlobalProperies state=(CarPlayGlobalProperies)field(HsmTarget.class,CarPlayGlobalProperies.class).get(target);
            CarPlayModeHandling modes=(CarPlayModeHandling)field(HsmTarget.class,CarPlayModeHandling.class).get(target);
            CarPlayAudiohandling audio=(CarPlayAudiohandling)field(HsmTarget.class,CarPlayAudiohandling.class).get(target);
            if(state==null||modes==null||audio==null)return;
            Handler next=new Handler(target,state,modes,audio);
            stock=(DSIHandler)now;ours=next;
            slot.set(target,next);
            Stage.event("screen gate: in place, choice "+mode);
        }catch(Throwable error){failed("install",error);}
    }

    private static void remove(){
        try{
            if(target!=null&&ours!=null&&stock!=null){
                Field slot=field(HsmTarget.class,DSIHandler.class);
                if(slot.get(target)==ours)slot.set(target,stock);
            }
        }catch(Throwable ignored){}
        ours=null;stock=null;
    }

    static void stop(){Asl.enqueue(new Runnable(){public void run(){ContentGate.remove();ScreenDoor.remove();remove();target=null;}});}

    /** true: the phone owns the main sound for music, but the radio has no connection for it: nothing is heard (ASL thread). */
    static boolean stuck(){
        try{
            return ours!=null&&connectedAt!=0&&soundType==MUSIC&&!talks&&!Reconnect.calling()&&ours.state.getCurrentMainAudioSource()==PHONE&&ours.state.getCurrentSoundStatus(MUSIC_CONNECTION)!=CONNECTED;
        }catch(Throwable error){failed("sound state",error);return false;}
    }

    /** The radio takes the main sound; play: the phone gets the play key a moment later and takes it again in the normal way. false: not possible here. ASL thread. */
    static boolean restart(boolean play){
        try{
            if(ours==null)return false;
            ours.audio.takeMainAudio("Take Audio: media connection is not set");
            restartAt=System.currentTimeMillis();stuckAt=0;
            if(!play)return true;
            final int mine=++turn;
            Thread wait=new Thread(new Runnable(){public void run(){
                try{Thread.sleep(PLAY_AFTER_MS);}catch(InterruptedException ignored){}
                Asl.enqueue(new Runnable(){public void run(){if(mine==turn&&connectedAt!=0&&!radioShown())PlayKey.send(PlayKey.PLAY);}});
            }},"mst2-eu-restart");
            wait.setDaemon(true);wait.start();
            return true;
        }catch(Throwable error){failed("restart",error);return false;}
    }

    /** The driver chose something else: no play any more. */
    static void noPlay(){turn++;}

    static boolean radioShown(){String now=ScreenDoor.screen();return "HMI_RADIO".equals(now)||"HMI_TV".equals(now);}

    /** Every 2 s: a silent phone that thinks it plays is set right. It plays on when the CarPlay screen or the MEDIA screen for the phone is shown; else it pauses, and what is heard stays. */
    private static void watchSound(long now){
        if(!stuck()||!TrackText.phonePlays()){stuckAt=0;return;}
        if(stuckAt==0||now<stuckAt){stuckAt=now;return;}
        if(now-stuckAt<STUCK_MS||MediaKey.trying()||restarts>=RESTARTS||now>=restartAt&&now-restartAt<RESTART_GAP_MS)return;
        String screen=ScreenDoor.screen();
        boolean play=ScreenDoor.CARPLAY.equals(screen)||ScreenDoor.MEDIA.equals(screen)&&MediaKey.standsForPhone();
        restarts++;
        Stage.event("screen gate: the phone plays without a sound connection ("+screen+"), sound taken"+(play?", play":""));
        restart(play);
    }

    /** The main sound goes back to the phone, as when the radio's own source ends (ASL thread). false: not possible here. */
    static boolean giveSound(){
        try{
            if(target==null||ours==null||target.getDSICarPlay()==null)return false;
            CarPlayHMIRequestParameterConfiguration ready=ours.state.getParamconfig();
            target.getDSICarPlay().requestModeChange(ready.getRessourceRequest(UNTAKE_SOUND),ready.getAppStateRequest(NO_APP_STATE),"User initiated");
            return true;
        }catch(Throwable error){failed("sound",error);return false;}
    }
}
