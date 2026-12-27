package de.vw.mib.asl.internal.carplay.common;
public class CarPlayGlobalProperies {
    private boolean isCanvasVisible,edge; private int screen; public int sound,music;
    public int getCurrentMainAudioSource(){return sound;} public int getCurrentSoundStatus(int connection){return connection==162?music:0;}
    public boolean isCanvasVisible(){return isCanvasVisible;} public void setCanvasVisible(boolean v){isCanvasVisible=v;}
    public int getCurrentScreenSource(){return screen;} public void setCurrentScreenSource(int s){screen=s;}
    public boolean isDoEdgeDelayExecution(){return edge;} public void setDoEdgeDelayExecution(boolean e){edge=e;}
    private CarPlayHMIRequestParameterConfiguration config=new CarPlayHMIRequestParameterConfiguration(); public CarPlayHMIRequestParameterConfiguration getParamconfig(){return config;}
}
