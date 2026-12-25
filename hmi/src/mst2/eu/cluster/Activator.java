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
            try{TrackText.start();}catch(Throwable error){System.out.println("[mst2-eu-rgi] now playing not started: "+error);}
            // the menu (own folder, own licence): saved settings back into the RAM option files, then the entry in the stock menu
            try{int n=mst2.eu.menu.MenuSettings.restore();if(n>0)Stage.event("menu: "+n+" saved settings put back");}catch(Throwable error){Stage.event("menu: restore failed: "+error);}
            Thread menu=new Thread(new Runnable(){public void run(){
                // the timer service of the radio may not be there yet: try every 2 s, at most 2 minutes
                for(int i=0;i<60;i++){
                    try{if(mst2.eu.menu.MenuBootstrap.start()){Stage.event("menu: started");return;}}catch(Throwable error){Stage.event("menu: not started: "+error);return;}
                    try{Thread.sleep(2000);}catch(InterruptedException ignored){return;}
                }
                Stage.event("menu: gave up, no timer service");
            }},"mst2-eu-menu-start");
            menu.setDaemon(true);menu.start();
            System.out.println("[mst2-eu-rgi] HMI bridge started");
        } catch(Throwable error){System.out.println("[mst2-eu-rgi] HMI start failed: "+error);}
    }
    /** Stops in the reverse order of the start: the reader first, then the cluster parts (each puts back what it changed: the stock services, the cluster map renderer, a half done display cycle), the map switch, the published guidance. */
    public void stop(BundleContext context){
        if(reader!=null){reader.stop();reader=null;}
        try{mst2.eu.menu.MenuBootstrap.shutdown();}catch(Throwable ignored){}
        try{TrackText.stop();}catch(Throwable ignored){}
        try{ClusterGates.stop();}catch(Throwable error){Stage.inc(Stage.GATES_ERRORS);}
        try{KombiMapOwner.update(false,false);}catch(Throwable ignored){}
        try{MapSwitchOwner.shutdown();}catch(Throwable ignored){}
        try{Publisher.clear();}catch(Throwable ignored){}
    }
}
