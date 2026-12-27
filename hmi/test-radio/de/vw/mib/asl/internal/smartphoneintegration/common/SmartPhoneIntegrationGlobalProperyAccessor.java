package de.vw.mib.asl.internal.smartphoneintegration.common;
import de.vw.mib.asl.internal.smartphoneintegration.target.HsmTarget;
public class SmartPhoneIntegrationGlobalProperyAccessor {
    private static SmartPhoneIntegrationGlobalProperyAccessor me=new SmartPhoneIntegrationGlobalProperyAccessor();
    public static SmartPhoneIntegrationGlobalProperyAccessor getInstance(){return me;}
    private HsmTarget target=new HsmTarget();
    public DeviceASLExtended phone=new DeviceASLExtended(); public int state=5,index=1; public boolean call;
    public DeviceASLExtended getCurrentConnectedDevice(){return state==5?phone:null;}
    public int getCurrentConnectionState(){return state;}
    public int getListIndex(DeviceASLExtended d){return index;}
    public boolean isInternalHFPorOCUCallActive(){return call;}
}
