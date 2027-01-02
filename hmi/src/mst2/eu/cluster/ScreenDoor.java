package mst2.eu.cluster;

import de.vw.mib.app.desktop.ContentManager;
import de.vw.mib.asl.api.system.ASLSystemFactory;
import de.vw.mib.asl.api.system.contentprocessor.AbstractContentProcessor;
import de.vw.mib.asl.framework.internal.framework.ServiceManager;
import de.vw.mib.asl.internal.system.processor.stage.StageContentProcessor;
import de.vw.mib.genericevents.EventGeneric;

import java.io.PrintWriter;
import java.io.StringWriter;
import java.lang.reflect.Field;

/* AID2 build: the one door every change of the main screen goes through.
 *
 * Read from the HMI of P0879D: whoever wants another content on the screen (a key, the state machine of the HMI, the CarPlay part, the smartphone part) ends up in
 * StageContentProcessor, and that one tells the HMI through its ContentManager. ScreenGate and ContentGate hold two of the senders, but in the car (2026-12-27) the
 * CarPlay screen still opened 3 ms after the sound went to the phone (CD to USB, play on the phone): another sender. So the door itself is watched here.
 *
 * When the phone is connected for longer than the first seconds, the CarPlay screen comes in only
 *   - with the APP key,
 *   - from the main menu, when the driver touched the screen or a key of the radio just before,
 *   - back from a screen that lies over it for a while (climate, vehicle, ...), unless the sound went to the phone just before.
 * Any other time the HMI is not told, and the content that is shown is asked for again, so that the radio (its last content) and the smartphone part (which has heard
 * the request too and thinks that it is on the screen) are right again. If the APP key does not bring the screen after that, it is asked for here.
 * One content is not asked for again: the radio (FM, DAB) and TV would take the sound back at once, so that play on the phone did nothing while the radio was heard (in the car,
 * 2026-12-27, three times within 3 s). When the music just came to the phone, the MEDIA screen is asked for instead: there the USB button stands for the phone (MediaKey).
 * The same with the MEDIA screen itself while the CD or a card is heard (in the car, 2026-12-27: the content that was asked for again started the CD again, three times within 2 s,
 * until the phone believed that it plays and the radio had no sound connection for it): MediaKey takes that request, and if it cannot, nothing is asked for.
 * Without the keys of the radio (ViewKey) nothing is held: the APP key must always work. The choice of the owner is the one of ScreenGate.
 *
 * On the ASL thread, except appKey() and input(). Unchecked in a car. */
final class ScreenDoor {
    static final String CARPLAY=ContentGate.CARPLAY_CONTENT,MEDIA="HMI_MEDIA";
    static final int REQUEST_CONTENT=1075841838,ERROR_LIMIT=3,TRIES=60,NOTES=60;
    static final long APP_MS=3000,INPUT_MS=2000,SOUND_MS=6000,APP_WAIT_MS=900,MEDIA_GAP_MS=1500;

    private static StageContentProcessor stage;
    private static Door ours;
    private static int tries,errors,notes;
    private static volatile String shown;
    private static String before;
    private static boolean quiet;                              // the next update is the answer to our own request
    private static volatile boolean refused;                   // held since the CarPlay screen was shown last
    private static volatile long appAt,inputAt,soundAt;
    private static long musicAt,shownAt,mediaAt;
    private ScreenDoor(){}

    private static final class Door implements ContentManager {
        final ContentManager stock;
        Door(ContentManager stock){this.stock=stock;}
        public void updateContent(String area,String content){
            boolean stop=false;
            try{stop=arrives(content,System.currentTimeMillis());}catch(Throwable error){stop=false;failed("look",error);}
            if(!stop)stock.updateContent(area,content);
        }
    }

    /** true: the HMI must not hear of this content. */
    private static boolean arrives(String content,long now){
        if(quiet&&content!=null&&content.equals(shown)){quiet=false;return true;}
        quiet=false;
        boolean mine=CARPLAY.equals(content);
        if(mine&&ScreenGate.guards()&&ViewKey.listening()&&hold(shown,before,since(appAt,now),since(inputAt,now),since(soundAt,now))){
            refused=true;
            note("the CarPlay screen is held, "+shown+" stays; asked for by"+callers());
            final String back=shown;
            final boolean media=toMedia(shown,since(musicAt,now),since(shownAt,now)),stays=MEDIA.equals(shown)&&since(musicAt,now)<=SOUND_MS;
            Asl.enqueue(new Runnable(){public void run(){
                if(!back.equals(shown))return;
                if(media){
                    long time=System.currentTimeMillis();
                    if(since(mediaAt,time)<MEDIA_GAP_MS)return;                 // asked for already
                    if(MediaKey.started()){
                        mediaAt=time;
                        note("the phone plays, "+back+" -> MEDIA");
                        ask(MEDIA);
                        return;
                    }
                }
                if(stays){
                    long time=System.currentTimeMillis();
                    boolean again=since(mediaAt,time)<MEDIA_GAP_MS;
                    mediaAt=time;
                    if(!MediaKey.started()){if(!again)note("the phone plays, the MEDIA screen is not asked for again");return;}
                    if(!again)note("the phone plays, MEDIA stays and stands for it");
                }
                quiet=true;
                ask(back);
            }});
            return true;
        }
        if(content!=null&&!content.equals(shown)){
            note(shown+" -> "+content+(mine?", asked for by"+callers():""));
            before=shown;shown=content;shownAt=now;
        }
        if(mine)refused=false;
        return false;
    }

    /** The content on the screen, null = not known. */
    static String screen(){return ours==null?null:shown;}

    private static long since(long then,long now){return then==0||now<then?Long.MAX_VALUE:now-then;}

    /** The rule: shown = the content now, before = the one before it, then milliseconds since the APP key, any input at the radio, the sound went to the phone. */
    static boolean hold(String shown,String before,long app,long input,long sound){
        if(shown==null||CARPLAY.equals(shown)||!shown.startsWith("HMI_"))return false;
        if(shown.indexOf("OFF")>=0||shown.indexOf("CLOCK")>=0||shown.indexOf("SWDL")>=0||shown.indexOf("SERVICE")>=0||shown.indexOf("TESTMODE")>=0)return false;     // the radio is switched on: its last screen
        if(app<=APP_MS)return false;
        if(shown.endsWith("MENU"))return input>INPUT_MS;
        boolean own=shown.equals("HMI_MEDIA")||shown.equals("HMI_RADIO")||shown.equals("HMI_TV")||shown.equals("HMI_NAVI")||shown.equals("HMI_TRAFFIC");
        return own||!CARPLAY.equals(before)||sound<=SOUND_MS;
    }

    /** true: the MEDIA screen comes instead of the radio. Milliseconds since the music came to the phone and since this content is shown: the RADIO key is the later one otherwise. */
    static boolean toMedia(String shown,long music,long since){return ("HMI_RADIO".equals(shown)||"HMI_TV".equals(shown))&&music<=SOUND_MS&&music<=since;}

    /** The content is asked for as the parts of the radio do it. */
    private static void ask(String content){
        try{
            EventGeneric event=ServiceManager.mGenericEventFactory.newEvent();
            event.setString(0,content);
            ServiceManager.eventMain.getServiceRegister().triggerObserver(REQUEST_CONTENT,event);
        }catch(Throwable error){quiet=false;failed("ask",error);}
    }

    /** 0.5.3.24: the tile of the main menu asks for the App-Connect page. On the ASL thread. */
    static void request(String content){ask(content);}

    /** Who called, without this class: the last parts of the names. */
    private static String callers(){
        try{
            StringWriter text=new StringWriter();
            new Throwable().printStackTrace(new PrintWriter(text,true));
            String all=text.toString();
            StringBuffer out=new StringBuffer();
            int at=0,count=0;
            while(count<7&&(at=all.indexOf("at ",at))>=0){
                int end=all.indexOf('(',at);
                if(end<0)break;
                String name=all.substring(at+3,end);
                at=end;
                if(name.indexOf("ScreenDoor")>=0)continue;
                int dot=name.lastIndexOf('.');
                if(dot>0)dot=name.lastIndexOf('.',dot-1);
                out.append(' ').append(name.substring(dot+1));
                count++;
            }
            return out.toString();
        }catch(Throwable ignored){return "";}
    }

    /** The sound went to the phone (ScreenGate, ContentGate). */
    static void sound(){soundAt=System.currentTimeMillis();}
    /** The radio made the phone the source of the music (ContentGate); Siri and calls do not come here. */
    static void music(){musicAt=System.currentTimeMillis();sound();}
    /** A key of the radio or a touch of the screen (ViewKey). */
    static void input(long now){inputAt=now;}

    /** The APP key was pressed (ViewKey, not on the ASL thread; quick). */
    static void appKey(long now){
        appAt=now;
        if(!refused||ours==null)return;
        Thread wait=new Thread(new Runnable(){public void run(){
            try{Thread.sleep(APP_WAIT_MS);}catch(InterruptedException ignored){}
            Asl.enqueue(new Runnable(){public void run(){
                if(ours==null||!refused||!ScreenGate.guards()||CARPLAY.equals(shown))return;
                note("APP key: the CarPlay screen did not come, asked for here");
                ask(CARPLAY);
            }});
        }},"mst2-eu-appkey");
        wait.setDaemon(true);wait.start();
    }

    private static void note(String text){if(notes<NOTES){notes++;Stage.event("screen door: "+text);}}

    private static void failed(String where,Throwable error){
        errors++;
        if(errors<=ERROR_LIMIT)Stage.event("screen door: "+where+" failed: "+error+(errors==ERROR_LIMIT?", switched off":""));
    }

    private static Field field(Class type,Class wanted)throws Exception{
        Field[] all=type.getDeclaredFields();
        for(int i=0;i<all.length;i++)if(all[i].getType()==wanted){all[i].setAccessible(true);return all[i];}
        throw new Exception("no "+wanted.getName()+" in "+type.getName());
    }

    /** Every 2 s, on the ASL thread (ScreenGate). */
    static void look(boolean killed){
        if(killed||errors>=ERROR_LIMIT){remove();return;}
        if(ours!=null||tries>=TRIES)return;
        tries++;
        try{
            Object requests=ASLSystemFactory.getSystemApi()==null?null:ASLSystemFactory.getSystemApi().getStageContentRequestProcessor();
            if(requests==null)return;                          // not there yet
            StageContentProcessor found=(StageContentProcessor)field(requests.getClass(),StageContentProcessor.class).get(requests);
            if(found==null)return;
            Field slot=field(AbstractContentProcessor.class,ContentManager.class);
            ContentManager now=(ContentManager)slot.get(found);
            if(now==null)return;                               // the HMI is not up yet
            Door next=new Door(now);
            shown=found.getLastUserMode();before=null;shownAt=0;mediaAt=0;quiet=false;refused=false;
            slot.set(found,next);
            stage=found;ours=next;
            Stage.event("screen door: in place, "+shown);
        }catch(Throwable error){failed("install",error);}
    }

    static void remove(){
        Door old=ours;
        ours=null;refused=false;quiet=false;
        if(old==null)return;
        tries=0;
        try{
            Field slot=field(AbstractContentProcessor.class,ContentManager.class);
            if(slot.get(stage)==old)slot.set(stage,old.stock);
        }catch(Throwable ignored){}
    }
}
