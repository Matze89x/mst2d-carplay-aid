package de.vw.mib.asl.internal.carplay.api.impl;
import de.vw.mib.asl.api.carplay.*;
public class ASLCarplayServicesImpl implements ASLCarplayServices {
    private de.vw.mib.asl.internal.carplay.target.HsmTarget target; public void setTarget(de.vw.mib.asl.internal.carplay.target.HsmTarget t){target=t;}
    public void registerListener(ASLCarplayServicesListener l){} public void unregisterListener(ASLCarplayServicesListener l){} public boolean isReady(){return true;} public boolean isCarPlayActive(){return true;}
    public boolean isCarPlayRouteGuidanceActive(){return false;} public ASLCarplayServicesCallState[] getCarPlayCallStates(){return null;} public ASLCarplayServicesTelephonyState getCarPlayTelephonyState(){return null;}
    public void sendCompleteUpdate(){} public void requestAcceptCall(){} public void requestEndCall(){}
}
