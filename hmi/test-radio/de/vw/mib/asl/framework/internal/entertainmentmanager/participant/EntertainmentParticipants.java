package de.vw.mib.asl.framework.internal.entertainmentmanager.participant;
import de.vw.mib.asl.framework.api.entertainmentmanager.participant.*;
public class EntertainmentParticipants implements EntertainmentManagerParticipantService {
    private final de.vw.mib.collections.ints.IntObjectOptHashMap participants=new de.vw.mib.collections.ints.IntObjectOptHashMap();
    public void registerParticipant(int id,EntertainmentManagerParticipant p){participants.put(id,p);}
    public void unregisterParticipant(int id){participants.put(id,null);}
    public boolean isRegistered(int id){return participants.get(id)!=null;}
    public void requestContext(int id){}
    public EntertainmentManagerParticipant at(int id){return (EntertainmentManagerParticipant)participants.get(id);}
}
