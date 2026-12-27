package de.vw.mib.asl.internal.carplay.target;
import de.vw.mib.asl.internal.carplay.common.*;import de.vw.mib.asl.internal.carplay.audio.*;import org.dsi.ifc.carplay.*;
public class HsmTarget {
    private DSIHandler dsihandler; private CarPlayAudiohandling audiohandling=new CarPlayAudiohandling(); private CarPlayGlobalProperies properties=new CarPlayGlobalProperies(); private CarPlayModeHandling modehandling=new CarPlayModeHandling(properties);
    public HsmTarget(){dsihandler=new DSIHandler(this,properties,modehandling,audiohandling);}
    public DSIHandler handler(){return dsihandler;} public CarPlayGlobalProperies state(){return properties;} public CarPlayModeHandling modes(){return modehandling;}
    public DSICarplay phone; public DSICarplay getDSICarPlay(){return phone;}
    public void dsiCarplayUpdateMode(Resource[] r,AppState[] s,int valid){dsihandler.handledsiCarPlayupdateMode(r,s);}
}
