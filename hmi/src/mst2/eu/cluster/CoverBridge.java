package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.internal.kombipictureserver.common.api.adaptation.asl.AdaptationService;
import de.vw.mib.asl.internal.kombipictureserver.common.api.bap.audiosd.BapAudioSdActiveSource;
import de.vw.mib.asl.internal.kombipictureserver.common.api.bap.audiosd.BapAudioSdCurrentStationHandle;
import de.vw.mib.asl.internal.kombipictureserver.common.api.bap.audiosd.BapAudioSdService;
import de.vw.mib.asl.internal.kombipictureserver.common.api.media.asl.MediaCoverArtService;
import de.vw.mib.asl.internal.kombipictureserver.common.states.HsmContextDelegate;
import de.vw.mib.asl.internal.kombipictureserver.usecaces.CoverArt;

import org.dsi.ifc.global.ResourceLocator;

import java.lang.reflect.Field;
import java.lang.reflect.Method;

/* The picture of the CarPlay track for the stock cover use case (beta.31, an experiment; see TrackText).
 *
 * The radio has a ready use case that answers the cluster's question for a cover (de.vw.mib.asl.internal.kombipictureserver.usecaces.CoverArt, category
 * 1480001 of the picture server target). It asks a small service for the picture of the current media track. Here that service object is wrapped inside the one
 * use case object: while TrackText says a CarPlay picture is to be shown, the wrapper answers with the picture file the radio's own CarPlay program stored
 * (/tmp/CarPlay_AlbumArt_<n>.jpeg); at all other times it passes the stock answer through. No stock class is replaced, nothing is written.
 * ASL thread only. Every error counts in TrackText's error budget (5 errors switch title and cover off). Unchecked in a car. */
final class CoverBridge {
    /* AID2 build: the number the picture server is registered under. The radio starts its modules from the list in
     * /extbin/apps/hmi/HMI/res/configurationmanager.res and gives each one the number written there: PictureServerController has 4700002 in P0879D
     * STD2Nav EU. 1480000 is only the default inside the class (getDefaultTargetId), nothing is registered under it; asking for it was the reason for
     * "the picture server of the radio is not there" in the car. */
    static final int[] TARGETS={4700002,1480000};
    static final int CATEGORY=1480001;
    private static String pushed;
    private static boolean told,updating,asked,settingTold;
    private static int looked;

    /** Notes once that the cluster itself asked for the picture (the question arrives through dsiKombiPictureServerIndicationCoverArt; the radio also
     * fetches the picture on its own when its source changes). Looks at the callers at most 20 times. */
    private static void request(){
        if(asked||looked>=20)return;
        looked++;
        try{
            java.io.StringWriter text=new java.io.StringWriter();
            new Throwable().printStackTrace(new java.io.PrintWriter(text,true));
            if(text.toString().indexOf("IndicationCoverArt")>=0){asked=true;Stage.event("cover: the cluster asked for the picture");}
        }catch(Throwable ignored){}
    }
    private CoverBridge(){}

    private static final class Service implements MediaCoverArtService {
        final MediaCoverArtService stock;
        Service(MediaCoverArtService stock){this.stock=stock;}
        public ResourceLocator getCoverArt(){
            String path=null;
            try{path=TrackText.projectedCover();}catch(Throwable ignored){}
            if(path==null)return stock.getCoverArt();
            if(!updating)request();
            return new ResourceLocator(path);
        }
        public boolean isCoverValid(){
            String path=null;
            try{path=TrackText.projectedCover();}catch(Throwable ignored){}
            return path!=null||stock.isCoverValid();
        }
    }

    /* AID2 build: the use case answers the cluster only when source type and station handle of the question are the ones it knows itself. The cluster was told
     * "USB, handle 1" (TrackText), so while a CarPlay picture is on show the use case has to hear the same; otherwise the stock numbers pass through. */
    private static boolean ours(){try{return TrackText.projectedCover()!=null;}catch(Throwable ignored){return false;}}
    private static final class Audio implements BapAudioSdService {
        final BapAudioSdService stock;
        Audio(BapAudioSdService stock){this.stock=stock;}
        public BapAudioSdActiveSource getActiveSource(){
            final BapAudioSdActiveSource now=stock.getActiveSource();
            if(!ours())return now;
            return new BapAudioSdActiveSource(){
                public int getActiveSourceSourceType(){return TrackText.USB_SOURCE;}
                public int getActiveSourceSourceListReference(){return now==null?0:now.getActiveSourceSourceListReference();}
            };
        }
        public BapAudioSdCurrentStationHandle getCurrentStationHandle(){
            final BapAudioSdCurrentStationHandle now=stock.getCurrentStationHandle();
            if(!ours())return now;
            return new BapAudioSdCurrentStationHandle(){
                public int getCurrentStationHandleCurrentStationHandle(){return TrackText.COVER_HANDLE;}
                public int getCurrentStationHandlePresetListReference(){return now==null?0:now.getCurrentStationHandlePresetListReference();}
                public int getCurrentStationHandlePresetListAbsPos(){return now==null?0:now.getCurrentStationHandlePresetListAbsPos();}
            };
        }
    }

    private static String lastNote;
    /** Why there is no cover yet: each reason once in a row, so the log names the step that is missing. */
    private static void note(String text){if(!text.equals(lastNote)){lastNote=text;Stage.event("cover: "+text);}}

    /** The stock use case object, or null while that part of the radio is not there. findCategory() of the controller of P0879D always answers null
     * (its code is "return null"); getCategory() asks the category manager. */
    private static CoverArt useCase()throws Exception{
        Object target=null;
        for(int i=0;i<TARGETS.length&&target==null;i++)
            target=ASLFrameworkFactory.getASLFrameworkAPI().getServices().getGenericEvents().getEventDispatcher().getTarget(TARGETS[i]);
        if(target==null){note("the picture server of the radio is not there");return null;}
        setting(target);
        Method find=target.getClass().getMethod("getCategory",new Class[]{Integer.TYPE});
        Object category=find.invoke(target,new Object[]{new Integer(CATEGORY)});
        if(category instanceof CoverArt)return (CoverArt)category;
        note("the cover use case is not there: "+category);
        return null;
    }

    /** Writes down once what the radio's coding says about pictures for the cluster (adaptation 0B5A, byte 6: bit 0 cover, bit 1 station logo, bit 2
     * picture of the caller). With all three off the radio does not offer its picture server on the MOST ring at all, then no cover can appear.
     * Only read, never changed; a fault here must not stop the cover. */
    private static void setting(Object target){
        if(settingTold)return;
        settingTold=true;
        try{
            Object service=((HsmContextDelegate)target).getServiceProvider().getService(target,AdaptationService.class);
            AdaptationService coding=(AdaptationService)service;
            Stage.event("cover: coding of the radio for cluster pictures: cover "+on(coding.isMostCapabilityCoverArtSet())+
                ", station logo "+on(coding.isMostCapabilityStationArtSet())+", caller "+on(coding.isMostCapabilityCallPictureSet()));
        }catch(Throwable unknown){Stage.event("cover: coding of the radio for cluster pictures not readable: "+unknown);}
    }
    private static String on(boolean set){return set?"on":"off";}

    private static Object field(CoverArt cover,String name)throws Exception{
        Field field=CoverArt.class.getDeclaredField(name);field.setAccessible(true);return field.get(cover);
    }

    private static Object fetch(CoverArt cover,String getter)throws Exception{
        Method method=CoverArt.class.getDeclaredMethod(getter,new Class[0]);method.setAccessible(true);return method.invoke(cover,new Object[0]);
    }

    private static void put(CoverArt cover,String name,Object value)throws Exception{
        Field field=CoverArt.class.getDeclaredField(name);field.setAccessible(true);field.set(cover,value);
        if(field.get(cover)!=value)throw new Exception("the cover wrapper did not stay: "+name);
    }

    /** true: both services of the use case are wrapped (put in place now when they were not). */
    private static boolean wrap(CoverArt cover)throws Exception{
        // the stock getters fetch the service and register the use case as its listener; only then the wrapper goes into the field
        if(!(field(cover,"_mediaCoverArtService") instanceof Service)){
            Object stock=fetch(cover,"getMediaCoverArtService");
            if(!(stock instanceof MediaCoverArtService)){note("no media picture service");return false;}
            put(cover,"_mediaCoverArtService",new Service((MediaCoverArtService)stock));
        }
        if(!(field(cover,"_bapAudioSdService") instanceof Audio)){
            Object stock=fetch(cover,"getBapAudioSdService");
            if(!(stock instanceof BapAudioSdService)){note("no audio service");return false;}
            put(cover,"_bapAudioSdService",new Audio((BapAudioSdService)stock));
        }
        if(!told){told=true;Stage.event("cover: wrapper in place");}
        return true;
    }

    /** The source type the use case remembers follows the one the cluster was told. true: it had to be changed. */
    private static boolean source(CoverArt cover)throws Exception{
        BapAudioSdActiveSource now=((Audio)field(cover,"_bapAudioSdService")).getActiveSource();
        if(now==null)return false;
        int type=now.getActiveSourceSourceType();
        if(((Integer)field(cover,"_bapActiveSourceType")).intValue()==type)return false;
        Method set=CoverArt.class.getDeclaredMethod("setBapActiveSourceType",new Class[]{Integer.TYPE});
        set.setAccessible(true);set.invoke(cover,new Object[]{new Integer(type)});
        return true;
    }

    /** path: the picture file to show, or null (the stock answer counts again). Called at every refresh of TrackText. */
    static void update(String path){
        if(failed>=3)return;
        try{step(path);}catch(Throwable error){               // own budget: a fault here must not switch the titles off
            failed++;Stage.event("cover: failed: "+error);
        }
    }
    private static int failed;
    private static void step(String path)throws Exception{
        if(path==null&&pushed==null)return;                              // nothing to show and nothing shown: the use case stays untouched
        CoverArt cover=useCase();
        if(cover==null||!wrap(cover))return;                             // tried again at the next refresh
        boolean changed=source(cover);                                   // the radio may have written its own source type back meanwhile
        if(!changed&&(path==null?pushed==null:path.equals(pushed)))return;
        pushed=path;
        Method update=CoverArt.class.getDeclaredMethod("_updateCoverArt",new Class[]{Boolean.TYPE});
        update.setAccessible(true);
        updating=true;
        try{update.invoke(cover,new Object[]{Boolean.TRUE});}finally{updating=false;}
        note(path==null?"stock picture again":"picture handed to the radio's cover function");
    }
}
