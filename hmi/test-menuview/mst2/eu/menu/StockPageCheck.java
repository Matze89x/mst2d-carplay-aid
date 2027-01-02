package mst2.eu.menu;
import de.vw.mib.desktop.internal.*;
import de.vw.mib.desktop.internal.viewhandler.SmartViewHandler;
import de.vw.mib.graphics.Color;
import de.vw.mib.graphics.image.Image;
import de.vw.mib.list.ListItemControl;
import de.vw.mib.list.ListItemControlListener;
import de.vw.mib.viewmanager.internal.ViewHandler;
import de.vw.mib.widgets.controller.ButtonController;
import de.vw.mib.widgets.controller.WidgetController;
import de.vw.mib.widgets.event.OutEventListener;
import de.vw.mib.widgets.list.ListItemTransfer;
import de.vw.mib.widgets.models.*;
import java.io.File;
import java.lang.reflect.*;
import java.util.*;
import mst2.eu.cluster.MenuBridge;
/** 0.5.2.15: the menu inside the App-Connect settings page of the radio, against a stand-in of that page.
 * The stand-in has the parts the firmware names (Ssm_5458: headline, ButtonClose 2, Container.WidgetList with the rows SelectDevice, ConnectionType,
 * ExternalApps). It does what the list of the radio does: it asks the counter of the row how many copies there are and lets the transfer fill each. */
public final class StockPageCheck{
    private static int n;
    private static void check(boolean ok,String what){n++;if(!ok){System.out.println("FAILED: "+what+"\n"+MenuBridge.log);System.exit(1);}}

    /** a widget: a name, children, and every property the page code reads or writes */
    static final class W implements InvocationHandler{
        final String name;String path;final List children=new ArrayList();final Map props=new HashMap();final List listeners=new ArrayList();final Map mapping=new HashMap();
        final List clones=new ArrayList();final Object proxy;Object controller;W parent;int fired;
        W(String name,Class kind){this.name=name;this.proxy=Proxy.newProxyInstance(StockPageCheck.class.getClassLoader(),new Class[]{kind},this);}
        W add(W child){children.add(child);child.parent=this;return this;}
        W set(String key,Object value){props.put(key,value);return this;}
        void paths(String parent){path=parent==null?name:parent+"."+name;for(int i=0;i<children.size();i++)((W)children.get(i)).paths(path);}
        W child(String which){for(int i=0;i<children.size();i++)if(((W)children.get(i)).name.equals(which))return (W)children.get(i);throw new RuntimeException("no "+which+" in "+path);}
        public Object invoke(Object p,Method m,Object[] a){
            String w=m.getName();Class r=m.getReturnType();
            if(w.equals("hashCode"))return new Integer(System.identityHashCode(p));
            if(w.equals("equals"))return p==a[0]?Boolean.TRUE:Boolean.FALSE;
            if(w.equals("toString"))return "stand-in "+path;
            if(w.equals("getQualifiedName"))return path;
            if(w.equals("get_name"))return name;
            if(w.equals("areParentsVisible"))return Boolean.TRUE.equals(props.get("ParentsVisible"))?Boolean.TRUE:Boolean.FALSE;
            if(w.equals("getParent"))return parent==null?null:parent.proxy;
            if(w.equals("getChildren")&&(a==null||a.length==0)){WidgetModel[] c=new WidgetModel[children.size()];for(int i=0;i<c.length;i++)c[i]=(WidgetModel)((W)children.get(i)).proxy;return c;}
            if(w.equals("getItemClones")){List c=new ArrayList();for(int i=0;i<clones.size();i++)c.add(((W)clones.get(i)).proxy);return c;}
            if(w.equals("getController")){if(controller==null)controller=Proxy.newProxyInstance(StockPageCheck.class.getClassLoader(),new Class[]{WidgetController.class,ButtonController.class},new InvocationHandler(){
                public Object invoke(Object q,Method c,Object[] b){String v=c.getName();
                    if(v.equals("fire_released")){fired++;return null;}
                    if(v.equals("addOutEventListener")){listeners.add(b[0]);return null;}
                    if(v.equals("removeOutEventListener")){listeners.remove(b[0]);return null;}
                    if(v.equals("getOutEventMapping")){Object id=mapping.get(b[0]);return id==null?new Integer(-1):id;}
                    if(v.equals("setOutEventMapping")){mapping.put(b[0],b[1]);return null;}
                    if(v.equals("hashCode"))return new Integer(System.identityHashCode(q));
                    if(v.equals("equals"))return q==b[0]?Boolean.TRUE:Boolean.FALSE;
                    Class t=c.getReturnType();return t==Boolean.TYPE?(Object)Boolean.FALSE:t==Integer.TYPE?(Object)new Integer(0):null;}});
                return controller;}
            if(a!=null&&a.length==1&&w.startsWith("set")){props.put(w.substring(w.startsWith("set_")?4:3),a[0]);return null;}
            if((a==null||a.length==0)&&(w.startsWith("get")||w.startsWith("is"))){
                String key=w.startsWith("is_")?w.substring(3):w.startsWith("get_")?w.substring(4):w.startsWith("is")?w.substring(2):w.substring(3);
                Object value=props.get(key);if(value!=null)return value;}
            return r==Boolean.TYPE?(Object)Boolean.FALSE:r==Integer.TYPE?(Object)new Integer(0):null;}
        boolean visible(){return Boolean.TRUE.equals(props.get("visible"));}
        String text(){return (String)props.get("text");}
        /** a finger on this part: what the radio fires */
        void tap(){Object[] all=listeners.toArray();for(int i=0;i<all.length;i++)((OutEventListener)all[i]).outHMIEventFired("pressed");
            all=listeners.toArray();for(int i=0;i<all.length;i++)((OutEventListener)all[i]).outHMIEventFired("released");}
    }
    private static final Image OFF=new Image(),ON=new Image(),ARROW=new Image(),FRAME=new Image();
    private static final Image[] STATES={FRAME,FRAME};
    private static W row(String name,boolean visible){
        W press=new W("DropDownButton",DropDownButtonModel.class).set("x",new Integer(6)).set("visible",Boolean.TRUE).set("enabled",Boolean.TRUE).set("openDropDown",Boolean.TRUE).set("imagesState",STATES)
            .add(new W("TextLabel",AbstractTextModel.class).set("visible",Boolean.TRUE).set("text","Verbindungsart:").set("colorForeground",Color.BLACK).set("x",new Integer(20)).set("width",new Integer(400)))
            .add(new W("CurrentConnectiontype",AbstractTextModel.class).set("visible",Boolean.TRUE).set("text","USB").set("x",new Integer(440)).set("width",new Integer(300)))
            .add(new W("Separator",StaticImageModel.class).set("visible",Boolean.TRUE))
            .add(new W("ScaleImage",StaticImageModel.class).set("visible",Boolean.TRUE))
            .add(new W("ArrowGlowContainer",ContainerModel.class).set("visible",Boolean.TRUE).add(new W("Arrow",StaticImageModel.class).set("visible",Boolean.TRUE).set("image",ARROW)));
        return new W(name,ListItemModel.class).set("visible",visible?Boolean.TRUE:Boolean.FALSE).set("selectable",Boolean.TRUE).set("limitation",new Integer(1)).add(press);
    }
    static W view,list,master,device,apps,head,back;static final ListItemControl STOCK_CONTROL=(ListItemControl)Proxy.newProxyInstance(StockPageCheck.class.getClassLoader(),
        new Class[]{ListItemControl.class},new InvocationHandler(){public Object invoke(Object p,Method m,Object[] a){Class r=m.getReturnType();
            return m.getName().equals("equals")?(Object)(p==a[0]?Boolean.TRUE:Boolean.FALSE):m.getName().equals("hashCode")?(Object)new Integer(1):r==Boolean.TYPE?(Object)Boolean.FALSE:r==Integer.TYPE?(Object)new Integer(0):null;}});
    static final ListItemTransfer STOCK_TRANSFER=new ListItemTransfer(){public boolean transferData(ListItemModel item,int i,int j){return true;}};
    private static void build(boolean rowInUse,boolean withRow){
        head=new W("TextLabel",AbstractTextModel.class).set("visible",Boolean.TRUE).set("text","Einstellungen App-Connect").set("colorForeground",Color.WHITE);
        back=new W("ButtonClose 2",ButtonModel.class).set("visible",Boolean.TRUE);back.mapping.put("released",new Integer(7));back.mapping.put("clicked",new Integer(9));
        device=new W("SelectDevice",ListItemModel.class).set("visible",Boolean.TRUE);
        apps=new W("ExternalApps",ListItemModel.class).set("visible",Boolean.TRUE).add(new W("Button",ButtonModel.class).set("imagesState",new Image[]{OFF,ON}));
        W hidden=new W("ListItem_Mirrorlink",ListItemModel.class).set("visible",Boolean.FALSE);
        master=row("ConnectionType",rowInUse).set("ListItemControl",STOCK_CONTROL);
        list=new W("WidgetList",TemplateListModel.class).set("ListItemTransfer",STOCK_TRANSFER).add(device);
        if(withRow)list.add(master);
        list.add(apps).add(hidden);
        view=new W("Ssm_5458",ViewModel.class)
            .add(new W("headline",ContainerModel.class).add(head).add(new W("ButtonCloseREF",ContainerModel.class).add(back)))
            .add(new W("Container",ContainerModel.class).add(list));
        view.paths(null);
    }
    /** What the list of the radio does after a change: as many copies as the counter says, each filled by the transfer. */
    private static void render(){
        ListItemControl control=((ListItemModel)master.proxy).getListItemControl();
        int count=control==STOCK_CONTROL?0:control.getItemCount();
        while(master.clones.size()<count){W clone=row("ConnectionType",true);clone.paths(list.path);master.clones.add(clone);}
        ListItemTransfer transfer=((TemplateListModel)list.proxy).getListItemTransfer();
        for(int i=0;i<count;i++)transfer.transferData((ListItemModel)((W)master.clones.get(i)).proxy,0,i);
        Object[] late=LATER.toArray();LATER.clear();for(int i=0;i<late.length;i++)((Runnable)late[i]).run();
    }
    private static int count(){ListItemControl control=((ListItemModel)master.proxy).getListItemControl();return control==STOCK_CONTROL?-1:control.getItemCount();}
    private static W clone(int i){return (W)master.clones.get(i);}
    private static W press(int i){return clone(i).child("DropDownButton");}
    private static String label(int i){return press(i).child("TextLabel").text();}
    private static String value(int i){W v=press(i).child("CurrentConnectiontype");return v.visible()?v.text():"";}
    private static Object picture(int i){return press(i).child("ArrowGlowContainer").child("Arrow").props.get("image");}
    private static int find(String text){for(int i=0;i<count();i++)if(text.equals(label(i)))return i;throw new RuntimeException("no row "+text);}
    static final List LATER=new ArrayList();
    static final StockPage.Host HOST=new StockPage.Host(){
        public void enqueue(Runnable work){LATER.add(work);}
        public String locale(){return "de_DE";}
        public Hashtable status(){Hashtable h=new Hashtable();h.put("identity.installed","0.5.2.15");return h;}};
    private static ViewHandler handler(final W root){return (ViewHandler)Proxy.newProxyInstance(StockPageCheck.class.getClassLoader(),new Class[]{ViewHandler.class},
        new InvocationHandler(){public Object invoke(Object p,Method m,Object[] a){return m.getName().equals("getView")?root.proxy:null;}});}

    /** what the tile does to the radio: the value 19673 and the events fired */
    static final class FakeRadio implements Jump.Radio{
        int where;String did="";
        public int get(int id){if(id!=19673)throw new RuntimeException("id "+id);return where;}
        public void set(int id,int value){if(id!=19673)throw new RuntimeException("id "+id);where=value;did+="set"+value+" ";}
        public void fire(int event){did+="fire"+event+" ";}
    }
    /** 0.5.3.24/25: the tile of the main menu leads to our menu: the rule alone, then the whole way over the pages of the radio. */
    private static void jump(DesktopManagerImpl d,ScreenAreaDude stage,ViewHandler other){
        FakeRadio r=new FakeRadio();
        check(!Jump.running()&&Jump.step("Sm_B005",false)==Jump.END,"nobody asked: nothing is pressed");
        check(Jump.start(r)&&r.did.equals("set2 fire1234001688 ")&&r.where==2,"the tile: the radio's own way - 2 into 19673, then the event of the App-Connect tile: "+r.did);
        check(Jump.step("Sgm",false)==Jump.WAIT&&Jump.step(null,false)==Jump.WAIT&&r.where==2,"another page or none: wait, the value stays for the radio");
        r.where=0;      // the radio took the way and set its value back itself
        check(Jump.step("Ssm_5458",false)==Jump.WAIT&&Jump.step("Ssm_5458",true)==Jump.OPEN&&!Jump.running()&&r.did.equals("set2 fire1234001688 "),"the settings page: open when our row is ready, then the way is over; the value is not touched again");
        r=new FakeRadio();Jump.start(r);
        check(Jump.step("Sm_B005",false)==Jump.PRESS&&r.where==0&&Jump.step("Sm_B005",false)==Jump.WAIT,"the radio chose its overview: the button once, never twice, and our 2 is taken back");
        check(Jump.step("Ssm_5458",true)==Jump.OPEN&&r.where==0,"then the settings page");
        r=new FakeRadio();Jump.start(r);
        for(int i=1;i<Jump.LOOKS;i++)check(Jump.step("Sgm",false)==Jump.WAIT&&r.where==2,"waits "+i);
        check(Jump.step("Sgm",false)==Jump.END&&!Jump.running()&&r.where==0&&Jump.step("Sm_B005",false)==Jump.END,"after eight seconds nothing more is done and our 2 does not stay behind");
        r=new FakeRadio();Jump.start(r);Jump.stop();check(!Jump.running()&&r.where==0,"stopped: the value is back");
        r=new FakeRadio();r.where=1;
        check(!Jump.start(r)&&r.did.equals("")&&!Jump.running(),"the radio is on a way of its own (value not 0): nothing is written, nothing is fired");
        r=new FakeRadio();Jump.start(r);r.where=4;Jump.stop();
        check(r.where==4,"a value the radio wrote meanwhile is never overwritten");

        W button=new W("Btn_Setup",ButtonModel.class).set("visible",Boolean.TRUE).set("enabled",Boolean.TRUE).set("ParentsVisible",Boolean.TRUE).add(new W("SetupLabel",AbstractTextModel.class));
        W main=new W("Sm_B005",ViewModel.class).add(new W("ControlBar",ContainerModel.class).add(new W("Button_Container",ContainerModel.class).add(button)));
        main.paths(null);
        stage.enterView(new SmartViewHandler("Sgm",other));StockPage.look(d,HOST);
        stage.enterView(new SmartViewHandler("Sm_B005",handler(main)));StockPage.look(d,HOST);
        check(button.fired==0,"the App-Connect page without the tile: the button is left alone");
        // the way of the radio: straight to the settings page
        stage.enterView(new SmartViewHandler("Sgm",other));
        r=new FakeRadio();Jump.start(r);StockPage.look(d,HOST);
        check(button.fired==0&&Jump.running(),"the tile was pressed, the page of the radio is not there yet: wait");
        r.where=0;build(false,true);stage.enterView(new SmartViewHandler("Ssm_5458",handler(view)));StockPage.look(d,HOST);
        check(count()==17&&head.text().equals("CarPlay Einstellungen")&&!Jump.running()&&button.fired==0,"the settings page: our main page is open at once, no button was needed: "+count());
        StockPage.look(d,HOST);check(count()==17,"and it stays");
        check(String.valueOf(MenuBridge.log).indexOf("tile: our menu is open in the App-Connect settings")>=0,"the way is in the record");
        stage.enterView(new SmartViewHandler("Sgm",other));StockPage.look(d,HOST);
        // the radio chose its overview: the button leads on
        r=new FakeRadio();Jump.start(r);
        stage.enterView(new SmartViewHandler("Sm_B005",handler(main)));StockPage.look(d,HOST);StockPage.look(d,HOST);
        check(button.fired==1&&r.where==0,"the overview: its own button Settings reports released, once: "+button.fired);
        build(false,true);stage.enterView(new SmartViewHandler("Ssm_5458",handler(view)));StockPage.look(d,HOST);
        check(count()==17&&!Jump.running(),"then our main page: "+count());
        stage.enterView(new SmartViewHandler("Sgm",other));StockPage.look(d,HOST);

        // a button that is hidden or switched off is never pressed; the way ends
        button.set("enabled",Boolean.FALSE);button.fired=0;
        r=new FakeRadio();Jump.start(r);stage.enterView(new SmartViewHandler("Sm_B005",handler(main)));StockPage.look(d,HOST);
        check(button.fired==0&&!Jump.running()&&r.where==0,"a button that is switched off is not pressed");
        button.set("enabled",Boolean.TRUE).set("visible",Boolean.FALSE);
        r=new FakeRadio();Jump.start(r);StockPage.look(d,HOST);
        check(button.fired==0&&!Jump.running()&&r.where==0,"a hidden button is not pressed");
        W bare=new W("Sm_B005",ViewModel.class);bare.paths(null);
        r=new FakeRadio();Jump.start(r);stage.enterView(new SmartViewHandler("Sm_B005",handler(bare)));StockPage.look(d,HOST);
        check(!Jump.running()&&r.where==0&&String.valueOf(MenuBridge.log).indexOf("shows no button Settings")>=0,"a page without the button: the way ends with a note");
        stage.enterView(new SmartViewHandler("Sgm",other));StockPage.look(d,HOST);
    }

    public static void main(String[] ignored)throws Exception{
        File base=new File(System.getProperty("java.io.tmpdir"),"stockpage"+System.currentTimeMillis());
        File ram=new File(base,"ram"),fixed=new File(base,"fixed");
        check(ram.mkdirs()&&fixed.mkdirs(),"folders");
        MenuSettings.ramDir=ram.getPath();MenuSettings.fixedDir=fixed.getPath();MenuSettings.store=new File(base,"menu.conf").getPath();
        DesktopManagerImpl d=new DesktopManagerImpl();ScreenAreaDude stage=d.getScreenAreaDude("ScreenAreaStage");
        ViewHandler other=handler(new W("Sgm",ViewModel.class));

        // a radio that uses the row itself, and a page without the row: nothing is touched
        build(true,true);stage.enterView(new SmartViewHandler("Ssm_5458",handler(view)));StockPage.look(d,HOST);
        check(count()==-1&&((TemplateListModel)list.proxy).getListItemTransfer()==STOCK_TRANSFER&&back.listeners.isEmpty()&&head.text().equals("Einstellungen App-Connect"),"the row is in use: hands off");
        build(false,false);stage.enterView(new SmartViewHandler("Ssm_5458",handler(view)));StockPage.look(d,HOST);
        check(((TemplateListModel)list.proxy).getListItemTransfer()==STOCK_TRANSFER&&back.listeners.isEmpty()&&apps.visible(),"no such row: hands off");
        stage.enterView(new SmartViewHandler("Sgm",other));StockPage.look(d,HOST);

        // the page of the radio: one more row, everything else as it was
        build(false,true);stage.enterView(new SmartViewHandler("Ssm_5458",handler(view)));StockPage.look(d,HOST);
        check(count()==1&&master.visible()&&((Integer)master.props.get("limitation")).intValue()==-1,"one row more on the page of the radio");
        render();
        check("CarPlay Einstellungen".equals(label(0))&&"".equals(value(0))&&press(0).child("ScaleImage").visible()&&!press(0).child("ArrowGlowContainer").visible(),"the row: its name on the frame of the radio, no arrow of a list (0.5.3.3)");
        check(Boolean.FALSE.equals(press(0).props.get("openDropDown")),"the list of the radio behind the row stays shut");
        check(device.visible()&&apps.visible()&&head.text().equals("Einstellungen App-Connect")&&((Integer)back.mapping.get("released")).intValue()==7,"rows, title and back arrow of the radio untouched");

        // a press opens our main page in the same list
        press(0).tap();
        check(count()==17,"main page: 9 settings (0.5.3.22), 2 zoom rows (0.5.3.14), 4 headings, 2 further pages: "+count());
        check(!device.visible()&&!apps.visible()&&head.text().equals("CarPlay Einstellungen")&&((Integer)back.mapping.get("released")).intValue()==-1&&((Integer)back.mapping.get("clicked")).intValue()==-1,"rows of the radio hidden, our title, back arrow is ours");
        render();
        check("Karte im Kombi".equals(label(0))&&Boolean.FALSE.equals(clone(0).props.get("selectable"))&&!press(0).child("ScaleImage").visible()&&!press(0).child("ArrowGlowContainer").visible(),"a heading: no frame, no arrow, not to press");
        check(((Integer)press(0).child("TextLabel").props.get("x")).intValue()==20&&((Integer)press(1).child("TextLabel").props.get("x")).intValue()==38&&((Integer)press(1).child("TextLabel").props.get("width")).intValue()==702,"rows stand right of their heading");
        // 0.5.3.1: a name with nothing on its right uses the room of the value too (up to 440+300), and no line parts the row; a choice keeps the two columns
        check(((Integer)press(0).child("TextLabel").props.get("width")).intValue()==720&&!press(0).child("Separator").visible(),"a heading: the whole width, no line");
        check(!press(1).child("Separator").visible()&&!press(1).child("CurrentConnectiontype").visible(),"a switch: the whole width for its name, no line, no value");
        // 0.5.3.2: a heading is written in the colour of the page title; every other row keeps the colour the radio gave it
        check(press(0).child("TextLabel").props.get("colorForeground")==Color.WHITE&&press(1).child("TextLabel").props.get("colorForeground")==Color.BLACK,"a heading: the colour of the page title");
        // 0.5.3.3: a row to a further page is a plain button; the arrow stays with the choices
        check(!press(find("Erweitert")).child("ArrowGlowContainer").visible()&&!press(find("System")).child("ArrowGlowContainer").visible()&&press(find("Ansicht der Karte")).child("ArrowGlowContainer").visible(),"further pages: no arrow of a list");
        {W c=press(find("Ansicht der Karte"));check(((Integer)c.child("TextLabel").props.get("x")).intValue()==38&&((Integer)c.child("TextLabel").props.get("width")).intValue()==382&&c.child("Separator").visible(),"a choice: name left, line, value right - as the radio has it");}
        int map=find("CarPlay im Kombi anbieten");
        check(picture(map)==ON&&"".equals(value(map))&&((Image[])press(map).props.get("imagesState"))[0]==ON,"a switch that is on: the tick picture of the radio");
        press(map).tap();render();
        check(picture(map)==OFF&&"false".equals(MenuSettings.open(null).get("settings.cluster"))&&new File(base,"menu.conf").isFile(),"a press switches at once and it is stored");
        press(map).tap();render();
        check(picture(map)==ON&&"true".equals(MenuSettings.open(null).get("settings.cluster")),"and back on");
        // one press, fired twice by the radio within a moment, counts once
        {Object[] all=press(map).listeners.toArray();for(int i=0;i<all.length;i++)((OutEventListener)all[i]).outHMIEventFired("pressed");
            for(int k=0;k<2;k++){all=press(map).listeners.toArray();for(int i=0;i<all.length;i++)((OutEventListener)all[i]).outHMIEventFired("released");render();}
            check(picture(map)==OFF,"a double event of one press counts once");press(map).tap();render();}

        // a choice: its own page with the values, the chosen one ticked; a press takes it and goes back
        int view1=find("Ansicht der Karte");
        check("Automatisch".equals(value(view1))&&picture(view1)==ARROW,"a choice shows its value and the arrow (0.5.2.18: automatic as delivered)");
        press(view1).tap();check(count()==3&&head.text().equals("Ansicht der Karte"),"the values of the choice");render();
        check("Mit Anweisung".equals(label(0))&&picture(0)==OFF&&"Nur Karte".equals(label(1))&&picture(1)==OFF&&"Automatisch".equals(label(2))&&picture(2)==ON,"the chosen value is ticked");
        press(1).tap();check(count()==17&&head.text().equals("CarPlay Einstellungen"),"after the choice: back on the page");render();
        // 0.5.3.14: the two zoom rows: a press is one step, the page stays, nothing is stored
        {int zin=find("Kombi-Karte vergr\u00f6\u00dfern"),zout=find("Kombi-Karte verkleinern");int before=mst2.eu.cluster.MenuBridge.zoomed;
            check(zin>=0&&zout==zin+1&&"".equals(value(zin)),"zoom rows: both on the main page, one below the other, no value");
            press(zin).tap();render();check(mst2.eu.cluster.MenuBridge.zoomed==before+1&&count()==17&&head.text().equals("CarPlay Einstellungen"),"zoom in: one step, the page stays");
            press(zout).tap();render();press(zout).tap();render();check(mst2.eu.cluster.MenuBridge.zoomed==before-1&&count()==17,"zoom out: one step per press");}
        check("Nur Karte".equals(value(find("Ansicht der Karte")))&&"m".equals(MenuSettings.open(null).get("settings.mapview")),"the choice counts at once and is stored");

        // further pages and the information
        press(find("System")).tap();check(count()==2&&head.text().equals("System"),"page System");render();
        // reset asks first: one press alone changes nothing
        check("m".equals(MenuSettings.open(null).get("settings.mapview")),"before the reset: the chosen view");
        press(find("Einstellungen zur\u00fccksetzen")).tap();check(count()==2&&head.text().equals("Einstellungen zur\u00fccksetzen"),"reset asks on its own page");render();
        check("m".equals(MenuSettings.open(null).get("settings.mapview")),"asked only: nothing changed yet");
        press(find("Zur\u00fcck")).tap();check(count()==2&&head.text().equals("System")&&"m".equals(MenuSettings.open(null).get("settings.mapview")),"no: nothing changed");render();
        press(find("Einstellungen zur\u00fccksetzen")).tap();render();press(find("Einstellungen zur\u00fccksetzen")).tap();
        check(head.text().equals("System")&&"auto".equals(MenuSettings.open(null).get("settings.mapview")),"yes: the values of the package (the view automatic), and back on the page");render();
        press(find("Information")).tap();render();
        int version=find("Radio und Paket");
        check("0.5.2.15".equals(value(version))&&Boolean.FALSE.equals(clone(version).props.get("selectable")),"information: a value to read");
        back.tap();check(head.text().equals("System"),"back arrow: one page back");
        back.tap();check(head.text().equals("CarPlay Einstellungen")&&count()==17,"and one more");
        render();back.tap();
        check(count()==1&&device.visible()&&apps.visible()&&head.text().equals("Einstellungen App-Connect"),"back on the page of the radio: its rows and its title");
        check(((Integer)back.mapping.get("released")).intValue()==-1,"the press that led here must not leave the page too");
        StockPage.look(d,HOST);
        check(((Integer)back.mapping.get("released")).intValue()==7&&((Integer)back.mapping.get("clicked")).intValue()==9,"at the next look the radio has its back arrow again");
        render();

        // leaving the page: everything is as the radio made it
        press(0).tap();render();
        stage.enterView(new SmartViewHandler("Sgm",other));StockPage.look(d,HOST);
        check(count()==-1&&((TemplateListModel)list.proxy).getListItemTransfer()==STOCK_TRANSFER&&!master.visible()&&((Integer)master.props.get("limitation")).intValue()==1,"left: counter, transfer and the hidden row as before");
        check(device.visible()&&apps.visible()&&head.text().equals("Einstellungen App-Connect")&&((Integer)back.mapping.get("released")).intValue()==7&&back.listeners.isEmpty()&&view.listeners.isEmpty(),"left: rows, title, back arrow as before");
        for(int i=0;i<master.clones.size();i++){W p=press(i);
            check(p.listeners.isEmpty()&&clone(i).listeners.isEmpty()&&Boolean.TRUE.equals(p.props.get("openDropDown"))&&p.props.get("imagesState")==STATES&&Boolean.TRUE.equals(p.props.get("enabled")),"left: copy "+i+" button as before");
            check("Verbindungsart:".equals(p.child("TextLabel").text())&&"USB".equals(p.child("CurrentConnectiontype").text())&&p.child("CurrentConnectiontype").visible()&&p.child("ScaleImage").visible()
                &&p.child("ArrowGlowContainer").visible()&&p.child("Separator").visible()&&p.child("ArrowGlowContainer").child("Arrow").props.get("image")==ARROW&&Boolean.TRUE.equals(clone(i).props.get("selectable"))
                &&p.child("TextLabel").props.get("colorForeground")==Color.BLACK&&((Integer)p.child("TextLabel").props.get("x")).intValue()==20&&((Integer)p.child("TextLabel").props.get("width")).intValue()==400,"left: copy "+i+" texts, pictures and places as before");}
        // coming back starts on the page of the radio again
        stage.enterView(new SmartViewHandler("Ssm_5458",handler(view)));StockPage.look(d,HOST);
        check(count()==1&&head.text().equals("Einstellungen App-Connect"),"entered again: the page of the radio with our one row");
        // the radio says itself that the page is left
        {Object[] all=view.listeners.toArray();for(int i=0;i<all.length;i++)((OutEventListener)all[i]).outHMIEventFired("ViewLeft");}
        check(count()==-1&&!master.visible(),"the page says it is left: everything back at once");
        // 0.5.3.4: the debug record of the places, once for the page of the radio and once for a page of ours, with the names of the radio and numbers
        {String log=String.valueOf(MenuBridge.log);int home=log.indexOf("STOCK_PAGE_PLACES home list "),page=log.indexOf("STOCK_PAGE_PLACES page list ");
            check(home>=0&&log.indexOf("STOCK_PAGE_PLACES home",home+1)<0&&page>home&&log.indexOf("STOCK_PAGE_PLACES page",page+1)<0,"the places are recorded once each");
            check(log.indexOf("| ExternalApps shown ",home)>home&&log.indexOf("| copy 0 ",home)>home&&log.indexOf("1:TextLabel 20,0,",home)>home&&log.indexOf("1:CurrentConnectiontype hidden 440,0,300,0",home)>home,"with rows, parts and numbers: "+log);}
        jump(d,stage,other);
        StockPage.retire();
        check(MenuBridge.failures==0,"no failure: "+MenuBridge.log);
        System.out.println("STOCK PAGE TESTS PASSED ("+n+" checks)");
    }
}
