package de.vw.mib.asl.internal.kombipictureserver.usecaces;

import de.vw.mib.asl.internal.kombipictureserver.common.api.bap.audiosd.BapAudioSdService;
import de.vw.mib.asl.internal.kombipictureserver.common.api.media.asl.MediaCoverArtService;
import de.vw.mib.asl.internal.kombipictureserver.common.category.Category;
import de.vw.mib.asl.internal.kombipictureserver.common.category.CategoryDelegate;
import org.dsi.ifc.global.ResourceLocator;

/* Stand-in for the stock use case: same private names, and the decisions the P0879D class makes (written after reading it, no stock code). */
public class CoverArt implements Category {
    private MediaCoverArtService _mediaCoverArtService;
    private BapAudioSdService _bapAudioSdService;
    private int _bapActiveSourceType;
    public static MediaCoverArtService stockMedia;
    public static BapAudioSdService stockAudio;
    public static String sent="";              // what the cluster program would get: handle/channel/source/status/file
    public static int count;

    private MediaCoverArtService getMediaCoverArtService(){if(_mediaCoverArtService==null)_mediaCoverArtService=stockMedia;return _mediaCoverArtService;}
    private BapAudioSdService getBapAudioSdService(){if(_bapAudioSdService==null)_bapAudioSdService=stockAudio;return _bapAudioSdService;}
    private void setBapActiveSourceType(int type){
        boolean first=_bapActiveSourceType==0;
        if(type==_bapActiveSourceType)return;
        _bapActiveSourceType=type;
        if(first)_updateCoverArt(false);
    }
    private static boolean supports(int type){return type>=6&&type<=8||type==10||type==11||type==15||type==16||type>=18&&type<=22;}
    private void send(long handle,int channel,int source,int status,ResourceLocator file){
        count++;sent=handle+"/"+channel+"/"+source+"/"+status+"/"+(file==null?"-":file.url);
    }
    private void current(ResourceLocator file){
        send(getBapAudioSdService().getCurrentStationHandle().getCurrentStationHandleCurrentStationHandle(),0,_bapActiveSourceType,file!=null?1:2,file);
    }
    private void _updateCoverArt(boolean force){
        if(!supports(_bapActiveSourceType)){send(-1,0,0,0,null);return;}
        if(getMediaCoverArtService().isCoverValid())current(getMediaCoverArtService().getCoverArt());
        else if(force)current(null);
    }
    /** The cluster asks. */
    public void dsiKombiPictureServerIndicationCoverArt(long handle,int channel,int source){
        if(handle==0&&channel==0&&source==255)_updateCoverArt(true);
        else if(channel==0&&source==_bapActiveSourceType&&handle==getBapAudioSdService().getCurrentStationHandle().getCurrentStationHandleCurrentStationHandle()
            &&getMediaCoverArtService().isCoverValid())current(getMediaCoverArtService().getCoverArt());
        else send(handle,channel,source,2,null);
    }
    /** The radio reports its own source again. */
    public void stockSource(int type){setBapActiveSourceType(type);}
    public void initialize(){}
    public void setDelegate(CategoryDelegate delegate){}
    public int getIdentifier(){return 1480001;}
}
