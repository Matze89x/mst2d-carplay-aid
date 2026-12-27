package de.vw.mib.asl.internal.media.sourcehandling.state;
public class MediaCollector {
    public static final MediaCollector EMPTY=new MediaCollector(null,0);
    private final de.vw.mib.asl.api.devicehandling.Medium medium; private final int id;
    public MediaCollector(de.vw.mib.asl.api.devicehandling.Medium m,int id){medium=m;this.id=id;}
    public de.vw.mib.asl.api.devicehandling.Medium getMedium(){return medium;}
    public int getAslDeviceID(){return id;}
}
