package mst2.eu.cluster;

import de.vw.mib.bap.mqbab2.common.api.carplay.CarPlayService;

/* Wrapper of the stock BAP CarPlay service (see ClusterCarPlay). Everything goes straight to the stock service except the route guidance flag:
 * it reads "off" while the phone owns the cluster and, for a short time, in the early phase just before (ClusterRules.EarlyMask). */
final class CarPlayGate implements CarPlayService {
    final CarPlayService stock;
    final ClusterRules.EarlyMask mask=new ClusterRules.EarlyMask();
    volatile boolean phoneOwnsCluster,earlyReady;

    CarPlayGate(CarPlayService stock){this.stock=stock;}

    public boolean isCarPlayRouteGuidanceActive(){return evaluate(stock.isCarPlayRouteGuidanceActive(),true);}

    /** The value for a stock guidance flag; arm=false only looks (periodic re-check), true is the real read of a BAP function. */
    boolean evaluate(boolean stockActive,boolean arm){
        boolean early=false;
        if(stockActive&&earlyReady&&!phoneOwnsCluster){try{early=stock.isCarPlayActive();}catch(Throwable ignored){early=false;}}
        boolean value=ClusterRules.carPlayGuidance(mask,stockActive,phoneOwnsCluster,early,System.currentTimeMillis(),arm);
        if(arm&&stockActive&&!value)Stage.inc(Stage.CP_PROXY_SUPPRESSED);
        return value;
    }

    public void addCarPlayServiceListener(de.vw.mib.bap.mqbab2.common.api.carplay.CarPlayServiceListener p0, int[] p1){stock.addCarPlayServiceListener(p0, p1);}
    public void removeCarPlayServiceListener(de.vw.mib.bap.mqbab2.common.api.carplay.CarPlayServiceListener p0, int[] p1){stock.removeCarPlayServiceListener(p0, p1);}
    public boolean isCarPlayActive(){return stock.isCarPlayActive();}
    public de.vw.mib.bap.mqbab2.common.api.carplay.datatypes.CarPlayDeviceState getCarPlayDeviceState(){return stock.getCarPlayDeviceState();}
    public java.util.Iterator getCarPlayCalls(){return stock.getCarPlayCalls();}
    public void hangUpCall(de.vw.mib.bap.mqbab2.common.api.carplay.datatypes.iterator.elements.CarPlayCall p0){stock.hangUpCall(p0);}
    public void acceptCall(int p0){stock.acceptCall(p0);}
}
