package de.vw.mib.asl.internal.media.sourcehandling.clients;
import de.vw.mib.asl.internal.media.sourcehandling.state.*;
public class MediaDevices {
    public MediaCollector[] byId=new MediaCollector[20];
    public MediaCollector mediaCollectorFromObjectId(int id){MediaCollector m=byId[id&65535];if(m==null)throw new NullPointerException();return m;}
}
