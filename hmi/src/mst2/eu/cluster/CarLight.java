package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.dsiproxy.DSIProxyFactory;
import de.vw.mib.asl.internal.impl.system.VehicleStatesListenerAdapter;

import org.dsi.ifc.generalvehiclestates.DSIGeneralVehicleStates;

/* 0.5.3.15: the low beam counts for the map colours (CarNight.lowBeam), on every radio; the record of it is written with the debug file only.
 * 0.5.3.11, at first a record only: the low beam of the car as the radio knows it (DSIGeneralVehicleStates, attribute 5 DIMMEDHEADLIGHT).
 *
 * Why: the map colours follow the radio's day/night service (attribute 16, the same value the factory map in the cluster uses). A tester reported a light map
 * at night. The factory software of this radio does not ask for the low beam, so nobody knows yet whether a car delivers it. Here it is asked for once and every
 * change is written down next to the day/night value (CarNight.light). Nothing is set in the car and nothing about the map colours changes. */
final class CarLight extends VehicleStatesListenerAdapter {
    static final int ATTR=DSIGeneralVehicleStates.ATTR_DIMMEDHEADLIGHT,TRIES=5;
    private static final CarLight LISTENER=new CarLight();
    private static DSIGeneralVehicleStates service;
    private static boolean subscribed,asked;
    private static int tries,errors;
    private CarLight(){}

    /** From the radio, on its own thread. Quick, never waits. */
    public void updateDimmedHeadlight(boolean on,int validity){
        try{CarNight.lowBeam(on?1:0);if(Debug.on())CarNight.light(on,validity);}catch(Throwable ignored){}
    }

    private static void failed(String where,Throwable error){
        if(errors++<3)Stage.event("car light: "+where+" failed: "+error);
    }

    /** Every 2 s from the switchboard. Asks once (at most TRIES times) and then only listens. */
    static synchronized void poll(){
        try{
            if(subscribed||asked||tries>=TRIES)return;
            tries++;asked=true;
            if(!Asl.enqueue(new Runnable(){public void run(){subscribe();}}))asked=false;
        }catch(Throwable error){failed("poll",error);}
    }

    private static void subscribe(){
        try{
            DSIGeneralVehicleStates found=(DSIGeneralVehicleStates)DSIProxyFactory.getDSIProxyAPI().getDSIProxy().getService(null,DSIGeneralVehicleStates.class);
            if(found==null)throw new Exception("no vehicle states service");
            found.setNotification(ATTR,LISTENER);
            synchronized(CarLight.class){service=found;subscribed=true;}
            Stage.event("car light: asked the radio for the low beam (record only)");
        }catch(Throwable error){failed("subscribe",error);
        }finally{synchronized(CarLight.class){asked=false;}}
    }

    static synchronized void stop(){
        final DSIGeneralVehicleStates known=service;
        if(!subscribed||known==null)return;
        subscribed=false;service=null;tries=0;
        CarNight.lowBeam(-1);                                  // nobody listens any more: the day/night service alone counts again
        Asl.enqueue(new Runnable(){public void run(){try{known.clearNotification(ATTR,LISTENER);}catch(Throwable ignored){}}});
    }
}
