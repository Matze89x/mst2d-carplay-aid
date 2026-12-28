package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.dsiproxy.DSIProxyFactory;
import de.vw.mib.asl.framework.internal.framework.dsi.DSIInterceptor;

import mst2.eu.menu.MenuSettings;

import java.io.File;
import java.io.FileInputStream;

import org.dsi.ifc.keypanel.DSIKeyPanelListener;

/* AID2 build: the OK key of the steering wheel changes what the phone draws in the cluster: the map with its instruction cards, or the map alone.
 *
 * In the car (2026-12-27) this cluster tells the radio nothing about its view, and its VIEW key never reaches the radio. The OK key does, as key 40 of keyboard 4, with
 * its times (DSIKeyPanelListener.updateKey2). A short press belongs to the cluster and the radio; held or pressed twice it changes the view. Nothing is swallowed.
 * The key changes the same setting as the row "Map view" of the menu, so there is one state only, and it is kept.
 *
 * Choice of the owner, first character of SWITCH: h (or no file) = held, d = pressed twice, x = the key does nothing here. Only while the phone is connected.
 * All keys are written to LOG (first values and changes only). The touch screen is left out. */
final class ViewKey {
    static final String SWITCH="/dev/shmem/mst2-eu-feat-viewkey",LOG="/dev/shmem/mst2-eu-keys.log";
    static final String OK_HELD="4/40/l",OK_TWICE="4/40/d";
    static final int TOUCH=83,WHEEL=4,PANEL=13,APP=114,ERROR_LIMIT=5,NOTES=40;
    private static final long START=System.currentTimeMillis();

    private static final ViewLog log=new ViewLog();
    private static final Tap TAP=new Tap();
    private static final KeyGesture gesture=new KeyGesture();
    private static boolean registered;
    private static int keyMethod,tries,errors,presses;
    private static volatile char mode='x';                    // until the first look at the file
    private ViewKey(){}

    private static final class Tap extends DSIInterceptor {
        int id(String name,Class[] params){return getDSIListenerMethodId(DSIKeyPanelListener.class,name,params);}
        public boolean before(String service,int instance,int method,Object[] args){
            try{
                if(method==keyMethod&&args!=null&&args.length==5)
                    key(((Integer)args[0]).intValue(),((Integer)args[1]).intValue(),((Integer)args[2]).intValue(),System.currentTimeMillis());
            }catch(Throwable error){failed("key",error);}
            return true;                                       // the radio gets every key
        }
    }

    private static void failed(String where,Throwable error){
        errors++;
        if(errors<=ERROR_LIMIT)Stage.event("view key: "+where+" failed: "+error);
    }

    /** One key message, on the thread of the radio that delivers it. Quick, never waits. */
    static void key(int keyboard,int key,int state,long now){
        if(keyboard!=WHEEL&&state!=0)ScreenDoor.input(now);
        if(key==TOUCH)return;
        if(keyboard==PANEL&&key==APP&&state==1)ScreenDoor.appKey(now);
        log.note(now-START,"key "+keyboard+"/"+key,Integer.toString(state));
        if(errors>=ERROR_LIMIT)return;
        String done=gesture.key(keyboard,key,state,now);
        if(!wanted(mode,done)||ClusterCarPlay.connectedState()!=ClusterCarPlay.CONN_YES)return;
        Thread work=new Thread(new Runnable(){public void run(){flip();}},"mst2-eu-viewkey");
        work.setDaemon(true);work.start();
    }

    /** true: the keys of the radio arrive here. */
    static boolean listening(){return registered&&errors<ERROR_LIMIT;}

    static boolean wanted(char mode,String done){return mode=='h'&&OK_HELD.equals(done)||mode=='d'&&OK_TWICE.equals(done);}

    private static synchronized void flip(){
        try{
            boolean cards=MenuSettings.flipView();
            if(presses++<NOTES)Stage.event("view key: "+(cards?"map with instructions":"map only"));
        }catch(Throwable error){failed("view",error);}
    }

    private static char choice(){
        FileInputStream in=null;
        try{
            File file=new File(SWITCH);
            if(!file.isFile())return 'h';
            in=new FileInputStream(file);
            int c=in.read();
            return c=='d'||c=='x'?(char)c:'h';
        }catch(Throwable ignored){return 'h';
        }finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    /** Every 2 s from the switchboard. */
    static void poll(boolean killed){state(killed?'x':choice(),killed);}

    static void state(char wanted,boolean killed){
        try{
            mode=wanted;
            String text=log.take();
            if(text!=null&&Debug.on())KombiStreamRecovery.writeAtomic(LOG,text);
            if(!killed&&!registered&&tries<30){tries++;Asl.enqueue(new Runnable(){public void run(){register();}});}
        }catch(Throwable error){failed("poll",error);}
    }

    private static void register(){
        if(registered||errors>=ERROR_LIMIT)return;
        try{
            Class n=Integer.TYPE;
            keyMethod=TAP.id("updateKey2",new Class[]{n,n,n,n,n});
            if(keyMethod<0)throw new Exception("updateKey2 not found");
            DSIProxyFactory.getDSIProxyAPI().getDSIProxy().addListenerInterceptor(DSIKeyPanelListener.class,TAP);
            registered=true;
            Stage.event("view key: listening to the keys");
        }catch(Throwable error){failed("register",error);}
    }

    static void stop(){
        mode='x';
        Asl.enqueue(new Runnable(){public void run(){
            if(!registered)return;
            registered=false;tries=0;
            try{DSIProxyFactory.getDSIProxyAPI().getDSIProxy().removeListenerInterceptor(DSIKeyPanelListener.class,TAP);}catch(Throwable ignored){}
        }});
    }
}
