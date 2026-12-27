package de.vw.mib.asl.internal.media.sourcehandling.controller;
import de.vw.mib.asl.internal.media.sourcehandling.state.*;
public class SourceIconController {
    private static SourceIconController instance=new SourceIconController();
    public static SourceIconController getInstance(){return instance;}
    private de.vw.mib.asl.internal.media.sourcehandling.clients.MediaDevices mediaDevices=new de.vw.mib.asl.internal.media.sourcehandling.clients.MediaDevices();
    private int previousAudioSource;
    public de.vw.mib.asl.internal.media.sourcehandling.clients.MediaDevices devices(){return mediaDevices;}
    public int marked(){return previousAudioSource;}
    public void setCurrentAudioSource(int id){previousAudioSource=id;}
    public void setCurrentAudioSource(MediaCollector m){previousAudioSource=m.getAslDeviceID();}
}
