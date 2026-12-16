package mst2.eu.cluster;

import org.osgi.framework.BundleActivator;
import org.osgi.framework.BundleContext;

public final class Activator implements BundleActivator {
    private StateReader reader;
    public void start(BundleContext context) {
        try {
            Stage.set(Stage.STARTED,1);Stage.event("HMI bundle started");Stage.write();
            reader=new StateReader();
            Thread thread=new Thread(reader,"mst2-eu-rgi-hmi");
            thread.setDaemon(true);thread.start();
            ClusterGates.start();
            System.out.println("[mst2-eu-rgi] HMI bridge started");
        } catch(Throwable error){System.out.println("[mst2-eu-rgi] HMI start failed: "+error);}
    }
    /** Stops in the reverse order of the start: the reader first, then the cluster parts (each puts back what it changed: the stock services, the cluster map renderer, a half done display cycle), the map switch, the published guidance. */
    public void stop(BundleContext context){
        if(reader!=null){reader.stop();reader=null;}
        try{ClusterGates.stop();}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
        try{KombiMapOwner.update(false,false);}catch(Throwable ignored){}
        try{MapSwitchOwner.shutdown();}catch(Throwable ignored){}
        try{Publisher.clear();}catch(Throwable ignored){}
    }
}
