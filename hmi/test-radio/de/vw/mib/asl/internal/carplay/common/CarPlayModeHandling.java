package de.vw.mib.asl.internal.carplay.common;
import org.dsi.ifc.carplay.*;
/* The part of the stock code that matters: the phone's screen while another one is shown = the radio opens the CarPlay screen (switches). */
public class CarPlayModeHandling {
    private final CarPlayGlobalProperies p; public int switches,takes,handled; public boolean timer;
    public CarPlayModeHandling(CarPlayGlobalProperies p){this.p=p;}
    private static int owner(Resource[] r,int id){for(int i=0;i<r.length;i++)if(r[i]!=null&&r[i].resourceID==id)return r[i].owner;return 0;}
    public int getMainScreenType(Resource[] r){return owner(r,2);} public int getMainAudioSource(Resource[] r){return owner(r,1);}
    public int getSpeechType(AppState[] s){return s.length>0?s[0].speechMode:1;}
    public void handleModeChanges(Resource[] r,AppState[] s){
        handled++;int now=getMainScreenType(r);p.sound=getMainAudioSource(r);
        if(now==p.getCurrentScreenSource())return;
        if(now==2&&p.getCurrentScreenSource()!=0){if(timer)p.setDoEdgeDelayExecution(true);else if(!p.isCanvasVisible())switches++;}
        p.setCurrentScreenSource(now);
    }
    public void takeScreen(String why){takes++;}
}
