package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.dsiproxy.DSIProxyFactory;
import de.vw.mib.asl.internal.system.DsiCarKombiListenerAdapter;

import java.io.FileOutputStream;

import org.dsi.ifc.carkombi.DCDisplayViewConfiguration;
import org.dsi.ifc.carkombi.DSICarKombi;

/* 0.5.1.11, a record only, and only with the debug file: which view the instrument cluster shows (big dials with a narrow map, or small dials with a wide map).
 *
 * The radio's own cluster service has a value for it (DSICarKombi, attribute 100, DCDisplayViewConfiguration.activeDisplayView; the factory names are
 * 0 unknown, 1 normal, 2 large, 3 to 12 "display view 1 to 10"). The factory software of this radio does not ask for it, so nobody knows yet whether a
 * car delivers it and which number belongs to which view. Here the value is asked for once and every change is written to LOG. Nothing is set in the car.
 * 0.5.1.12: the number is also handed to the CarPlay part in a RAM file; with it the phone is asked to use the wider view area while the cluster shows its
 * wide view (dcc_viewarea.h).
 * 0.5.2.16: on every radio, no marker file (owner: the two views of the cluster are to be followed). The record LOG is still written with the debug file only.
 * A cluster that does not deliver the value changes nothing: the CarPlay part then tells the phone one area, as before. */
final class ClusterView extends DsiCarKombiListenerAdapter {
    static final String LOG="/dev/shmem/mst2-eu-clusterview.log";
    static String car="/dev/shmem/mst2-eu-clusterview.car";   // 0.5.1.12: the view for the CarPlay part (dcc_viewarea.h, DCC_VIEWAREA_CAR_FILE)
    private static String told="";
    static final int ATTR=100,TRIES=5;
    private static final long START=System.currentTimeMillis();
    private static final ViewLog log=new ViewLog();
    private static final ClusterView LISTENER=new ClusterView();
    private static DSICarKombi service;
    private static boolean subscribed,asked;
    private static int tries,errors;
    private ClusterView(){}

    /** From the radio, on its own thread. Quick, never waits. */
    public void updateDCDisplayViewConfiguration(DCDisplayViewConfiguration view,int validity){
        try{
            int number=view==null?-1:view.activeDisplayView;
            log.note(System.currentTimeMillis()-START,"view",ViewLog.view(number,validity));
            tell(ViewLog.carFile(number));
        }catch(Throwable ignored){}
    }

    /** 0.5.1.12: the view for the CarPlay part, written on a change only. A write that fails is tried again at the next message. */
    private static synchronized void tell(String content){
        if(content.equals(told))return;
        try{
            FileOutputStream out=new FileOutputStream(car);
            try{out.write((content+"\n").getBytes("ISO-8859-1"));}finally{out.close();}
            told=content;
        }catch(Throwable problem){}
    }

    private static void failed(String where,Throwable error){
        if(errors++<3)Stage.event("cluster view: "+where+" failed: "+error);
    }

    /** Every 2 s from the switchboard. 0.5.2.16: on every radio; it asks the cluster service once (at most TRIES times) and then only listens. */
    static synchronized void poll(){
        try{
            String text=log.take();
            if(text!=null&&Debug.on())KombiStreamRecovery.writeAtomic(LOG,text);   // 0.5.2.16: the record only with the debug file
            if(subscribed||asked||tries>=TRIES)return;
            tries++;asked=true;
            if(!Asl.enqueue(new Runnable(){public void run(){subscribe();}}))asked=false;
        }catch(Throwable error){failed("poll",error);}
    }

    private static void subscribe(){
        try{
            DSICarKombi found=(DSICarKombi)DSIProxyFactory.getDSIProxyAPI().getDSIProxy().getService(null,DSICarKombi.class);
            if(found==null)throw new Exception("no cluster service");
            found.setNotification(ATTR,LISTENER);
            synchronized(ClusterView.class){service=found;subscribed=true;}
            log.note(System.currentTimeMillis()-START,"asked","attribute "+ATTR);
            Stage.event("cluster view: asked the cluster service for its view");
        }catch(Throwable error){failed("subscribe",error);
        }finally{synchronized(ClusterView.class){asked=false;}}
    }

    static synchronized void stop(){
        final DSICarKombi known=service;
        if(!subscribed||known==null)return;
        subscribed=false;service=null;tries=0;
        tell("0");                                             // nobody listens any more: the CarPlay part changes nothing from here on
        Asl.enqueue(new Runnable(){public void run(){try{known.clearNotification(ATTR,LISTENER);}catch(Throwable ignored){}}});
    }
}
