package de.vw.mib.asl.internal.media.sourcehandling.state;
public class DeviceCollector {
    public MediaCollector main;
    public static DeviceCollector get(de.vw.mib.asl.api.devicehandling.Device d){return d.slot;}
    public MediaCollector getMainPartition(){return main;}
}
