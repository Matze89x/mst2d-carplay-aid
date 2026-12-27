package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.framework.ASLFrameworkAPI;
import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.internal.kombipictureserver.common.api.adaptation.asl.AdaptationService;
import de.vw.mib.asl.internal.kombipictureserver.common.api.bap.audiosd.BapAudioSdActiveSource;
import de.vw.mib.asl.internal.kombipictureserver.common.api.bap.audiosd.BapAudioSdCurrentStationHandle;
import de.vw.mib.asl.internal.kombipictureserver.common.api.bap.audiosd.BapAudioSdService;
import de.vw.mib.asl.internal.kombipictureserver.common.api.media.asl.MediaCoverArtService;
import de.vw.mib.asl.internal.kombipictureserver.common.category.CategoryManagerDelegate;
import de.vw.mib.asl.internal.kombipictureserver.common.states.HsmContextDelegate;
import de.vw.mib.asl.internal.kombipictureserver.usecaces.CoverArt;
import org.dsi.ifc.global.ResourceLocator;

import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Method;
import java.lang.reflect.Proxy;

/* CoverBridge against the real interfaces of the radio (MIBHMI.jar) and a stand-in for the stock use case.
 * Argument: the numbers the picture server is registered under in this run (from the radio's own start list, see test-cover.sh). */
public final class CoverCheck {
    static int registered,checks;
    static boolean cover=true;
    static void check(boolean ok,String what){checks++;if(!ok){System.out.println("FAILED: "+what+"\nsent="+CoverArt.sent+"\n"+Stage.log);System.exit(1);}}
    static Object any(final Object back,Class[] types){
        return Proxy.newProxyInstance(CoverCheck.class.getClassLoader(),types,new InvocationHandler(){
            public Object invoke(Object self,Method method,Object[] in)throws Throwable{
                String name=method.getName();
                if(name.equals("getTarget")&&in!=null)return ((Integer)in[0]).intValue()==registered?back:null;
                if(name.equals("getCategory"))return ((Integer)in[in.length-1]).intValue()==1480001?use:null;
                if(name.equals("isMostCapabilityCoverArtSet"))return cover?Boolean.TRUE:Boolean.FALSE;
                if(name.startsWith("isMost"))return Boolean.FALSE;
                if(name.equals("getService"))return any(null,new Class[]{AdaptationService.class});
                if(name.equals("hashCode"))return new Integer(1);
                Class type=method.getReturnType();
                return type.isInterface()?any(back,new Class[]{type}):null;
            }
        });
    }
    /** public method of the stock controller that no interface of the radio carries */
    public interface Categories {de.vw.mib.asl.internal.kombipictureserver.common.category.Category getCategory(int id);}
    static CoverArt use;
    static int source=37,handle=0;
    static ResourceLocator own;

    public static void main(String[] in){
        registered=Integer.parseInt(in[0]);cover=in.length<2;
        use=new CoverArt();
        CoverArt.stockMedia=new MediaCoverArtService(){
            public ResourceLocator getCoverArt(){return own;}
            public boolean isCoverValid(){return own!=null;}
        };
        CoverArt.stockAudio=new BapAudioSdService(){
            public BapAudioSdActiveSource getActiveSource(){return new BapAudioSdActiveSource(){
                public int getActiveSourceSourceType(){return source;}
                public int getActiveSourceSourceListReference(){return 0;}};}
            public BapAudioSdCurrentStationHandle getCurrentStationHandle(){return new BapAudioSdCurrentStationHandle(){
                public int getCurrentStationHandleCurrentStationHandle(){return handle;}
                public int getCurrentStationHandlePresetListReference(){return 0;}
                public int getCurrentStationHandlePresetListAbsPos(){return 0;}};}
        };
        Object server=any(null,new Class[]{de.vw.mib.genericevents.Target.class,HsmContextDelegate.class,CategoryManagerDelegate.class,Categories.class});
        ASLFrameworkFactory.api=(ASLFrameworkAPI)any(server,new Class[]{ASLFrameworkAPI.class});

        CoverBridge.update(null);
        check(Stage.log.length()==0&&CoverArt.count==0,"nothing to show: the radio stays untouched");
        TrackText.file="/tmp/CarPlay_AlbumArt_131.jpeg";CoverBridge.update(TrackText.file);
        check(CoverArt.sent.equals("1/0/19/1//tmp/CarPlay_AlbumArt_131.jpeg"),"first cover reaches the cluster program");
        check(Stage.log.indexOf("cover "+(cover?"on":"off")+", station logo off, caller off")>=0,"coding written down");
        check(Stage.log.indexOf("cluster asked")<0,"our own update is not taken for a question of the cluster");
        int before=CoverArt.count;CoverBridge.update(TrackText.file);check(CoverArt.count==before,"same cover is not sent again");
        use.stockSource(37);
        CoverBridge.update(TrackText.file);check(CoverArt.sent.startsWith("1/0/19/1/")&&CoverArt.count>before,"the radio wrote its own source back: repaired");
        check(Stage.log.indexOf("cluster asked")<0,"a refresh by the radio is not a question of the cluster");
        CoverArt.sent="";use.dsiKombiPictureServerIndicationCoverArt(1,0,19);
        check(CoverArt.sent.equals("1/0/19/1//tmp/CarPlay_AlbumArt_131.jpeg"),"the cluster asks and gets the cover");
        check(Stage.log.indexOf("the cluster asked for the picture")>0,"question of the cluster written down");
        TrackText.file="/tmp/CarPlay_AlbumArt_132.jpeg";CoverBridge.update(TrackText.file);
        check(CoverArt.sent.endsWith("_132.jpeg"),"next track");
        TrackText.file=null;source=6;handle=77;own=new ResourceLocator("/usb/a.jpg");CoverBridge.update(null);
        check(CoverArt.sent.equals("77/0/6/1//usb/a.jpg"),"back to the radio's own cover");
        use.dsiKombiPictureServerIndicationCoverArt(77,0,6);check(CoverArt.sent.equals("77/0/6/1//usb/a.jpg"),"the radio's own answer is unchanged");
        check(Stage.log.indexOf("failed")<0&&Stage.log.indexOf("not there")<0&&Stage.log.indexOf("not readable")<0,"no error in the log");
        System.out.println("CoverCheck: "+checks+" checks ok, picture server "+registered+", coding cover "+(cover?"on":"off"));
    }
}
