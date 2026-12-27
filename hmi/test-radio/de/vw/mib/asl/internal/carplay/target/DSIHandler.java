package de.vw.mib.asl.internal.carplay.target;
import de.vw.mib.asl.internal.carplay.common.*;import de.vw.mib.asl.internal.carplay.audio.*;import org.dsi.ifc.carplay.*;
public class DSIHandler {
    private HsmTarget target; private CarPlayGlobalProperies properties; private CarPlayModeHandling modehandling; public static int sound=-1;
    public DSIHandler(HsmTarget t,CarPlayGlobalProperies p,CarPlayModeHandling m,CarPlayAudiohandling a){target=t;properties=p;modehandling=m;}
    public void handledsiCarPlayupdateMode(Resource[] r,AppState[] s){modehandling.handleModeChanges(r,s);}
    public void handledsiCarPlayUpdateMainAudioType(int type){sound=type;}
}
