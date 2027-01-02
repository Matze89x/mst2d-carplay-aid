package mst2.eu.cluster;

import de.vw.mib.asl.api.bap.dispatcher.BAPDispatcher;
import de.vw.mib.bap.datatypes.BAPEntity;
import de.vw.mib.bap.functions.ArrayListener;
import de.vw.mib.bap.functions.BAPFunction;
import de.vw.mib.bap.functions.BAPFunctionController;
import de.vw.mib.bap.functions.MethodListener;
import de.vw.mib.bap.functions.Property;
import de.vw.mib.bap.functions.PropertyListener;
import de.vw.mib.bap.mqbab2.audiosd.functions.ActiveSource;
import de.vw.mib.bap.mqbab2.audiosd.functions.CurrentStationHandle;
import de.vw.mib.bap.mqbab2.audiosd.functions.CurrentStationInfo;
import de.vw.mib.bap.mqbab2.common.api.BAPFunctionControlUnitExt;
import de.vw.mib.bap.mqbab2.common.api.adapter.AbstractBAPDataPool;
import de.vw.mib.bap.mqbab2.common.api.stages.BAPStage;
import de.vw.mib.bap.mqbab2.common.api.stages.BAPStageContext;
import de.vw.mib.bap.mqbab2.common.api.stages.Function;
import de.vw.mib.bap.mqbab2.generated.audiosd.serializer.ActiveSource_Status;
import de.vw.mib.bap.mqbab2.generated.audiosd.serializer.CurrentStationInfo_Status;
import de.vw.mib.bap.mqbab2.generated.audiosd.serializer.CurrentStation_Handle_Status;

import java.io.File;
import java.io.FileInputStream;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.util.Iterator;

/* Title, artist and album of the phone in the media display of the instrument cluster (beta.30).
 *
 * Stock behaviour: while CarPlay is the audio source, the cluster function "current station info" (audio, function 21 of control unit 49) sends the fixed
 * text "Apple CarPlay". Here: a small thread reads the now-playing object of the radio (NowPlaying) once a second, four times while the MEDIA screen shows it. The stock function object is left as it
 * is; only the object it hands its finished status to (its "context") is wrapped. When a status with the text "Apple CarPlay" passes by and the phone has a
 * title, the three text fields are replaced (title, artist, album with the stock type numbers 72, 73, 74). Every other status passes untouched, so radio,
 * USB, Bluetooth and Android Auto are as from the factory. No stock class is replaced and nothing is written to the radio.
 *
 * COVER (beta.31, an experiment, way of the reference project tetesh/mst2-delphi-mod rebuilt without replacing stock classes): the cluster asks for a cover
 * only for sources that can have one, and CarPlay is none. While CarPlay plays, a title is known and the picture file of the track is complete, the two
 * more status values of the same control unit are replaced on their way out: "active source" says USB (source type 19) and "current station handle" says
 * handle 1. The stock cover use case then answers the cluster's question; CoverBridge hands it the picture file. The moment one of the conditions ends,
 * both values are sent again as the radio made them. Off alone: the file /dev/shmem/mst2-eu-feat-cover with "0" as first character.
 *
 * Off: the kill switch, or the file /dev/shmem/mst2-eu-feat-nowplaying with "0" as first character. Then nothing is replaced and the stock text returns
 * with the next status. Any error counts and switches this part off after 5 errors (the stock text stays). Unchecked in a car. */
final class TrackText implements Runnable {
    static final String SWITCH="/dev/shmem/mst2-eu-feat-nowplaying",COVER_SWITCH="/dev/shmem/mst2-eu-feat-cover";
    static final int USB_SOURCE=19,CARPLAY_SOURCE=37,COVER_HANDLE=1;
    static final String STOCK_TEXT="Apple CarPlay";
    static final int AUDIO_UNIT=49,ERROR_LIMIT=5,MAX_FILE=8192;
    static final long PERIOD_MS=250;
    static final int PARTS=4;                                    // after 4 periods everything is looked at, in between only the track while the MEDIA screen shows it

    private static volatile NowPlaying current=NowPlaying.NONE;   // written by the reader thread, read on the ASL thread
    private static volatile boolean enabled=true;
    private static volatile String coverFile;                     // the complete picture file of the current track, or null (reader thread)
    private static volatile boolean carplayAudio;
    private static boolean projecting;               // ASL thread: the stock text of CarPlay passed last; source and handle are replaced now
    private static int stockSource=-1;                            // ASL thread: the source type the radio sent last
    private static int errors,replaced;
    private static boolean told;
    private static TrackText running;
    private volatile boolean stop;
    private int rounds;

    static synchronized void start(){
        if(running!=null)return;
        running=new TrackText();
        Thread thread=new Thread(running,"mst2-eu-nowplaying");
        thread.setDaemon(true);thread.start();
    }

    static synchronized void stop(){
        if(running!=null){running.stop=true;running=null;}
        current=NowPlaying.NONE;enabled=false;coverFile=null;
        Asl.enqueue(new Runnable(){public void run(){MediaKey.stop();}});
        Asl.enqueue(new Runnable(){public void run(){media(false,NowPlaying.NONE,null,false,-1);}});
        Asl.enqueue(new Runnable(){public void run(){refresh(true);}});     // the stock text comes back with the next status
    }

    private static void error(String where,Throwable error){
        errors++;Stage.inc(Stage.TRACK_ERRORS);
        if(errors<=ERROR_LIMIT)Stage.event("now playing: "+where+" failed: "+error);
        if(errors==ERROR_LIMIT)Stage.event("now playing: switched off after "+ERROR_LIMIT+" errors, the stock text stays");
    }

    private static boolean switchedOff(String path){
        FileInputStream in=null;
        try{
            File file=new File(path);
            if(!file.isFile())return false;
            in=new FileInputStream(file);
            return in.read()=='0';
        }catch(Throwable ignored){return false;
        }finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    private static NowPlaying read(){
        FileInputStream in=null;
        try{
            File file=new File(NowPlaying.FILE);
            if(!file.exists())return NowPlaying.NONE;
            in=new FileInputStream(file);
            byte[] data=new byte[MAX_FILE];
            int used=0;
            while(used<data.length){int n=in.read(data,used,data.length-used);if(n<=0)break;used+=n;}
            return NowPlaying.parse(new String(data,0,used,"UTF-8"));
        }catch(Throwable ignored){return NowPlaying.NONE;
        }finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    /** The path of the picture file when it is complete (as large as the phone said, or not empty when it said no size); else null. Pure. */
    static String coverReady(NowPlaying now,File file){
        if(now==null||now.artPath()==null||file==null)return null;
        try{
            if(!file.isFile())return null;
            long size=file.length();
            if(size<=0||size>2*1024*1024)return null;
            if(now.artSize>0&&size!=now.artSize)return null;
            return file.getPath();
        }catch(Throwable error){return null;}
    }

    public void run(){
        while(!stop){
            long pause=screenBusy?clock.untilNext(PERIOD_MS):PERIOD_MS;            // while the MEDIA screen shows the track: awake when its second changes
            try{Thread.sleep(pause);}catch(InterruptedException ignored){}
            if(stop)break;
            try{
                if((waited+=pause)<PERIOD_MS*PARTS&&!news())continue;
                waited=0;
                rounds++;
                boolean on=errors<ERROR_LIMIT&&!Guard.killed()&&!switchedOff(SWITCH);
                NowPlaying now=on?read():NowPlaying.NONE;
                String cover=on&&now.usable()&&!switchedOff(COVER_SWITCH)?coverReady(now,new File(String.valueOf(now.artPath()))):null;
                boolean changed=on!=enabled||!now.same(current)||(cover==null?coverFile!=null:!cover.equals(coverFile));
                if(on&&!now.same(current))Stage.inc(Stage.TRACK_CHANGES);   // 0.5.3.10: a number only, never the title
                enabled=on;current=now;coverFile=cover;
                // a change is told at once; every 10 rounds the wrapper is looked after (the stock side builds its functions anew at times)
                final boolean again=NowPlaying.keepAlive(rounds,on,carplayAudio,now.usable());   // 0.5.3.18
                if(again&&!changed)Stage.inc(Stage.TRACK_RESENT);
                final boolean send=changed||again;
                if(send||rounds%10==0)Asl.enqueue(new Runnable(){public void run(){refresh(send);}});
                final boolean media=!Guard.killed()&&!switchedOff(MediaScreen.SWITCH);
                screen(on&&media);
                if(rounds%2==0)Asl.enqueue(new Runnable(){public void run(){MediaKey.tick(media);}});
            }catch(Throwable error){error("reader",error);}
        }
    }

    private static boolean screenBroken;                         // ASL thread
    /** Nothing may leave this method, also not a class of the radio that cannot be loaded: it runs on the radio's own thread. */
    private static void media(boolean want,NowPlaying now,String cover,boolean look,long at){
        if(screenBroken)return;
        try{
            MediaScreen.update(want,now,cover,at);
            if(look)MediaScreen.note();
        }catch(Throwable error){screenBroken=true;Stage.event("media screen: not possible here: "+error);}
    }
    private long waited;                                         // since the last round that looked at everything
    private long second=-1;                                      // the second of the track that was handed to the screen last
    /** A short round: true = another track or another state, everything is looked at now; else only the time on the MEDIA screen goes on. */
    private boolean news(){
        if(!screenBusy||!enabled||!carplayAudio)return false;
        NowPlaying now=read();
        if(!now.same(current))return true;
        current=now;
        final long at=clock.look(now,System.currentTimeMillis());
        if(at>=0&&at/1000!=second){second=at/1000;Asl.enqueue(new Runnable(){public void run(){time(at);}});}
        return false;
    }
    private static void time(long at){
        if(screenBroken)return;
        try{MediaScreen.time(at);}catch(Throwable error){screenBroken=true;Stage.event("media screen: not possible here: "+error);}
    }
    private boolean screenBusy;
    private final TrackClock clock=new TrackClock();
    /** AID2 build: the MEDIA screen of the radio follows (see MediaScreen); looked at every round while CarPlay plays, and once more when that ends. */
    private void screen(boolean on){
        final long at=clock.look(current,System.currentTimeMillis());
        second=at<0?-1:at/1000;
        final boolean want=on&&(carplayAudio||MediaKey.standsForPhone())&&current.usable();      // a paused track too, once the USB button stands for the phone
        if(!want&&!screenBusy)return;
        screenBusy=want;
        final NowPlaying now=current;
        final String cover=now.usable()?coverReady(now,new File(String.valueOf(now.artPath()))):null;
        final boolean look=want&&rounds%3==0;
        Asl.enqueue(new Runnable(){public void run(){media(want,now,cover,look,at);}});
    }

    /** true: the radio plays the sound of CarPlay (told by its own text for the cluster). */
    static boolean carplayAudio(){return carplayAudio;}

    /** true: the phone itself says that it plays. */
    static boolean phonePlays(){NowPlaying now=current;return now!=null&&now.playback==NowPlaying.PLAYING;}

    /** For the status page of the menu: "title - artist" of what the phone plays, or an empty text. */
    static String shown(){
        NowPlaying now=current;
        if(now==null||!now.usable())return "";
        return now.artist.length()==0?now.title:now.title+" - "+now.artist;
    }

    /** For the status page of the menu: "shown", "file" or "none". */
    static String coverState(){return coverFile==null?"none":projecting?"shown":"file";}

    /* ---- ASL thread only from here on ---- */

    private static Field contextField;

    static Field contextField()throws Exception{
        if(contextField!=null)return contextField;
        Field[] fields=Function.class.getDeclaredFields();
        Field found=null;
        for(int i=0;i<fields.length;i++){
            if(fields[i].getType()==BAPStageContext.class){
                if(found!=null)throw new Exception("more than one context field");
                found=fields[i];
            }
        }
        if(found==null)throw new Exception("no context field");
        found.setAccessible(true);
        contextField=found;
        return found;
    }

    /** The stock function object of the given class, or null while the audio unit is not there yet. */
    private static Function function(Class type)throws Exception{return function(AUDIO_UNIT,type);}

    static Function function(int number,Class type)throws Exception{
        Object dispatcher=new ServiceSwap(BAPDispatcher.class).current();
        if(!(dispatcher instanceof BAPDispatcher))return null;
        Object unit=((BAPDispatcher)dispatcher).getLogicalControlUnit(number);
        if(!(unit instanceof BAPFunctionControlUnitExt))return null;
        AbstractBAPDataPool pool=((BAPFunctionControlUnitExt)unit).getContextDataPool();
        if(pool==null)return null;
        Iterator stages=pool.stagesIterator();
        while(stages!=null&&stages.hasNext()){
            Object stage=stages.next();
            if(type.isInstance(stage))return (Function)stage;
        }
        return null;
    }

    /** true: the function hands its status to the wrapper (put in place now when it was missing and this part is on). */
    private static boolean wrap(Function function)throws Exception{
        if(function==null)return false;
        Field field=contextField();
        Object context=field.get(function);
        if(context==null)return false;                               // not initialised by the stock side yet
        if(context instanceof Context)return true;
        if(!enabled)return false;                                    // off and never wrapped: nothing to do
        function.setDelegate(new Context((BAPStageContext)context));
        if(!(field.get(function) instanceof Context))throw new Exception("the wrapper did not stay");
        return true;
    }

    /** true: source and handle are to be replaced right now. */
    private static boolean wanted(){
        NowPlaying now=current;
        return enabled&&carplayAudio&&coverFile!=null&&now!=null&&now.usable()&&(stockSource==CARPLAY_SOURCE||stockSource==USB_SOURCE||stockSource==0);
    }

    /** The picture file for the stock cover use case, or null when the cover is not ours right now (CoverBridge asks). ASL thread. */
    static String projectedCover(){return projecting?coverFile:null;}

    /** Lets the radio send "active source" and "current station handle" again; the wrapper replaces them or not. */
    private static void resend(){
        try{
            Function source=function(ActiveSource.class),handle=function(CurrentStationHandle.class);
            boolean both=wrap(source)&wrap(handle);
            if(!both)return;
            Method compute=ActiveSource.class.getDeclaredMethod("computeActiveSourceStatus",new Class[0]);
            Method send=ActiveSource.class.getDeclaredMethod("sendActiveSourceStatus",new Class[]{ActiveSource_Status.class});
            compute.setAccessible(true);send.setAccessible(true);
            send.invoke(source,new Object[]{compute.invoke(source,new Object[0])});
            ((CurrentStationHandle)handle).process(-1);
        }catch(Throwable error){error("cover resend",error);}
    }

    /** false: the stock function has no timer yet (not initialised), it must not be asked to send. An unknown layout counts as ready. */
    private static boolean ready(CurrentStationInfo function){
        try{
            Field timer=CurrentStationInfo.class.getDeclaredField("timer");
            timer.setAccessible(true);
            return timer.get(function)!=null;
        }catch(Throwable unknown){return true;}
    }

    /** Puts the wrappers in place where they are missing; send (something changed) or a new wrapper lets the stock functions send their status again. */
    static void refresh(boolean send){
        if(errors>=ERROR_LIMIT)return;
        try{
            Function function=function(CurrentStationInfo.class);
            if(function==null)return;
            Object before=contextField().get(function);
            if(!wrap(function))return;
            if(!(before instanceof Context)){
                if(!told){told=true;Stage.event("now playing: wrapper in place");}
                send=true;
            }
            if(send&&ready((CurrentStationInfo)function))function.process(-1);
            // the cover: source and handle follow the text; before the first use the source is sent once, so the radio's own source type is known.
            // A new track needs no new source or handle: CoverBridge tells the stock use case that the picture changed.
            boolean switched=false;
            if(wanted()!=projecting||(stockSource<0&&enabled&&carplayAudio&&coverFile!=null)){
                resend();
                boolean now=wanted();
                if(now!=projecting){
                    projecting=now;
                    Stage.event(now?"cover: source and handle say USB, picture offered":"cover: source and handle as the radio made them");
                    resend();
                    switched=true;
                }
            }
            // 0.5.3.13: the title went out before the source changed; it is asked to go out once more (the stock function sends it, or notes it for its own pause timer)
            if(NowPlaying.titleAgain(switched,enabled,carplayAudio)&&ready((CurrentStationInfo)function)){function.process(-1);Stage.inc(Stage.TRACK_RESENT);}
            CoverBridge.update(projecting?coverFile:null);
        }catch(Throwable error){error("refresh",error);}
    }

    /** The status that goes out instead (a new object, the radio's own one stays untouched), or the given one. Pure but for the three state fields. */
    static Object replaced(Object entity){
        if(entity instanceof ActiveSource_Status){
            ActiveSource_Status stock=(ActiveSource_Status)entity;
            stockSource=stock.sourceType;
            if(!projecting||!wanted())return entity;
            ActiveSource_Status wire=new ActiveSource_Status();
            wire.sourceType=USB_SOURCE;wire.sourceList_Reference=0;wire.typeOfNumber=5;wire.list_State=3;
            wire.listAvailable.mediaBrowserListAvailable=true;
            wire.listAvailable2.lastStationListAvailable=stock.listAvailable2.lastStationListAvailable;
            return wire;
        }
        if(entity instanceof CurrentStation_Handle_Status){
            if(!projecting||!wanted())return entity;
            CurrentStation_Handle_Status wire=new CurrentStation_Handle_Status();
            wire.fsgHandle=COVER_HANDLE;wire.fsgHandle_absolutePosition=COVER_HANDLE;
            return wire;
        }
        return entity;
    }

    /** true: the three text fields were replaced. */
    static boolean rewrite(Object entity,NowPlaying now,boolean on){
        if(!on||now==null||!now.usable()||!(entity instanceof CurrentStationInfo_Status))return false;
        CurrentStationInfo_Status status=(CurrentStationInfo_Status)entity;
        if(!STOCK_TEXT.equals(status.primaryInformation.toString()))return false;
        status.primaryInformation.setContent(now.title);status.pi_Type=CurrentStationInfo_Status.PI_TYPE_TITLE_FORBIDDEN_IN_CASE_OF_LEGACY_AUDIO_CD;
        status.secondaryInformation.setContent(now.artist);status.si_Type=CurrentStationInfo_Status.PI_TYPE_ARTIST;
        status.tertiaryInformation.setContent(now.album);status.ti_Type=CurrentStationInfo_Status.PI_TYPE_ALBUM;
        return true;
    }

    /* The stock context with one difference: the listener for properties is the one below. */
    private static final class Context implements BAPStageContext {
        private final BAPStageContext stock;
        private PropertyListener stockListener;
        private Listener listener;
        Context(BAPStageContext stock){this.stock=stock;}
        public void updateStages(BAPStage stage,int[] ids,Object value){stock.updateStages(stage,ids,value);}
        public BAPEntity dequeueBAPEntity(BAPStage stage,Class type){return stock.dequeueBAPEntity(stage,type);}
        public int getLogicalControlUnitID(){return stock.getLogicalControlUnitID();}
        public ArrayListener getArrayListener(BAPFunctionController controller){return stock.getArrayListener(controller);}
        public MethodListener getMethodListener(BAPFunctionController controller){return stock.getMethodListener(controller);}
        public PropertyListener getPropertyListener(BAPFunctionController controller){
            PropertyListener now=stock.getPropertyListener(controller);
            if(now==null)return null;
            if(now!=stockListener||listener==null){stockListener=now;listener=new Listener(now);}
            return listener;
        }
    }

    private static final class Listener implements PropertyListener {
        private final PropertyListener stock;
        Listener(PropertyListener stock){this.stock=stock;}
        public boolean statusProperty(BAPEntity entity,Property property){
            try{
                if(errors<ERROR_LIMIT){
                    if(entity instanceof CurrentStationInfo_Status){
                        boolean carplay=STOCK_TEXT.equals(((CurrentStationInfo_Status)entity).primaryInformation.toString());
                        if(carplay!=carplayAudio){
                            carplayAudio=carplay;
                            Asl.enqueue(new Runnable(){public void run(){refresh(false);}});     // source and handle follow
                        }
                        if(rewrite(entity,current,enabled)){replaced++;Stage.inc(Stage.TRACK_HANDED);if(replaced==1)Stage.event("now playing: first title handed to the cluster function");}
                    }else entity=(BAPEntity)replaced(entity);
                }
            }catch(Throwable error){error("rewrite",error);}
            return stock.statusProperty(entity,property);
        }
        public boolean statusAckProperty(BAPEntity entity,Property property){return stock.statusAckProperty(entity,property);}
        public void requestError(int code,BAPFunction function){stock.requestError(code,function);}
    }
}
