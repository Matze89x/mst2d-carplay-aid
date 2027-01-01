package mst2.eu.cluster;

import de.vw.mib.asl.api.devicehandling.*;
import de.vw.mib.asl.framework.api.entertainmentmanager.core.*;
import de.vw.mib.asl.framework.api.entertainmentmanager.participant.*;
import de.vw.mib.asl.framework.internal.entertainmentmanager.participant.EntertainmentParticipants;
import de.vw.mib.asl.framework.internal.framework.ServiceManager;
import de.vw.mib.asl.framework.internal.framework.dsi.DSIInterceptor;
import de.vw.mib.asl.internal.media.playback.CurrentAudioSourceState;
import de.vw.mib.asl.internal.media.sourcehandling.controller.SourceIconController;
import de.vw.mib.asl.internal.media.sourcehandling.state.*;
import de.vw.mib.asl.internal.smartphoneintegration.common.*;
import de.vw.mib.asl.internal.smartphoneintegration.target.ASLHandler;
import de.vw.mib.genericevents.*;
import java.lang.reflect.*;

/* MediaKey, ScreenGate, ViewKey, Reconnect, ContentGate and ScreenDoor against the interfaces of the radio (MIBHMI.jar) and stand-ins for its classes. */
public final class RadioCheck {
    static int checks,asked;static String written="",calls="",keys="";
    static DSIInterceptor panel;static Target target;
    static void check(boolean ok,String what){checks++;if(!ok){System.out.println("FAILED: "+what+"\n"+Stage.log+calls);System.exit(1);}}
    /* One object for all interfaces of the radio: notes the calls, returns itself where an interface is wanted. */
    static final class All implements InvocationHandler {
        Object service;
        public Object invoke(Object me,Method m,Object[] a)throws Throwable{
            String n=m.getName();Class r=m.getReturnType();
            if(n.equals("postButtonEvent"))calls+="button"+a[0]+"/"+a[1]+" ";
            if(n.equals("getAPIInstance"))return service;
            if(n.equals("registerTarget")){if(a.length==2)calls+="task-"+a[1]+" ";target=(Target)a[0];return new Integer(77);}
            if(n.equals("newEvent"))return new EventGeneric(0,0);
            if(n.equals("triggerObserver")&&a.length==2){String to=((EventGeneric)a[1]).getString(0);calls+="ask"+a[0]+"/"+to+" ";smartphone=ScreenDoor.CARPLAY.equals(to);if(stage!=null)stage.requestContent(to);return Boolean.TRUE;}
            if(n.equals("updateContent")){told+=a[1]+" ";return null;}
            if(n.equals("getStageContentRequestProcessor"))return requests;
            if(n.equals("getTargets")){java.util.HashMap h=new java.util.HashMap();h.put(new Integer(5),"x.Y");if(audible!=null)h.put(new Integer(41),audible.getClass().getName());return h;}
            if(n.equals("getTarget"))return audible;
            if(n.equals("getTaskId"))return "hsmtask";
            if(n.equals("getLastContentId"))return content;
            if(n.equals("addObserver")&&a[0] instanceof Integer){calls+="observe"+a[0]+"/"+a[1]+" ";return null;}
            if(n.equals("removeObserver"))calls+="unobserve"+a[0]+"/"+a[1]+" ";
            if(n.equals("unregisterTarget"))calls+="gone"+a[0]+" ";
            if(n.equals("addObserver")){calls+="observe"+((int[])a[0]).length+"/"+a[1]+" ";return null;}
            if(n.equals("removeObservers"))calls+="unobserve"+a[1]+" ";
            if(n.equals("addListenerInterceptor")){if(((Class)a[0]).getName().endsWith("DSIKeyPanelListener"))panel=(DSIInterceptor)a[1];}
            if(n.equals("removeListenerInterceptor")&&a[1]==panel)panel=null;
            if(n.equals("requestModeChange"))calls+="mode"+de.vw.mib.asl.internal.carplay.common.CarPlayHMIRequestParameterConfiguration.asked+" ";
            if(n.equals("setNotification")&&a!=null&&a.length==2&&a[0] instanceof Integer&&a[1].getClass().getName().endsWith("ClusterView")){viewAsked++;viewAttr=((Integer)a[0]).intValue();viewListener=a[1];}
            if(n.equals("clearNotification")&&a!=null&&a.length==2&&a[1]==viewListener)viewListener=null;
            if(n.equals("getContext"))return new Integer(context);
            if(n.equals("getService"))return any((Class)a[1]);
            if(r==Void.TYPE)return null;
            if(r==Boolean.TYPE)return Boolean.FALSE;
            if(r==Integer.TYPE)return new Integer(0);
            if(r.isInterface())return any(r);
            return null;
        }
    }
    static de.vw.mib.asl.internal.system.processor.manager.AudibleContentManager audible;static String content="HMI_MEDIA";
    static int context=0;static final All all=new All();
    static Object any(Class type){return Proxy.newProxyInstance(RadioCheck.class.getClassLoader(),new Class[]{type},all);}
    static Device device(int type,int id){
        Device d=new Device(new org.dsi.ifc.media.DeviceInfo(type));
        d.slot.main=new MediaCollector(new Medium(d),id);
        SourceIconController.getInstance().devices().byId[id]=d.slot.main;
        return d;
    }
    public static void main(String[] in)throws Exception{
        de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory.api=(de.vw.mib.asl.framework.api.framework.ASLFrameworkAPI)any(de.vw.mib.asl.framework.api.framework.ASLFrameworkAPI.class);
        de.vw.mib.asl.framework.api.dsiproxy.DSIProxyFactory.api=(de.vw.mib.asl.framework.api.dsiproxy.DSIProxyAPI)any(de.vw.mib.asl.framework.api.dsiproxy.DSIProxyAPI.class);
        ServiceManager.eventMain=(GenericEvents)any(GenericEvents.class);
        final Device[] list={device(7,3),device(2,6),device(2,2)};
        final Devices devices=(Devices)Proxy.newProxyInstance(RadioCheck.class.getClassLoader(),new Class[]{Devices.class},new InvocationHandler(){public Object invoke(Object o,Method m,Object[] a){
            return m.getName().equals("count")?(Object)new Integer(list.length):list[((Integer)a[0]).intValue()];}});
        ASLDeviceHandlingFactory.api=(ASLDeviceHandlingAPI)Proxy.newProxyInstance(RadioCheck.class.getClassLoader(),new Class[]{ASLDeviceHandlingAPI.class},new InvocationHandler(){public Object invoke(Object o,Method m,Object[] a){return devices;}});
        PlayKey.file=System.getProperty("java.io.tmpdir")+"/no-such-playkey";
        gate();contents();hear(2);media(list);reconnect();viewKey();clusterView();door();stuckSound();ScreenGate.stop();check(carplay.handler().getClass()==de.vw.mib.asl.internal.carplay.target.DSIHandler.class,"the stock handler is back");
        check(Stage.log.indexOf("failed")<0,"no error");
        System.out.println("RADIO TESTS PASSED ("+checks+" checks)");
    }
    /* the count and letter of the key after the last one */
    static String next(String letter){int at=calls.lastIndexOf("key:"),n=Integer.parseInt(calls.substring(at+4,at+12));if(!calls.substring(at+13,at+14).equals(letter)||!calls.trim().endsWith(letter))return "?";return PlayKey.text(n,letter.charAt(0)).trim();}
    static de.vw.mib.asl.internal.carplay.target.HsmTarget carplay;
    static void phone(int screen,int sound,int speech){carplay.dsiCarplayUpdateMode(new org.dsi.ifc.carplay.Resource[]{new org.dsi.ifc.carplay.Resource(1,sound),new org.dsi.ifc.carplay.Resource(2,screen)},new org.dsi.ifc.carplay.AppState[]{new org.dsi.ifc.carplay.AppState(1,0,speech)},1);}
    static void gate()throws Exception{
        carplay=new de.vw.mib.asl.internal.carplay.target.HsmTarget();carplay.phone=(org.dsi.ifc.carplay.DSICarplay)any(org.dsi.ifc.carplay.DSICarplay.class);
        final de.vw.mib.asl.internal.carplay.api.impl.ASLCarplayServicesImpl service=new de.vw.mib.asl.internal.carplay.api.impl.ASLCarplayServicesImpl();
        ScreenGate.poll(false);                                       // the radio is not that far yet
        de.vw.mib.asl.api.carplay.ASLCarPlayFactory.api=new de.vw.mib.asl.api.carplay.ASLCarPlayAPI(){public de.vw.mib.asl.api.carplay.ASLCarplayServices getServices(){return service;}};
        ScreenGate.poll(false);check(!ScreenGate.giveSound(),"nothing there yet");service.setTarget(carplay);
        ScreenGate.poll(false);Object mine=carplay.handler();check(mine instanceof ScreenGate.Handler,"in place");ScreenGate.poll(false);check(carplay.handler()==mine,"once");
        check(PlayKey.text(12,'p').equals("00000012 p\n")&&PlayKey.count("00000012 p\n")==12&&PlayKey.count("x")==0&&PlayKey.count("0000001x p\n")==0,"key file");
        de.vw.mib.asl.internal.carplay.common.CarPlayModeHandling modes=carplay.modes();de.vw.mib.asl.internal.carplay.common.CarPlayGlobalProperies state=carplay.state();
        phone(1,1,1);check(state.getCurrentScreenSource()==1&&modes.switches==0,"first message");
        phone(2,2,1);check(modes.switches==1&&modes.takes==0,"in the first seconds of a connection: as from the factory");phone(1,2,1);
        Field since=ScreenGate.class.getDeclaredField("connectedAt");since.setAccessible(true);since.setLong(null,System.currentTimeMillis()-60000);
        int handled=modes.handled;
        phone(2,2,1);check(modes.switches==1&&modes.takes==1&&state.getCurrentScreenSource()==1&&!state.isCanvasVisible()&&modes.handled==handled+1,"play on the phone: the screen does not open, the rest is handled, the radio takes the screen back");
        modes.timer=true;phone(2,2,1);check(modes.switches==1&&!state.isDoEdgeDelayExecution()&&modes.takes==1,"at once again: not opened later either, not taken twice in a row");modes.timer=false;
        phone(1,2,1);state.setCanvasVisible(true);phone(2,2,1);check(state.getCurrentScreenSource()==2&&state.isCanvasVisible()&&modes.takes==1,"APP key: the screen is shown, the phone has it");
        state.setCanvasVisible(false);phone(1,2,1);Thread.sleep(1550);
        phone(2,2,2);check(modes.switches==1&&modes.takes==1,"Siri: not opened, not taken away");
        check(ScreenGate.hold('i',2,1,false,false,60000)&&!ScreenGate.hold('i',2,1,false,true,60000)&&ScreenGate.hold('o',2,1,false,true,60000)&&!ScreenGate.hold('f',2,1,false,false,60000)
            &&!ScreenGate.hold('o',2,2,false,false,60000)&&!ScreenGate.hold('o',2,0,false,false,60000)&&!ScreenGate.hold('o',1,1,false,false,60000)&&!ScreenGate.hold('o',2,1,false,false,-1),"when it is held");
        ScreenGate.Handler h=(ScreenGate.Handler)mine;long t=System.currentTimeMillis()+100000;int taken=0;for(int i=0;i<50;i++)if(h.mayTake(t+i*200))taken++;check(taken==5,"not for ever: "+taken);check(h.mayTake(t+10001),"later again");
        carplay.handler().handledsiCarPlayUpdateMainAudioType(2);check(de.vw.mib.asl.internal.carplay.target.DSIHandler.sound==2,"the kind of sound is passed on");
        check(ScreenGate.giveSound()&&calls.equals("mode6 "),"the sound goes back");calls="";
        ScreenGate.poll(true);check(carplay.handler().getClass()==de.vw.mib.asl.internal.carplay.target.DSIHandler.class,"kill switch: the stock handler");ScreenGate.poll(false);check(carplay.handler() instanceof ScreenGate.Handler,"and back");
    }
    static void press(int board,int key,int state)throws Exception{
        Class n=Integer.TYPE;
        Method m=DSIInterceptor.class.getDeclaredMethod("getDSIListenerMethodId",new Class[]{Class.class,String.class,Class[].class});m.setAccessible(true);
        Integer id=(Integer)m.invoke(null,new Object[]{org.dsi.ifc.keypanel.DSIKeyPanelListener.class,"updateKey2",new Class[]{n,n,n,n,n}});
        check(panel.before("x",0,id.intValue(),new Object[]{new Integer(board),new Integer(key),new Integer(state),new Integer(0),new Integer(1)}),"every key is passed on");
    }
    static void click(int key,int ms)throws Exception{press(4,key,1);Thread.sleep(ms);press(4,key,0);}
    static void hear(int source)throws Exception{EventGeneric e=new EventGeneric(ContentGate.CURRENT_CONTEXT,source);target.gotEvent(e);}
    static void contents()throws Exception{
        ServiceManager.eventMain=(GenericEvents)any(GenericEvents.class);
        calls="";target=null;ScreenGate.poll(false);check(target==null,"the stock part is not there yet");
        audible=new de.vw.mib.asl.internal.system.processor.manager.AudibleContentManager((de.vw.mib.asl.systemcommon.persistence.SystemCommon)any(de.vw.mib.asl.systemcommon.persistence.SystemCommon.class));
        ScreenGate.poll(false);check(target!=null&&calls.equals("task-hsmtask observe1400026/77 unobserve1400026/41 "),"our observer in the place of the stock one: "+calls);
        Target mine=target;ScreenGate.poll(false);check(target==mine,"once");
        hear(2);check(audible.heard==1&&audible.last==2,"another source is handed on");
        hear(7);check(audible.heard==1,"sound back to CarPlay while MEDIA is shown: the screen stays");
        content="HMI_RADIO";hear(7);check(audible.heard==1,"play on the phone while the radio is shown: the screen stays");
        content=ContentGate.CARPLAY_CONTENT;hear(7);check(audible.heard==2,"the CarPlay screen is shown already: handed on");content="HMI_MEDIA";
        Field since=ScreenGate.class.getDeclaredField("connectedAt");since.setAccessible(true);long was=since.getLong(null);since.setLong(null,System.currentTimeMillis()-3000);
        hear(7);check(audible.heard==3,"just connected: as from the factory");since.setLong(null,0);hear(7);check(audible.heard==4,"no phone: as from the factory");since.setLong(null,was);
        EventGeneric hello=new EventGeneric(5001,0);target.gotEvent(hello);check(audible.heard==4,"the greeting of the dispatcher is not for the stock part");
        check(ContentGate.hold(7,"HMI_MEDIA",true)&&!ContentGate.hold(7,"HMI_MEDIA",false)&&!ContentGate.hold(1,"HMI_MEDIA",true)&&!ContentGate.hold(7,null,true),"when it is held");
        calls="";ScreenGate.poll(true);check(calls.startsWith("observe1400026/41 unobserve1400026/77 gone77 "),"kill switch: the stock one again: "+calls);
        ScreenGate.poll(false);check(target!=mine&&calls.endsWith("unobserve1400026/41 "),"and back");calls="";content7=target;
    }
    static de.vw.mib.asl.internal.system.processor.stage.StageContentProcessor stage;static de.vw.mib.asl.internal.impl.system.content.StageContentRequestProcessorImpl requests;
    static String told="";static boolean smartphone;static Target content7;
    /* Another part of the radio wants the CarPlay screen: the smartphone part hears of it, the content is changed. */
    static void wants(){smartphone=true;stage.requestContent(ScreenDoor.CARPLAY);}
    static void go(String content){stage.requestContent(content);told="";calls="";}
    static void times(long app,long input,long sound)throws Exception{
        String[] n={"appAt","inputAt","soundAt"};long[] v={app,input,sound};long now=System.currentTimeMillis();
        for(int i=0;i<3;i++){Field f=ScreenDoor.class.getDeclaredField(n[i]);f.setAccessible(true);f.setLong(null,v[i]<0?0:now-v[i]);}
    }
    static void music(long ago)throws Exception{Field f=ScreenDoor.class.getDeclaredField("musicAt");f.setAccessible(true);f.setLong(null,ago<0?0:System.currentTimeMillis()-ago);f=ScreenDoor.class.getDeclaredField("mediaAt");f.setAccessible(true);f.setLong(null,0);}
    /* The media part of the radio with or without a USB button for the phone. */
    static void phoneMedia(boolean there)throws Exception{
        Target keep=target;devices0[1].slot.main.getMedium().state.playable=devices0[2].slot.main.getMedium().state.playable=!there;MediaKey.tick(true);target=keep;
    }
    static void door()throws Exception{
        final String C=ScreenDoor.CARPLAY,ASK="ask1075841838/";
        ServiceManager.mGenericEventFactory=(EventFactory)any(EventFactory.class);
        ScreenGate.poll(false);check(Stage.log.indexOf("screen door")<0,"no system part yet");
        de.vw.mib.asl.api.system.ASLSystemFactory.api=(de.vw.mib.asl.api.system.ASLSystemAPI)any(de.vw.mib.asl.api.system.ASLSystemAPI.class);
        ScreenGate.poll(false);requests=new de.vw.mib.asl.internal.impl.system.content.StageContentRequestProcessorImpl();ScreenGate.poll(false);
        stage=new de.vw.mib.asl.internal.system.processor.stage.StageContentProcessor();requests.set(stage);ScreenGate.poll(false);check(stage.manager()==null,"the HMI is not up yet");
        de.vw.mib.app.desktop.ContentManager real=(de.vw.mib.app.desktop.ContentManager)any(de.vw.mib.app.desktop.ContentManager.class);stage.installContentManager(real);
        ScreenGate.poll(false);de.vw.mib.app.desktop.ContentManager mine=stage.manager();check(mine!=real&&Stage.log.indexOf("screen door: in place, HMI_MEDIA")>0,"in place");ScreenGate.poll(false);check(stage.manager()==mine,"once");
        calls="";go("HMI_RADIO");stage.requestContent("HMI_NAVI");check(told.equals("HMI_NAVI "),"other screens pass");
        times(-1,-1,-1);go("HMI_MEDIA");wants();check(told.equals(C+" "),"without the keys of the radio nothing is held");
        ViewKey.poll(false);check(ViewKey.listening(),"keys");
        go("HMI_MEDIA");wants();check(told.equals("")&&calls.equals(ASK+"HMI_MEDIA ")&&stage.getLastUserMode().equals("HMI_MEDIA")&&!smartphone,"CD to USB: the screen stays, the radio and the smartphone part are right again: "+told+calls);
        check(Stage.log.indexOf("the CarPlay screen is held, HMI_MEDIA stays; asked for by StageContentProcessor.requestContent RadioCheck.wants")>0||Stage.log.indexOf("RadioCheck.wants")>0,"who asked: "+Stage.log);
        wants();wants();check(told.equals("")&&stage.getLastUserMode().equals("HMI_MEDIA"),"again and again");
        go("HMI_RADIO");wants();check(told.equals("")&&stage.getLastUserMode().equals("HMI_RADIO"),"play on the phone while the radio is shown");
        // the APP key: at once, or asked for here when nobody does
        press(13,114,1);press(13,114,0);wants();check(told.equals(C+" ")&&smartphone,"APP key: the CarPlay screen");
        go("HMI_MEDIA");times(-1,-1,-1);calls="";press(13,114,1);Thread.sleep(1100);check(calls.equals("")&&told.equals(""),"APP key when nothing was held: left to the radio");
        times(-1,-1,-1);wants();calls="";told="";press(13,114,1);Thread.sleep(1100);check(calls.equals(ASK+C+" ")&&told.equals(C+" "),"APP key after a screen that was held, the radio does nothing: asked for here "+calls);
        go("HMI_MEDIA");times(-1,-1,-1);wants();told="";press(13,114,1);wants();calls="";Thread.sleep(1100);check(told.equals(C+" ")&&calls.equals(""),"the radio did it: not asked twice");
        // the main menu
        go("HMI_GRIDMENU");times(-1,-1,-1);wants();check(told.equals(""),"play on the phone while the main menu is shown");
        press(4,40,1);wants();check(told.equals(""),"a key of the steering wheel is not a choice in the menu");
        press(1,83,1);wants();check(told.equals(C+" "),"touched: the tile of the main menu");
        // back from a screen that lies over it
        go("HMI_CLIMATE");times(-1,-1,60000);wants();check(told.equals(C+" "),"climate was shown for a while: back to CarPlay");
        go("HMI_CLIMATE");times(-1,-1,1000);wants();check(told.equals(""),"but not because of the sound");
        go("HMI_MEDIA");go("HMI_CAR");times(-1,-1,60000);wants();check(told.equals(""),"vehicle, MEDIA before it");
        phone(1,1,1);times(-1,-1,-1);phone(1,2,1);Field heard=ScreenDoor.class.getDeclaredField("soundAt");heard.setAccessible(true);check(heard.getLong(null)>0,"the sound went to the phone");
        times(-1,-1,-1);target=content7;hear(2);hear(7);check(heard.getLong(null)>0,"told by the sound source too");
        // the music comes to the phone while the radio is heard: the MEDIA screen, not the radio again (it would take the sound back)
        music(-1);go("HMI_RADIO");wants();check(calls.equals(ASK+"HMI_RADIO ")&&told.equals(""),"Siri or a call: the radio stays: "+calls);
        phoneMedia(true);music(-1);go("HMI_RADIO");Thread.sleep(20);hear(2);hear(7);wants();check(calls.equals(ASK+"HMI_MEDIA ")&&told.equals("HMI_MEDIA ")&&stage.getLastUserMode().equals("HMI_MEDIA")&&!smartphone,"play on the phone while the radio is heard: MEDIA "+calls+told);
        wants();check(told.equals("HMI_MEDIA ")&&stage.getLastUserMode().equals("HMI_MEDIA"),"asked again: MEDIA stays, the HMI hears nothing");
        // the CD is heard, the MEDIA screen is shown: it stays and stands for the phone, the CD is not started again
        music(-1);go("HMI_MEDIA");hear(2);hear(7);wants();wants();check(calls.equals(ASK+"HMI_MEDIA "+ASK+"HMI_MEDIA ")&&told.equals("")&&!smartphone&&Stage.log.indexOf("MEDIA stays and stands for it")>0,"play on the phone while the CD is heard: "+calls+told);
        go("HMI_NAVI");hear(2);hear(7);wants();check(calls.equals(ASK+"HMI_NAVI "),"another screen stays as it is");
        hear(2);hear(7);Thread.sleep(20);go("HMI_RADIO");wants();check(calls.equals(ASK+"HMI_RADIO "),"the RADIO key came after the music: the radio");
        phoneMedia(false);music(-1);go("HMI_RADIO");Thread.sleep(20);hear(2);hear(7);wants();check(calls.equals(ASK+"HMI_RADIO "),"no USB button for the phone: as before");
        music(-1);go("HMI_MEDIA");hear(2);hear(7);wants();check(calls.equals("")&&told.equals("")&&stage.getLastUserMode()!=null,"the CD is heard and no USB button: nothing is asked for, the CD would come back: "+calls);music(-1);
        check(ScreenDoor.toMedia("HMI_TV",100,200)&&!ScreenDoor.toMedia("HMI_MEDIA",100,200)&&!ScreenDoor.toMedia(null,100,200)&&!ScreenDoor.toMedia("HMI_RADIO",6001,Long.MAX_VALUE),"when");
        Target seven=target;MediaKey.stop();target=seven;
        // switched on again, connecting, the choice of the owner
        go(C);go("HMI_USER_PERCEIVED_OFF");times(-1,-1,100);wants();check(told.equals(C+" "),"switched on again: the last screen");
        Field since=ScreenGate.class.getDeclaredField("connectedAt");since.setAccessible(true);long was=since.getLong(null);
        go("HMI_MEDIA");times(-1,-1,100);since.setLong(null,System.currentTimeMillis()-3000);wants();check(told.equals(C+" "),"just connected");
        go("HMI_MEDIA");since.setLong(null,0);wants();check(told.equals(C+" "),"no phone");since.setLong(null,was);
        Field mode=ScreenGate.class.getDeclaredField("mode"),talks=ScreenGate.class.getDeclaredField("talks");mode.setAccessible(true);talks.setAccessible(true);
        go("HMI_MEDIA");mode.setChar(null,'f');wants();check(told.equals(C+" "),"as from the factory");
        go("HMI_MEDIA");mode.setChar(null,'i');wants();check(told.equals(""),"i without Siri");talks.setBoolean(null,true);wants();check(told.equals(C+" "),"i with Siri");talks.setBoolean(null,false);mode.setChar(null,'o');
        long L=Long.MAX_VALUE;check(!ScreenDoor.hold(null,null,L,L,L)&&!ScreenDoor.hold(C,"HMI_MEDIA",L,L,L)&&ScreenDoor.hold("HMI_MEDIA",C,L,L,L)&&!ScreenDoor.hold("HMI_SWDL",C,L,L,L)&&!ScreenDoor.hold("HMI_MEDIA",C,3000,L,1)&&ScreenDoor.hold("HMI_MENU",C,3001,2001,L),"the rule");
        go("HMI_MEDIA");ScreenGate.poll(true);check(stage.manager()==real,"kill switch: the stock part again");wants();check(told.equals(C+" "),"nothing held");
        ScreenGate.poll(false);check(stage.manager()!=real,"and back");ScreenGate.stop();check(stage.manager()==real,"stopped");ViewKey.stop();
    }
    static void viewKey()throws Exception{
        KeyGesture g=new KeyGesture();
        check(g.key(4,52,1,1000)==null&&g.key(4,52,0,1100)==null&&g.pending()&&g.settle(1200)==null&&"4/52/s".equals(g.settle(1600))&&!g.pending(),"short");
        check(g.key(4,52,1,2000)==null&&"4/52/l".equals(g.key(4,52,0,2800)),"long by time");
        g.key(4,52,1,3000);check("4/52/l".equals(g.key(4,52,3,3500))&&g.key(4,52,4,4500)==null&&g.key(4,52,0,5000)==null&&!g.pending(),"long told by the radio, once");
        g.key(4,52,1,6000);g.key(4,52,0,6100);g.key(4,52,1,6300);check("4/52/d".equals(g.key(4,52,0,6400))&&!g.pending(),"twice");
        g.key(4,52,1,7000);g.key(4,52,0,7100);g.key(4,53,1,7200);check(g.key(4,53,0,7300)==null&&"4/53/s".equals(g.settle(7800)),"two keys are not one twice");
        check("1/9/d".equals(g.key(1,9,2,9000))&&g.key(1,9,0,9100)==null&&g.key(1,9,0,9200)==null,"twice told by the radio; a key let go without a press");
        ViewKey.state('h',false);check(panel!=null,"listening");
        click(52,30);ViewKey.state('h',false);check(keys.indexOf("key 4/52 1\n")>0&&keys.indexOf("key 4/52 0\n")>0,"written down: "+keys);
        press(1,83,1);ViewKey.state('h',false);check(keys.indexOf("/83")<0,"not the touch screen");
        click(40,30);click(52,720);Thread.sleep(80);check(flips()==0,"a short press, another key: nothing");
        press(4,40,1);press(4,40,3);press(4,40,4);press(4,40,5);press(4,40,0);Thread.sleep(80);check(flips()==1,"OK held: the other view, once");
        click(40,720);Thread.sleep(80);check(flips()==2,"and back");
        click(40,30);Thread.sleep(60);click(40,30);Thread.sleep(80);check(flips()==2,"twice: not chosen");
        ViewKey.state('d',false);Thread.sleep(460);click(40,30);Thread.sleep(60);click(40,30);Thread.sleep(80);check(flips()==3,"twice: chosen");click(40,720);Thread.sleep(80);check(flips()==3,"held: not chosen");
        ViewKey.state('x',false);click(40,720);Thread.sleep(80);check(flips()==3,"off");
        ViewKey.state('h',false);ClusterCarPlay.c=ClusterCarPlay.CONN_NO;click(40,720);Thread.sleep(80);check(flips()==3,"no phone: nothing");ClusterCarPlay.c=ClusterCarPlay.CONN_YES;
        ViewKey.stop();check(panel==null,"stopped");ViewKey.poll(false);check(panel!=null,"listening again");ViewKey.stop();
    }
    static void startedAt0()throws Exception{Field f=MediaKey.class.getDeclaredField("startedAt");f.setAccessible(true);f.setLong(null,0);}
    /* The phone owns the sound and says music; the radio has or has not a connection for it. */
    static void stuckNow(boolean on){phone(1,2,1);carplay.handler().handledsiCarPlayUpdateMainAudioType(2);carplay.state().music=on?0:3;}
    static void stuckSound()throws Exception{
        ServiceManager.mGenericEventFactory=(EventFactory)any(EventFactory.class);TrackText.audio=false;TrackText.plays=true;
        ViewKey.poll(false);ScreenGate.poll(false);ScreenGate.poll(false);
        Field since=ScreenGate.class.getDeclaredField("connectedAt");since.setAccessible(true);since.setLong(null,System.currentTimeMillis()-60000);
        Field at=ScreenGate.class.getDeclaredField("stuckAt"),last=ScreenGate.class.getDeclaredField("restartAt"),n=ScreenGate.class.getDeclaredField("restarts");at.setAccessible(true);last.setAccessible(true);n.setAccessible(true);last.setLong(null,0);n.setInt(null,0);
        int took=de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken;
        go("HMI_RADIO");stuckNow(false);ScreenGate.poll(false);check(!ScreenGate.stuck()&&at.getLong(null)==0,"it is heard");
        stuckNow(true);check(ScreenGate.stuck(),"stuck");ScreenGate.poll(false);check(at.getLong(null)!=0&&de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took,"not at once");
        String before=calls;at.setLong(null,System.currentTimeMillis()-4100);ScreenGate.poll(false);Thread.sleep(1100);
        check(de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took+1&&calls.equals(before),"the radio is heard: the sound is taken, the phone stays silent");
        ScreenGate.poll(false);at.setLong(null,System.currentTimeMillis()-4100);ScreenGate.poll(false);check(de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took+1,"not again at once");
        last.setLong(null,0);times(100,-1,-1);go(ScreenDoor.CARPLAY);before=calls;at.setLong(null,System.currentTimeMillis()-4100);ScreenGate.poll(false);Thread.sleep(1100);
        check(de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took+2&&calls.equals(before+"key:"+next("p")+" "),"the CarPlay screen is shown: it plays on: "+calls);
        last.setLong(null,0);TrackText.plays=false;at.setLong(null,System.currentTimeMillis()-4100);ScreenGate.poll(false);check(de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took+2,"the phone does not play: nothing");TrackText.plays=true;
        phone(1,2,2);check(!ScreenGate.stuck(),"Siri: never");phone(1,1,1);check(!ScreenGate.stuck(),"the radio owns the sound");
        n.setInt(null,6);stuckNow(true);at.setLong(null,System.currentTimeMillis()-4100);ScreenGate.poll(false);check(de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took+2,"not for ever");
        ClusterCarPlay.c=ClusterCarPlay.CONN_NO;ScreenGate.poll(false);check(!ScreenGate.stuck()&&n.getInt(null)==0,"phone gone");ClusterCarPlay.c=ClusterCarPlay.CONN_YES;TrackText.plays=false;ViewKey.stop();
    }
    static int viewAsked,viewAttr;static Object viewListener;
    static String fileText(java.io.File f)throws Exception{
        if(!f.isFile())return "";
        java.io.FileInputStream in=new java.io.FileInputStream(f);
        try{byte[] b=new byte[16];int n=in.read(b);return n<=0?"":new String(b,0,n,"ISO-8859-1");}finally{in.close();}
    }
    /* 0.5.1.11: the record of the cluster's view: asked once, attribute 100 of the cluster service, changes written down, given back at the end. */
    static void clusterView()throws Exception{
        java.io.File car=new java.io.File(System.getProperty("java.io.tmpdir"),"mst2-eu-clusterview-test.car");car.delete();ClusterView.car=car.getPath();
        written=null;ClusterView.poll();ClusterView.poll();
        check(viewAsked==1&&viewAttr==100&&viewListener!=null,"cluster view: asked once for attribute 100: "+viewAsked+"/"+viewAttr);
        org.dsi.ifc.carkombi.DSICarKombiListener l=(org.dsi.ifc.carkombi.DSICarKombiListener)viewListener;
        l.updateDCDisplayViewConfiguration(new org.dsi.ifc.carkombi.DCDisplayViewConfiguration(1),1);
        l.updateDCDisplayViewConfiguration(new org.dsi.ifc.carkombi.DCDisplayViewConfiguration(1),1);
        check("1\n".equals(fileText(car)),"cluster view: normal handed to the CarPlay part: "+fileText(car));
        l.updateDCDisplayViewConfiguration(new org.dsi.ifc.carkombi.DCDisplayViewConfiguration(2),1);
        check("2\n".equals(fileText(car)),"cluster view: large handed on");
        l.updateDCDisplayViewConfiguration(null,0);
        check("0\n".equals(fileText(car)),"cluster view: not known handed on");
        l.updateDCDisplayViewConfiguration(new org.dsi.ifc.carkombi.DCDisplayViewConfiguration(2),1);
        ClusterView.poll();
        check(written!=null&&written.indexOf("view 1 (normal) validity 1\n")>0&&written.indexOf("view 2 (large) validity 1\n")>0&&written.indexOf("view -1 (not named) validity 0\n")>0,"cluster view: written down: "+written);
        check(written.indexOf("(normal)")==written.lastIndexOf("(normal)"),"cluster view: the same value once");
        check(viewAsked==1,"cluster view: not asked again");
        ClusterView.stop();check(viewListener==null,"cluster view: given back");
        check("0\n".equals(fileText(car)),"cluster view: stopped = not known for the CarPlay part");car.delete();
    }
    static int flips(){return mst2.eu.menu.MenuSettings.flips;}
    static Device[] devices0;
    static void media(Device[] list)throws Exception{
        devices0=list;
        SourceIconController icons=SourceIconController.getInstance();
        MediaKey.tick(true);
        check(target!=null&&calls.equals("observe5/77 "),"watching the choice of a source: "+calls);
        EntertainmentParticipants manager=new EntertainmentParticipants();
        final int[] stockAsked={0};
        EntertainmentManagerParticipant stock=new EntertainmentManagerParticipant(){public void doRequest(EntertainmentManagerCoreService c){stockAsked[0]++;}};
        manager.registerParticipant(2,stock);all.service=manager;
        MediaKey.tick(true);MediaKey.tick(true);
        check(manager.at(2) instanceof MediaKey&&calls.equals("observe5/77 "),"wrapped once, observed once");
        EntertainmentManagerCoreService core=(EntertainmentManagerCoreService)any(EntertainmentManagerCoreService.class);
        // radio plays, nothing chosen: the key is the one of the radio
        icons.setCurrentAudioSource(3);manager.at(2).doRequest(core);check(stockAsked[0]==1&&icons.marked()==3,"radio plays: stock");
        // the phone plays: its sound stays, the first USB button without a stick is marked
        TrackText.audio=true;manager.at(2).doRequest(core);
        check(stockAsked[0]==1&&icons.marked()==6&&CurrentAudioSourceState.get()==0&&ServiceManager.eventDispatcher.log.equals("458 ")&&calls.indexOf("button")<0,"phone plays: not asked, USB marked, no button");
        // the radio sets its own state meanwhile
        CurrentAudioSourceState.set(5);MediaKey.tick(true);check(CurrentAudioSourceState.get()==0,"state kept ready");
        // the phone is silent, USB was the last source: it gets the play button
        TrackText.audio=false;manager.at(2).doRequest(core);
        check(stockAsked[0]==1&&calls.endsWith("key:00000001 p "),"play is pressed and released: "+calls);
        TrackText.audio=true;MediaKey.tick(true);check(Stage.log.indexOf("the phone plays")>0,"told that it plays");
        // a stick in the first USB: that button belongs to the radio, the other one is taken
        list[1].slot.main.getMedium().state.playable=true;manager.at(2).doRequest(core);check(stockAsked[0]==1&&icons.marked()==2,"second USB");
        TrackText.audio=false;icons.setCurrentAudioSource(6);manager.at(2).doRequest(core);check(stockAsked[0]==2,"a stick was the last source: stock");
        // choices on the screen: button (int) and row (long)
        String before=calls;
        target.gotEvent(new EventGeneric(106,0));target.gotEvent(new EventGeneric(1073741826,6));target.gotEvent(new EventGeneric(1073744428,3));
        check(calls.equals(before)&&icons.marked()==6,"stick and SD card: left to the radio");
        target.gotEvent(new EventGeneric(1073744428,2));check(icons.marked()==2&&calls.equals(before+"key:00000002 p "),"USB without a stick chosen in the list");
        list[1].slot.main.getMedium().state.playable=false;target.gotEvent(new EventGeneric(1073741826,6));check(icons.marked()==6,"USB without a stick chosen by button");
        target.gotEvent(new EventGeneric(1073741826,9));check(icons.marked()==6,"a device that is gone");
        // the first free USB slot can be chosen while the phone is there, but not played; the radio may write its own description at any time
        MediumState one=list[1].slot.main.getMedium().state,two=list[2].slot.main.getMedium().state;
        MediaKey.tick(true);org.dsi.ifc.media.MediaInfo real=two.getInfo();
        check(one.getInfo().getMediaType()==7&&one.isUserAvailable()&&!one.isPlayable()&&one.getInfo().getDeviceID()==5&&one.getInfo().getMediaCaps()!=null&&real.getMediaType()==10,"free USB can be chosen");
        int drawn=generated.de.vw.mib.asl.internal.ListManager.list.updates;check(drawn>0,"buttons drawn again");
        MediaKey.tick(true);check(generated.de.vw.mib.asl.internal.ListManager.list.updates==drawn,"only once");
        org.dsi.ifc.media.MediaInfo again=new org.dsi.ifc.media.MediaInfo(5,6,10,"","","",0,null);one.setInfo(again);MediaKey.tick(true);
        check(one.getInfo()!=again&&one.isUserAvailable()&&!one.isPlayable(),"after the radio wrote an empty slot again");
        org.dsi.ifc.media.MediaInfo stick=new org.dsi.ifc.media.MediaInfo(5,6,7,"s","s","s",0,null);one.setInfo(stick);MediaKey.tick(true);
        check(one.getInfo()==stick&&two.isUserAvailable()&&two.getInfo()!=real,"a stick: its description stays, the other slot is offered");
        one.setInfo(again);MediaKey.tick(true);check(two.getInfo()==real&&one.isUserAvailable(),"stick out: the first slot again");
        target.gotEvent(new EventGeneric(1073741826,6));check(icons.marked()==6&&MediaKey.standsForPhone(),"it can still be chosen for the phone");
        // the buttons of the screen
        before=calls;target.gotEvent(new EventGeneric(1073744426,1));check(calls.equals(before+"button9/0 button9/1 "),"next");
        before=calls;target.gotEvent(new EventGeneric(1073744425,1));check(calls.equals(before+"button10/0 button10/1 "),"back");
        before=calls;target.gotEvent(new EventGeneric(1073741841,1));check(calls.equals(before+"key:"+next("p")+" "),"play");
        before=calls;target.gotEvent(new EventGeneric(1073741841,2));check(calls.equals(before+"key:"+next("s")+" ")&&MediaScreen.said.equals("play pause "),"pause, and the screen is told: "+MediaScreen.said);
        before=calls;target.gotEvent(new EventGeneric(1073741841,3));MediaScreen.on=false;target.gotEvent(new EventGeneric(1073744426,1));MediaScreen.on=true;
        check(calls.equals(before),"stop, and a screen with a track of the radio: nothing");
        // the phone stays silent after play: play/pause once
        TrackText.audio=false;target.gotEvent(new EventGeneric(1073741826,6));before=calls;MediaKey.tick(true);check(calls.equals(before),"not at once");
        Thread.sleep(2600);MediaKey.tick(true);MediaKey.tick(true);check(calls.equals(before+"key:"+next("t")+" "),"play/pause once: "+calls);
        before=calls;Thread.sleep(2600);MediaKey.tick(true);MediaKey.tick(true);check(calls.equals(before+"mode6 key:"+next("p")+" "),"the sound is given back, play: "+calls);
        before=calls;TrackText.plays=true;Thread.sleep(2600);MediaKey.tick(true);MediaKey.tick(true);check(calls.equals(before+"key:"+next("p")+" ")&&Stage.log.indexOf("the phone says it plays")>0,"play once more: "+calls);TrackText.plays=false;
        TrackText.audio=true;MediaKey.tick(true);check(Stage.log.indexOf("the phone plays, after try 4")>0,"told");TrackText.audio=false;
        target.gotEvent(new EventGeneric(1073741826,6));target.gotEvent(new EventGeneric(1073741841,2));before=calls;Thread.sleep(2600);MediaKey.tick(true);check(calls.equals(before),"pause pressed meanwhile: no more tries");
        // the phone says it plays, but nothing is heard: first the sound, then play/pause
        TrackText.plays=true;target.gotEvent(new EventGeneric(1073741826,6));before=calls;Thread.sleep(2600);MediaKey.tick(true);MediaKey.tick(true);check(calls.equals(before+"mode6 "),"the sound first: "+calls);
        before=calls;Thread.sleep(2600);MediaKey.tick(true);MediaKey.tick(true);check(calls.equals(before+"key:"+next("t")+" "),"then play/pause: "+calls);TrackText.plays=false;TrackText.audio=true;MediaKey.tick(true);TrackText.audio=false;
        // play on the phone while the radio is heard: the MEDIA screen that is asked for next stands for the phone, also when the CD was the last source
        icons.setCurrentAudioSource(3);before=calls;int askedBefore=stockAsked[0];check(MediaKey.started(),"it can");manager.at(2).doRequest(core);
        check(stockAsked[0]==askedBefore&&icons.marked()==6&&calls.equals(before)&&Stage.log.indexOf("play on the phone, USB button 6 stands for the phone, it plays already")>0,"not asked, no button: "+calls);
        // the sound source is the phone already, the audio manager names the new one: the CD is not started; but a source the driver chose just now is
        startedAt0();icons.setCurrentAudioSource(3);Target own=target;target=content7;hear(7);target=own;context=2;manager.at(2).doRequest(core);check(stockAsked[0]==askedBefore&&icons.marked()==6,"the phone is the sound source: its USB button");
        list[0].slot.main.getMedium().state.playable=true;target.gotEvent(new EventGeneric(1073741826,3));icons.setCurrentAudioSource(3);manager.at(2).doRequest(core);check(stockAsked[0]==askedBefore+1&&icons.marked()==3,"the driver chose the card: it starts");stockAsked[0]=askedBefore;
        own=target;target=content7;hear(2);target=own;context=0;Field at=MediaKey.class.getDeclaredField("choiceAt");at.setAccessible(true);at.setLong(null,0);
        // the phone does not play at all: after the tries the card is marked again; another choice ends the tries
        target.gotEvent(new EventGeneric(1073741826,6));check(MediaKey.trying()&&icons.marked()==6,"USB chosen, the phone is silent");Field pa=MediaKey.class.getDeclaredField("playAt");pa.setAccessible(true);pa.setLong(null,System.currentTimeMillis()-12500);
        MediaKey.tick(true);check(!MediaKey.trying()&&icons.marked()==3&&!MediaKey.standsForPhone(),"given up: the source before is marked");
        target.gotEvent(new EventGeneric(1073741826,6));target.gotEvent(new EventGeneric(1073741826,3));check(!MediaKey.trying(),"another source: no more tries");at.setLong(null,0);
        // the phone owns the sound without a connection: the radio takes it first, play follows; not when pause was pressed meanwhile
        icons.setCurrentAudioSource(3);stuckNow(true);int took=de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken;before=calls;
        target.gotEvent(new EventGeneric(1073741826,6));check(de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took+1&&calls.equals(before),"stuck: taken, no key yet");Thread.sleep(1100);check(calls.equals(before+"key:"+next("p")+" "),"then play: "+calls);
        target.gotEvent(new EventGeneric(1073741826,6));before=calls;target.gotEvent(new EventGeneric(1073741841,2));String after=calls;Thread.sleep(1100);check(calls.equals(after),"pause meanwhile: no play");
        target.gotEvent(new EventGeneric(1073741826,6));Thread.sleep(1000);before=calls;pa.setLong(null,System.currentTimeMillis()-2600);took=de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken;MediaKey.tick(true);check(de.vw.mib.asl.internal.carplay.audio.CarPlayAudiohandling.taken==took+1,"still stuck at the next try: again");
        stuckNow(false);TrackText.audio=true;MediaKey.tick(true);TrackText.audio=false;Thread.sleep(1000);list[0].slot.main.getMedium().state.playable=true;startedAt0();
        check(MediaKey.started(),"and once more");manager.at(2).doRequest(core);
        TrackText.audio=true;MediaKey.tick(true);TrackText.audio=false;icons.setCurrentAudioSource(3);manager.at(2).doRequest(core);check(stockAsked[0]==askedBefore+1,"only once: the next request is the one of the radio");stockAsked[0]=askedBefore;
        // no phone
        target.gotEvent(new EventGeneric(1073741826,6));ClusterCarPlay.c=ClusterCarPlay.CONN_NO;check(!MediaKey.started(),"no phone: no");MediaKey.tick(true);check(CurrentAudioSourceState.get()==5&&one.getInfo()==again,"phone gone: not connected again, the real description is back");
        before=calls;manager.at(2).doRequest(core);target.gotEvent(new EventGeneric(1073741826,2));
        check(stockAsked[0]==3&&calls.equals(before)&&icons.marked()==6,"no phone: all stock");
        ClusterCarPlay.c=ClusterCarPlay.CONN_YES;
        // switched off, stopped
        TrackText.audio=true;MediaKey.tick(false);check(!MediaKey.started(),"switched off");manager.at(2).doRequest(core);check(stockAsked[0]==4,"switched off: stock");
        MediaKey.stop();check(manager.at(2)==stock&&calls.endsWith("unobserve77 gone77 "),"all given back");
        // every USB has a stick: the radio decides
        target=null;MediaKey.tick(true);list[1].slot.main.getMedium().state.playable=list[2].slot.main.getMedium().state.playable=true;
        manager.at(2).doRequest(core);check(stockAsked[0]==5&&target!=null,"no free USB button: stock");MediaKey.stop();
    }
    static void reconnect()throws Exception{
        SmartPhoneIntegrationGlobalProperyAccessor radio=SmartPhoneIntegrationGlobalProperyAccessor.getInstance();
        ClusterCarPlay.c=ClusterCarPlay.CONN_NO;Reconnect.request();ClusterCarPlay.c=ClusterCarPlay.CONN_YES;
        radio.state=1;Reconnect.request();radio.state=5;radio.call=true;Reconnect.request();radio.call=false;radio.phone.method=32;Reconnect.request();radio.phone.method=4;
        check(ASLHandler.log.length()==0,"no connection, call, CarLife: nothing");
        Reconnect.request();check(ASLHandler.log.equals("1/4 "),"the same phone is chosen again: "+ASLHandler.log);
        Reconnect.request();check(ASLHandler.log.equals("1/4 "),"not twice at once");
    }
}
