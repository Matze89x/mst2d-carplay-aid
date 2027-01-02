package de.vw.mib.desktop.internal;
import de.vw.mib.viewmanager.internal.ViewHandler;
import java.util.*;
/** Stand-in of the radio class: order of the layers, getCurrentViewName and getCurrentViewHandler as in HMI build H29.319.115. */
public class DesktopManagerImpl{
    private Map screenAreaDudes=new HashMap(); private ScreenAreaDude popupScreenAreaDude;
    private static final String[] ORDER={"ScreenAreaParticleBackground","ScreenAreaMenu","ScreenAreaStatus","ScreenAreaCar","ScreenAreaClimate","ScreenAreaClimateSetup",
        "ScreenAreaStage","ScreenAreaDisplayOffClock","ScreenAreaSpeech","ScreenAreaPopup","ScreenAreaParking","ScreenAreaCleanUp"};
    public boolean isSkinChanging(){return false;}
    public DesktopManagerImpl(){popupScreenAreaDude=getScreenAreaDude("ScreenAreaPopup");}
    public ScreenAreaDude getScreenAreaDude(String n){ScreenAreaDude d=(ScreenAreaDude)screenAreaDudes.get(n);if(d==null)screenAreaDudes.put(n,d=new ScreenAreaDude());return d;}
    public String getCurrentViewName(){for(int i=ORDER.length-1;i>=0;i--){ScreenAreaDude d=(ScreenAreaDude)screenAreaDudes.get(ORDER[i]);
        if(d!=null&&d!=popupScreenAreaDude&&d.getCurrentViewName()!=null)return d.getCurrentViewName();}return null;}
    public ViewHandler getCurrentViewHandler(){for(int i=ORDER.length-1;i>=0;i--){ScreenAreaDude d=(ScreenAreaDude)screenAreaDudes.get(ORDER[i]);
        if(d!=null&&d!=popupScreenAreaDude&&d.getCurrentViewHandler()!=null)return d.getCurrentViewHandler().getViewHandler();}return null;}
}
