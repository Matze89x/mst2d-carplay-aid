package de.vw.mib.asl.internal.media.clients.player;
import org.dsi.ifc.media.Capabilities;
public class CapabilityProperties {
    private static Capabilities mCapabilities; public static int updates;
    public static void updateCapabilities(Capabilities c){mCapabilities=c;updates++;}
    public static Capabilities now(){return mCapabilities;}
}
