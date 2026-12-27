package de.vw.mib.asl.framework.internal.framework;
public class ServiceManager {
    public static de.vw.mib.genericevents.GenericEvents eventMain;
    public static de.vw.mib.genericevents.EventFactory mGenericEventFactory;
    public static Events eventDispatcher=new Events();
    public static class Events { public String log=""; public void createAndSubmitHMIEvent(int id){log+=id+" ";} }
}
