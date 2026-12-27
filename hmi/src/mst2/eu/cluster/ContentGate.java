package mst2.eu.cluster;

import de.vw.mib.asl.framework.internal.framework.ServiceManager;
import de.vw.mib.asl.internal.system.processor.manager.AudibleContentManager;
import de.vw.mib.asl.systemcommon.persistence.SystemCommon;
import de.vw.mib.genericevents.EventDispatcherHSM;
import de.vw.mib.genericevents.EventGeneric;
import de.vw.mib.genericevents.GenericEvents;
import de.vw.mib.genericevents.ServiceRegister;
import de.vw.mib.genericevents.Target;

import java.lang.reflect.Field;
import java.util.HashMap;
import java.util.Iterator;
import java.util.Map;

/* AID2 build: the screen stays where it is when the sound goes back to CarPlay.
 *
 * Stock behaviour (read from the HMI of P0879D): AudibleContentManager hears every change of the sound source (event CURRENT_CONTEXT). While MEDIA, RADIO or TV is the
 * content on the screen, it makes the part that belongs to the new source the content: for the source CarPlay that is the CarPlay screen. So the way from CD back
 * to USB, and play on the phone while the radio plays, opened the CarPlay screen although the phone had not asked for it (seen in the car, 2026-12-27).
 *
 * Here an observer of our own takes the place of the stock one and hands every event on to it, except this one: the new source is CarPlay, another entertainment
 * content is on the screen, and the phone is connected for longer than the first seconds (ScreenGate.settled). The APP key and the start of a connection go other
 * ways and are not touched. In the car (2026-12-27) this kept the last content of the radio right, but the screen came all the same, from another sender: see
 * ScreenDoor. ASL thread only. */
final class ContentGate {
    static final int CURRENT_CONTEXT=1400026,CARPLAY=7,ERROR_LIMIT=3,TRIES=60,NOTES=40;
    static final String CARPLAY_CONTENT="HMI_SMARTPHONEINTEGRATION";

    private static AudibleContentManager stock;
    private static Watcher ours;
    private static int stockId,tries,errors,notes;
    private static volatile int last;                          // the sound source told last
    private ContentGate(){}

    private static final class Watcher implements Target {
        private int id;
        public GenericEvents getMainObject(){return ServiceManager.eventMain;}
        public int getTargetId(){return id;}
        public void setTargetId(int id){this.id=id;}
        public void gotEvent(EventGeneric event)throws Exception{
            if(event.getReceiverEventId()!=CURRENT_CONTEXT)return;           // the dispatcher greets a new target with an event of its own
            boolean hold=false;
            try{
                int context=event.getInt(0);
                if(context==CARPLAY&&last!=CARPLAY)ScreenDoor.music();
                last=context;
                String content=content();
                hold=hold(context,content,ScreenGate.settled());
                if(notes<NOTES){notes++;Stage.event("content gate: sound source "+context+", screen "+content+(hold?", the screen stays":""));}
            }catch(Throwable error){hold=false;failed("look",error);}
            if(!hold&&stock!=null)stock.gotEvent(event);
        }
    }

    /** true: the phone is the source of the music. The audio manager itself names the NEW source already while it asks for it, so it cannot tell. */
    static boolean phone(){return last==CARPLAY;}

    /** true: the stock part must not hear of this change. */
    static boolean hold(int context,String content,boolean settled){return context==CARPLAY&&settled&&content!=null&&!CARPLAY_CONTENT.equals(content);}

    private static String content()throws Exception{
        Field[] all=AudibleContentManager.class.getDeclaredFields();
        for(int i=0;i<all.length;i++)if(all[i].getType()==SystemCommon.class){
            all[i].setAccessible(true);
            SystemCommon common=(SystemCommon)all[i].get(stock);
            return common==null?null:common.getLastContentId();
        }
        throw new Exception("no last content");
    }

    private static void failed(String where,Throwable error){
        errors++;
        if(errors<=ERROR_LIMIT)Stage.event("content gate: "+where+" failed: "+error+(errors==ERROR_LIMIT?", switched off":""));
    }

    /** Every 2 s, on the ASL thread (ScreenGate). */
    static void look(boolean killed){
        if(killed||errors>=ERROR_LIMIT){remove();return;}
        if(ours!=null||tries>=TRIES)return;
        tries++;
        try{
            EventDispatcherHSM dispatcher=ServiceManager.eventMain.getEventDispatcher();
            HashMap names=dispatcher.getTargets();                           // number of the target -> name of its class
            Iterator all=names.entrySet().iterator();
            Target found=null;int id=0;
            while(all.hasNext()&&found==null){
                Map.Entry one=(Map.Entry)all.next();
                if(!AudibleContentManager.class.getName().equals(one.getValue()))continue;
                id=((Integer)one.getKey()).intValue();
                found=dispatcher.getTarget(id);
            }
            if(!(found instanceof AudibleContentManager))return;             // not there yet
            stock=(AudibleContentManager)found;stockId=id;
            Watcher next=new Watcher();
            String task=dispatcher.getTaskId(id);
            next.setTargetId(task==null?dispatcher.registerTarget(next):dispatcher.registerTarget(next,task));      // the thread of the stock part
            ServiceRegister register=ServiceManager.eventMain.getServiceRegister();
            register.addObserver(CURRENT_CONTEXT,next.getTargetId());
            register.removeObserver(CURRENT_CONTEXT,stockId);
            ours=next;
            Stage.event("content gate: in place");
        }catch(Throwable error){failed("install",error);}
    }

    static void remove(){
        Watcher old=ours;
        ours=null;
        if(old==null)return;
        try{
            ServiceRegister register=ServiceManager.eventMain.getServiceRegister();
            register.addObserver(CURRENT_CONTEXT,stockId);
            register.removeObserver(CURRENT_CONTEXT,old.getTargetId());
            ServiceManager.eventMain.getEventDispatcher().unregisterTarget(old.getTargetId());
        }catch(Throwable ignored){}
        tries=0;
    }
}
