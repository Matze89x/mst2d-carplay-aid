package de.vw.mib.asl.internal.carplay.common;
import org.dsi.ifc.carplay.*;
public class CarPlayHMIRequestParameterConfiguration {
    public static int asked; public ResourceRequest[] getRessourceRequest(int i){asked=i;return new ResourceRequest[0];} public AppStateRequest[] getAppStateRequest(int i){return new AppStateRequest[0];}
}
