package de.vw.mib.asl.api.devicehandling;
import org.dsi.ifc.media.MediaInfo;
public class MediumState {
    public boolean playable;                                     // a stick is in
    private MediaInfo info=new MediaInfo(5,6,10,"u","n","m",0,null);
    public MediaInfo getInfo(){return info;}
    public void setInfo(MediaInfo i){info=i;}
    public boolean isPlayable(){return playable||info.getMediaType()==7&&(info.getFlags()&1082369)==0;}
    public boolean isUserAvailable(){return playable||info.getMediaType()!=10;}
}
