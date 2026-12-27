package mst2.eu.cluster;

import de.vw.mib.asl.api.devicehandling.ASLDeviceHandlingFactory;
import de.vw.mib.asl.api.devicehandling.Device;
import de.vw.mib.asl.api.devicehandling.Devices;
import de.vw.mib.asl.api.devicehandling.MediumState;
import de.vw.mib.asl.framework.api.dsiproxy.DSIProxyFactory;
import de.vw.mib.asl.framework.api.entertainmentmanager.core.EntertainmentManagerCoreService;
import de.vw.mib.asl.framework.api.entertainmentmanager.participant.EntertainmentManagerParticipant;
import de.vw.mib.asl.framework.api.entertainmentmanager.participant.EntertainmentManagerParticipantService;
import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.framework.internal.entertainmentmanager.participant.EntertainmentParticipants;
import de.vw.mib.asl.framework.internal.framework.ServiceManager;
import de.vw.mib.asl.internal.list.impl.GenericASLList;
import de.vw.mib.asl.internal.media.playback.CurrentAudioSourceState;
import de.vw.mib.asl.internal.media.sourcehandling.clients.MediaDevices;
import de.vw.mib.asl.internal.media.sourcehandling.controller.SourceIconController;
import de.vw.mib.asl.internal.media.sourcehandling.state.DeviceCollector;
import de.vw.mib.asl.internal.media.sourcehandling.state.MediaCollector;
import de.vw.mib.collections.ints.IntObjectOptHashMap;
import de.vw.mib.genericevents.EventGeneric;
import de.vw.mib.genericevents.GenericEvents;
import de.vw.mib.genericevents.Target;

import java.lang.reflect.Field;

import generated.de.vw.mib.asl.internal.ListManager;

import org.dsi.ifc.carplay.DSICarplay;
import org.dsi.ifc.media.MediaCapabilities;
import org.dsi.ifc.media.MediaInfo;

/* AID2 build, an experiment: the MEDIA key does not take the sound away from CarPlay, and the USB button of the MEDIA screen stands for the phone.
 *
 * Stock behaviour: the MEDIA key asks the media part ("participant" 2 of the audio manager) for the sound; it starts its last or next playable source, so the
 * phone stops. A USB button without a stick does nothing. Here, only while CarPlay is connected:
 *   - the media part is wrapped at the audio manager. When CarPlay plays, or a USB button without a stick was the last source that was chosen, the request is
 *     not passed on. Instead the MEDIA screen is told "source USB, ready" (the track of the phone comes from MediaScreen), and when the phone is silent it gets
 *     the play button of its own CarPlay interface;
 *   - the choice of a source on the screen is watched as a second listener. A USB button without a stick does the same as above. Every other source (SD card, CD,
 *     Bluetooth, a USB stick) is left to the radio and takes the sound as always.
 *   - the USB button would be grey without a stick and could not be pressed to come back from the CD or the radio. The first free USB slot is therefore
 *     described as "a medium is in, its files are being deleted": it can be chosen, but not played, so the radio starts nothing of its own. Its real
 *     description comes back when CarPlay ends; a stick that is put in replaces it at once;
 *   - next, back, play and pause of the MEDIA screen are watched the same way and handed to the phone while the screen shows its track (MediaScreen).
 * Play and pause go through PlayKey: the CarPlay program of the radio knows next and back only. When the phone stays silent after play it gets, one after the other,
 * play/pause, the main sound back together with play, and play/pause once more. A phone that says it plays while nothing is heard gets the main sound back first, then play/pause
 * (in the car on 2026-12-27 only that helped). When the phone even owns the sound and the radio has no connection for it, the radio takes the sound first and play follows
 * (ScreenGate.restart). When nothing helps, the source that was marked before is marked again. The radio does not get a real USB or
 * iPod source by this.
 *
 * ASL thread only (the listener queues its work there). Own error budget; off together with MediaScreen (feat-mediascreen) or the kill switch. Unchecked in a car. */
final class MediaKey implements EntertainmentManagerParticipant {
    static final int MEDIA=2,CARPLAY=7,USB_DEVICE=2,ERROR_LIMIT=3,EVENT_MEDIA_WANTED=458,BUTTON_PLAY=19,BUTTON_PAUSE=18,BUTTON_TOGGLE=15,BUTTON_NEXT=9,BUTTON_BACK=10,PRESSED=0,RELEASED=1,READY=0,NOT_CONNECTED=5;
    static final int SOURCE_BUTTON=1073741826,SOURCE_ROW=1073744428,SCREEN_BACK=1073744425,SCREEN_NEXT=1073744426,SCREEN_STATE=1073741841;
    static final int SOURCE_LIST=56,TYPE_EMPTY=10,TYPE_FILES=7,NOT_PLAYABLE=0x100000|8192;      // deletion running, read only
    private static final int[] WATCHED={SOURCE_BUTTON,SOURCE_ROW,SCREEN_BACK,SCREEN_NEXT,SCREEN_STATE};
    private static final long[] STEP_MS={2500,5000,7500};
    private static final long PLAY_WAIT_MS=12000,STARTED_MS=3000,CHOICE_MS=1500;

    private static MediaKey wrapper;
    private static IntObjectOptHashMap table;
    private static Watcher watcher;
    private static int errors,tries;
    private static boolean on,told;
    private static volatile boolean showing;
    private static long playAt,startedAt;
    private static volatile long choiceAt;                       // a source was chosen on the screen
    private static volatile int choice;
    private static MediaCollector from;                          // the source of the radio that was marked before the USB button, null = none
    private static int step;
    private static MediumState slot;                             // the USB slot that can be chosen now, null = none
    private static MediaInfo slotOurs,slotStock;
    private static int slotTold;

    private final EntertainmentManagerParticipant stock;
    private MediaKey(EntertainmentManagerParticipant stock){this.stock=stock;}

    /** true: the request for the media part is ours. */
    static boolean ours(boolean on,boolean connected,boolean phonePlays,boolean usbChosen){return on&&connected&&(phonePlays||usbChosen);}

    /** The MEDIA key (ASL thread, inside the stock call). */
    public void doRequest(EntertainmentManagerCoreService core){
        boolean taken=false;
        try{
            if(errors<ERROR_LIMIT){
                boolean started=since(startedAt)<STARTED_MS;
                boolean plays=started||TrackText.carplayAudio()||ContentGate.phone()||core.getContext()==CARPLAY;
                MediaCollector marked=usb(marked());
                boolean chosen=since(choiceAt)<CHOICE_MS&&usb(choice)==null;          // the driver chose a source of the radio just now: it starts
                if(!chosen&&ours(on,connected(),plays,marked!=null)){
                    if(marked==null)marked=firstUsb();
                    if(marked!=null){show(marked,plays,started?"play on the phone":"MEDIA key");taken=true;if(started){startedAt=0;watch();}}
                }
            }
        }catch(Throwable error){failed("key",error);}
        if(!taken)stock.doRequest(core);
    }

    /** The phone began to play while the radio was heard, and the MEDIA screen is asked for next (ScreenDoor): true when it will stand for the phone. */
    static boolean started(){
        try{
            if(!on||errors>=ERROR_LIMIT||wrapper==null||table==null||table.get(MEDIA)!=wrapper||!connected()||usb(marked())==null&&firstUsb()==null)return false;
            startedAt=System.currentTimeMillis();
            return true;
        }catch(Throwable error){failed("start",error);return false;}
    }

    private static long since(long then){long now=System.currentTimeMillis();return then==0||now<then?Long.MAX_VALUE:now-then;}

    private static boolean connected(){return ClusterCarPlay.connectedState()==ClusterCarPlay.CONN_YES;}

    private static void failed(String where,Throwable error){
        errors++;
        Stage.event("media key: "+where+" failed: "+error+(errors==ERROR_LIMIT?", switched off":""));
    }

    private static Object field(Class type,Object object,Class wanted)throws Exception{
        Field[] all=type.getDeclaredFields();
        for(int i=0;i<all.length;i++)if(all[i].getType()==wanted){all[i].setAccessible(true);return all[i].get(object);}
        throw new Exception("no "+wanted.getName()+" in "+type.getName());
    }

    private static int marked()throws Exception{
        Field field=SourceIconController.class.getDeclaredField("previousAudioSource");
        field.setAccessible(true);
        return field.getInt(SourceIconController.getInstance())&0xffff;
    }

    /** The USB button with this number when no stick is behind it, else null. */
    private static MediaCollector usb(int id)throws Exception{
        if((id&0xffff)==0||(id&0xffff)==0xffff)return null;
        MediaDevices devices=(MediaDevices)field(SourceIconController.class,SourceIconController.getInstance(),MediaDevices.class);
        MediaCollector source;
        try{source=devices==null?null:devices.mediaCollectorFromObjectId(id);}
        catch(RuntimeException gone){return null;}                          // the stock lookup fails for a device that is no longer there
        return empty(source);
    }

    /** The marked source when it is one of the radio's own that can be played, else null. */
    private static MediaCollector own(){
        try{
            MediaDevices devices=(MediaDevices)field(SourceIconController.class,SourceIconController.getInstance(),MediaDevices.class);
            int id=marked();
            MediaCollector source=devices==null||id==0||id==0xffff?null:devices.mediaCollectorFromObjectId(id);
            return source==null||source==MediaCollector.EMPTY||source.getMedium()==null||!source.getMedium().getCurrentState().isPlayable()?null:source;
        }catch(Throwable gone){return null;}
    }

    private static MediaCollector empty(MediaCollector source){
        if(source==null||source==MediaCollector.EMPTY||source.getMedium()==null)return null;
        Device device=source.getMedium().getParent();
        if(device==null||device.getCurrentInfo()==null||device.getCurrentInfo().getDeviceType()!=USB_DEVICE)return null;
        return source.getMedium().getCurrentState().isPlayable()?null:source;
    }

    private static MediaCollector firstUsb(){
        Devices all=ASLDeviceHandlingFactory.getDeviceHandlingApi().getDevices();
        for(int i=0;all!=null&&i<all.count();i++){
            Device device=all.get(i);
            if(device==null||device.getCurrentInfo()==null||device.getCurrentInfo().getDeviceType()!=USB_DEVICE)continue;
            DeviceCollector slot=DeviceCollector.get(device);
            MediaCollector source=slot==null?null:empty(slot.getMainPartition());
            if(source!=null&&source.getAslDeviceID()>0)return source;
        }
        return null;
    }

    private static void show(MediaCollector source,boolean plays,String why){
        from=plays?null:own();
        ScreenGate.noPlay();
        ServiceManager.eventDispatcher.createAndSubmitHMIEvent(EVENT_MEDIA_WANTED);      // the stock request begins with the same
        SourceIconController.getInstance().setCurrentAudioSource(source);
        CurrentAudioSourceState.set(READY);
        showing=true;
        boolean stuck=!plays&&ScreenGate.stuck();
        Stage.event("media key: "+why+", USB button "+source.getAslDeviceID()+" stands for the phone, "+(plays?"it plays already":stuck?"its sound is stuck, sound taken, play":"play sent"));
        if(plays)return;
        if(!stuck||!ScreenGate.restart(true))press(BUTTON_PLAY);
        watch();
    }

    private static void watch(){playAt=System.currentTimeMillis();step=0;}

    private static void press(int button){
        if(button==BUTTON_PLAY||button==BUTTON_PAUSE||button==BUTTON_TOGGLE){
            PlayKey.send(button==BUTTON_PLAY?PlayKey.PLAY:button==BUTTON_PAUSE?PlayKey.PAUSE:PlayKey.TOGGLE);
            return;
        }
        DSICarplay phone=(DSICarplay)DSIProxyFactory.getDSIProxyAPI().getDSIProxy().getService(null,DSICarplay.class);
        phone.postButtonEvent(button,PRESSED);
        phone.postButtonEvent(button,RELEASED);
    }

    /** The phone is still silent: the next try. */
    private static void again(){
        boolean plays=TrackText.phonePlays();
        String what="nothing";
        if(ScreenGate.stuck()&&ScreenGate.restart(true))what="its sound is stuck, sound taken, play";
        else if(plays){
            if(step==0)what=ScreenGate.giveSound()?"sound given back":"sound not given back";
            else if(step==1){press(BUTTON_TOGGLE);what="play/pause";}
            else{press(BUTTON_PLAY);what="play";}
        }else if(step==1){what=ScreenGate.giveSound()?"sound given back":"sound not given back";press(BUTTON_PLAY);what+=", play";}
        else{press(BUTTON_TOGGLE);what="play/pause";}
        step++;
        Stage.event("media key: still silent, try "+(step+1)+": "+what+(plays?", the phone says it plays":""));
    }

    /** The phone's button for a button of the screen; -1 = none. */
    static int phoneButton(int event,int value){
        if(event==SCREEN_NEXT)return BUTTON_NEXT;
        if(event==SCREEN_BACK)return BUTTON_BACK;
        return event!=SCREEN_STATE?-1:value==1?BUTTON_PLAY:value==2?BUTTON_PAUSE:-1;
    }

    private static int pressTold;
    /** A button of the screen was pressed. */
    private static void pressed(int event,int value){
        if(!on||errors>=ERROR_LIMIT)return;
        try{
            int button=phoneButton(event,value);
            if(button==BUTTON_PAUSE){playAt=0;ScreenGate.noPlay();}                             // the driver wants silence: no more tries
            if(button<0||!connected()||!MediaScreen.showing())return;
            press(button);
            if(button==BUTTON_PLAY||button==BUTTON_PAUSE)MediaScreen.pressed(button==BUTTON_PLAY);
            if(pressTold++<20)Stage.event("media key: button "+button+" of the MEDIA screen sent to the phone");
        }catch(Throwable error){failed("button",error);}
    }

    /** The first USB slot without a stick can be chosen while the phone is there. */
    private static void slot(boolean wanted){
        MediumState next=null;
        if(wanted){
            MediaCollector source=firstUsb();
            if(source!=null)next=source.getMedium().getCurrentState();
        }
        if(slot!=null&&(next!=slot||next.getInfo()!=slotOurs)){
            if(slot.getInfo()==slotOurs)slot.setInfo(slotStock);
            slot=null;slotOurs=null;slotStock=null;
            if(next==null)showSources();
        }
        if(next==null||slot!=null)return;
        MediaInfo stock=next.getInfo();
        if(stock==null||stock.getMediaType()!=TYPE_EMPTY||next.isUserAvailable())return;
        MediaInfo info=new MediaInfo(stock.getDeviceID(),stock.getMediaID(),TYPE_FILES,stock.getUniqueMediaID(),stock.getName(),stock.getMountPoint(),NOT_PLAYABLE,stock.getMediaCaps()==null?new MediaCapabilities():stock.getMediaCaps());
        next.setInfo(info);
        if(next.isPlayable()){next.setInfo(stock);errors=ERROR_LIMIT;Stage.event("media key: the USB slot would be played, switched off");return;}
        slot=next;slotOurs=info;slotStock=stock;
        showSources();
        if(slotTold++<5)Stage.event("media key: the free USB slot can be chosen: "+next.isUserAvailable());
    }

    /** The buttons of the sources are drawn again. */
    private static void showSources(){
        GenericASLList list=ListManager.getGenericASLList(SOURCE_LIST);
        for(int i=0;list!=null&&i<list.getSize()&&i<16;i++){
            Object row=list.getRowItemCacheOnly(i);
            if(row!=null)list.updateListItem(i,row);
        }
    }

    /** true: the USB button stands for the phone; what the MEDIA screen still shows of a source of the radio is old (ASL thread). */
    static boolean standsForPhone(){return showing;}
    /** true: the phone was told to play and is not heard yet (ASL thread). */
    static boolean trying(){return playAt!=0;}

    /** Nothing more is sent to the phone. */
    private static void enough(){playAt=0;ScreenGate.noPlay();}

    /** The phone cannot be brought to play: the MEDIA screen belongs to the radio again. */
    private static void giveUp()throws Exception{
        enough();
        boolean back=showing&&from!=null&&usb(marked())!=null;
        Stage.event("media key: the phone did not start to play"+(back?", the source before is marked again":""));
        if(back){showing=false;SourceIconController.getInstance().setCurrentAudioSource(from);}
        from=null;
    }

    /** A source was chosen on the screen; the stock part has the same event. */
    private static void chosen(int id){
        if(!on||errors>=ERROR_LIMIT)return;
        try{
            MediaCollector source=connected()?usb(id):null;
            if(source!=null)show(source,TrackText.carplayAudio(),"source chosen");
            else{
                enough();from=null;
                if(showing){showing=false;Stage.event("media key: another source chosen");}
            }
        }catch(Throwable error){failed("choice",error);}
    }

    /** Every 2 s from TrackText. */
    static void tick(boolean wanted){
        on=wanted;
        if(errors>=ERROR_LIMIT)return;
        try{
            if(on&&tries<150)install();
            slot(on&&connected());
            if(playAt!=0){
                long now=System.currentTimeMillis();
                if(ScreenGate.radioShown()){enough();Stage.event("media key: the radio is chosen, no more tries");}
                else if(TrackText.carplayAudio()){playAt=0;from=null;Stage.event("media key: the phone plays, after try "+(step+1));}
                else if(step<STEP_MS.length&&now-playAt>=STEP_MS[step]&&now-playAt<=PLAY_WAIT_MS)again();
                else if(now<playAt||now-playAt>PLAY_WAIT_MS)giveUp();
            }
            if(showing){
                if(usb(marked())==null)showing=false;                       // the radio has marked a source of its own, or a stick was put in
                else if(!on||!connected()){showing=false;CurrentAudioSourceState.set(NOT_CONNECTED);}
                else if(TrackText.carplayAudio()&&CurrentAudioSourceState.get()!=READY)CurrentAudioSourceState.set(READY);
            }
        }catch(Throwable error){failed("look",error);}
    }

    /** The parts of the radio come up at different times; both hooks are tried until they are in place, and looked at again later. */
    private static void install()throws Exception{
        Object service=ASLFrameworkFactory.getASLFrameworkAPI().getServices().getASLComponentRegistry().getAPIInstance(EntertainmentManagerParticipantService.class);
        if(service instanceof EntertainmentParticipants){
            table=(IntObjectOptHashMap)field(EntertainmentParticipants.class,service,IntObjectOptHashMap.class);
            Object now=table.get(MEDIA);
            if(now instanceof EntertainmentManagerParticipant&&!(now instanceof MediaKey)){
                wrapper=new MediaKey((EntertainmentManagerParticipant)now);
                table.put(MEDIA,wrapper);
                Stage.event("media key: watching the MEDIA key");
            }
        }else{
            tries++;
            if(service!=null&&!told){told=true;Stage.event("media key: unknown audio manager "+service.getClass().getName());}
        }
        if(watcher==null){
            Watcher next=new Watcher();
            int id=ServiceManager.eventMain.getEventDispatcher().registerTarget(next);
            next.setTargetId(id);
            ServiceManager.eventMain.getServiceRegister().addObserver(WATCHED,id);
            watcher=next;
        }
    }

    static void stop(){
        on=false;
        try{slot(false);}catch(Throwable ignored){}
        try{
            if(showing){showing=false;CurrentAudioSourceState.set(NOT_CONNECTED);}
            enough();from=null;
            if(table!=null&&wrapper!=null&&table.get(MEDIA)==wrapper)table.put(MEDIA,wrapper.stock);
            wrapper=null;table=null;
            if(watcher!=null){
                ServiceManager.eventMain.getServiceRegister().removeObservers(WATCHED,watcher.getTargetId());
                ServiceManager.eventMain.getEventDispatcher().unregisterTarget(watcher.getTargetId());
                watcher=null;
            }
        }catch(Throwable ignored){}
    }

    private static final class Watcher implements Target {
        private int id;
        public GenericEvents getMainObject(){return ServiceManager.eventMain;}
        public int getTargetId(){return id;}
        public void setTargetId(int id){this.id=id;}
        public void gotEvent(EventGeneric event){
            try{
                int kind=event.getReceiverEventId();
                if(kind==SCREEN_BACK||kind==SCREEN_NEXT||kind==SCREEN_STATE){
                    final int button=kind,value=kind==SCREEN_STATE?event.getInt(0):0;
                    Asl.enqueue(new Runnable(){public void run(){pressed(button,value);}});
                    return;
                }
                if(kind!=SOURCE_BUTTON&&kind!=SOURCE_ROW)return;
                final int source=kind==SOURCE_BUTTON?event.getInt(0):(int)event.getLong(0);
                choice=source;choiceAt=System.currentTimeMillis();
                Asl.enqueue(new Runnable(){public void run(){chosen(source);}});
            }catch(Throwable error){failed("event",error);}
        }
    }
}
