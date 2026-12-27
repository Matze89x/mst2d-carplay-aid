package de.vw.mib.asl.internal.system.processor.manager;
import de.vw.mib.asl.systemcommon.persistence.SystemCommon;
import de.vw.mib.genericevents.*;
public class AudibleContentManager implements Target {
    private SystemCommon systemCommon; public int heard; public int last=-1;
    public AudibleContentManager(SystemCommon c){systemCommon=c;}
    public GenericEvents getMainObject(){return null;} public int getTargetId(){return 41;} public void setTargetId(int i){}
    public void gotEvent(EventGeneric e)throws Exception{heard++;last=e.getInt(0);}
}
