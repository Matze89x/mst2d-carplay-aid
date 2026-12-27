package mst2.eu.cluster;

import de.vw.mib.asl.internal.smartphoneintegration.common.DeviceASLExtended;
import de.vw.mib.asl.internal.smartphoneintegration.common.SmartPhoneIntegrationGlobalProperyAccessor;
import de.vw.mib.asl.internal.smartphoneintegration.target.HsmTarget;
import de.vw.mib.bap.mqbab2.common.api.carplay.CarPlayService;

import java.lang.reflect.Field;
import java.util.Iterator;

/* AID2 build: ends the CarPlay connection and starts it again, without touching the cable.
 *
 * Some values (size and rate of the cluster picture) are told to the phone only when it connects. The radio has its own way to change from one phone to another:
 * choosing a device in the list of phones disconnects the current one, waits 3 s and connects the chosen one. Here the same phone is chosen again. Every step
 * is the one of the radio; nothing is sent to the phone from here. Not during a phone call. When the phone is not connected WAIT_MS later, it is chosen once
 * more; after that only the cable helps. */
final class Reconnect {
    static final int CONNECTED=5,CARPLAY_METHOD=4,CARLIFE=32;
    private static final long WAIT_MS=25000;
    private static volatile boolean running;
    private Reconnect(){}

    static void request(){
        if(running)return;
        running=true;
        if(!Asl.enqueue(new Runnable(){public void run(){begin();}}))running=false;
    }

    /** true: a phone call runs over CarPlay (ASL thread). */
    static boolean calling(){
        try{
            Object service=new ServiceSwap(CarPlayService.class).current();
            if(!(service instanceof CarPlayService))return false;
            Iterator calls=((CarPlayService)service).getCarPlayCalls();
            return calls!=null&&calls.hasNext();
        }catch(Throwable unknown){return false;}
    }

    private static void choose(SmartPhoneIntegrationGlobalProperyAccessor radio,DeviceASLExtended phone)throws Exception{
        int index=radio.getListIndex(phone);
        if(index<0)throw new Exception("phone not in the list");
        Field[] fields=SmartPhoneIntegrationGlobalProperyAccessor.class.getDeclaredFields();
        HsmTarget target=null;
        for(int i=0;i<fields.length;i++)if(fields[i].getType()==HsmTarget.class){fields[i].setAccessible(true);target=(HsmTarget)fields[i].get(radio);}
        if(target==null||target.getASLHandler()==null)throw new Exception("the phone part of the radio is not there");
        target.getASLHandler().handleAslApiSelectDeviceList(index,CARPLAY_METHOD);
    }

    private static void begin(){
        boolean wait=false;
        try{
            SmartPhoneIntegrationGlobalProperyAccessor radio=SmartPhoneIntegrationGlobalProperyAccessor.getInstance();
            final DeviceASLExtended phone=radio.getCurrentConnectedDevice();
            if(phone==null||radio.getCurrentConnectionState()!=CONNECTED||ClusterCarPlay.connectedState()!=ClusterCarPlay.CONN_YES||phone.getSelectedConnectionMethod()==CARLIFE){
                Stage.event("reconnect: no CarPlay connection, nothing to do");return;
            }
            if(radio.isInternalHFPorOCUCallActive()||calling()){Stage.event("reconnect: not during a call, the new values count from the next connection");return;}
            Stage.event("reconnect: the phone is chosen again, the radio ends the connection and starts it anew");
            choose(radio,phone);
            Thread later=new Thread(new Runnable(){public void run(){
                try{Thread.sleep(WAIT_MS);}catch(InterruptedException ignored){}
                if(!Asl.enqueue(new Runnable(){public void run(){look(phone);}}))running=false;
            }},"mst2-eu-reconnect");
            later.setDaemon(true);later.start();
            wait=true;
        }catch(Throwable error){Stage.event("reconnect: failed: "+error);
        }finally{if(!wait)running=false;}
    }

    private static void look(DeviceASLExtended phone){
        try{
            SmartPhoneIntegrationGlobalProperyAccessor radio=SmartPhoneIntegrationGlobalProperyAccessor.getInstance();
            int state=radio.getCurrentConnectionState();
            if(state==CONNECTED){Stage.event("reconnect: connected again");return;}
            Stage.event("reconnect: not connected after 25 s, state "+state+", second try");
            if(radio.getListIndex(phone)>=0)choose(radio,phone);
        }catch(Throwable error){Stage.event("reconnect: second try failed: "+error);
        }finally{running=false;}
    }
}
