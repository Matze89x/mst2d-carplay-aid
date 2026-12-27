package de.vw.mib.asl.api.devicehandling;
public class Device {
    public de.vw.mib.asl.internal.media.sourcehandling.state.DeviceCollector slot=new de.vw.mib.asl.internal.media.sourcehandling.state.DeviceCollector();
    private final org.dsi.ifc.media.DeviceInfo info;
    public Device(org.dsi.ifc.media.DeviceInfo i){info=i;}
    public org.dsi.ifc.media.DeviceInfo getCurrentInfo(){return info;}
}
