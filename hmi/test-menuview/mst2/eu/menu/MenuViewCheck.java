package mst2.eu.menu;
import de.vw.mib.desktop.internal.*;
import de.vw.mib.desktop.internal.viewhandler.SmartViewHandler;
import de.vw.mib.viewmanager.internal.ViewHandler;
import java.lang.reflect.*;
import mst2.eu.cluster.MenuBridge;
/** The main menu is found while voice control lies above it and after voice control was used once. */
public final class MenuViewCheck{
    private static int n;
    private static void check(boolean ok,String what){n++;if(!ok){System.out.println("FAILED: "+what+"\n"+MenuBridge.log);System.exit(1);}}
    private static ViewHandler handler(){return (ViewHandler)Proxy.newProxyInstance(MenuViewCheck.class.getClassLoader(),new Class[]{ViewHandler.class},
        new InvocationHandler(){public Object invoke(Object p,Method m,Object[] a){return null;}});}
    /* stand-ins of widgets: a name, children, and for a list its count and kind */
    private static Object widget(final String name,final Class kind,final Object[] children,final int items,final boolean dynamic){
        return Proxy.newProxyInstance(MenuViewCheck.class.getClassLoader(),new Class[]{kind},new InvocationHandler(){public Object invoke(Object p,Method m,Object[] a){
            String w=m.getName();
            if(w.equals("get_name"))return name;
            if(w.equals("getChildren")&&(a==null||a.length==0)){de.vw.mib.widgets.models.WidgetModel[] c=new de.vw.mib.widgets.models.WidgetModel[children.length];for(int i=0;i<c.length;i++)c[i]=(de.vw.mib.widgets.models.WidgetModel)children[i];return c;}
            if(w.equals("get_itemCount"))return new Integer(items);
            if(w.equals("isDynamic"))return dynamic?Boolean.TRUE:Boolean.FALSE;
            if(w.equals("hashCode"))return new Integer(System.identityHashCode(p));
            if(w.equals("equals"))return p==a[0]?Boolean.TRUE:Boolean.FALSE;
            if(w.equals("toString"))return "stand-in "+name;
            Class r=m.getReturnType();return r==Boolean.TYPE?(Object)Boolean.FALSE:r==Integer.TYPE?(Object)new Integer(0):null;}});}
    private static void survey(DesktopManagerImpl d){
        Class W=de.vw.mib.widgets.models.WidgetModel.class,C=de.vw.mib.widgets.models.ContainerModel.class,L=de.vw.mib.widgets.models.TemplateListModel.class;
        Object[] none=new Object[0];
        Object rows=widget("WidgetList",L,new Object[]{widget("ListItemSetup",C,none,0,false),widget("Mr Smith's phone",W,none,0,false)},7,false);
        Object many=widget("FlowList 2",L,new Object[]{widget("a",W,none,0,false),widget("b",W,none,0,false),widget("c",W,none,0,false),widget("d",W,none,0,false),widget("e",W,none,0,false),
            widget("f",W,none,0,false),widget("g",W,none,0,false),widget("h",W,none,0,false),widget("i",W,none,0,false),widget("j",W,none,0,false)},3,true);
        Object root=widget("Ssm",C,new Object[]{widget("Header",W,none,0,false),widget("Body",C,new Object[]{rows,many},0,false)},0,false);
        String line=ViewSurvey.line("Ssm_5458",(de.vw.mib.widgets.models.WidgetModel)root);
        check(line.startsWith("Ssm_5458 | list WidgetList ")&&line.indexOf(" items=7 fixed rows: ListItemSetup/")>0,"a list with its row template: "+line);
        check(line.indexOf("Mr_Smith?s_phone/")>0&&line.indexOf("Smith's")<0,"odd signs of a name are cut: "+line);
        check(line.indexOf(" | list FlowList_2 ")>0&&line.indexOf(" items=3 dynamic rows: a/")>0&&line.indexOf(" h/")>0&&line.indexOf(" i/")<0&&line.endsWith(" +2"),"second list, at most eight rows: "+line);
        check(ViewSurvey.line("X",null).equals("X no view")&&ViewSurvey.line("X",(de.vw.mib.widgets.models.WidgetModel)widget("Header",W,none,0,false)).equals("X no list"),"no view, no list");
        check(ViewSurvey.safe("abcdefghijklmnopqrstuvwxyz0123456789ABCDEF").length()==32&&ViewSurvey.safe(null).equals("-")&&ViewSurvey.safe("").equals("-"),"names are short");
        String before=MenuBridge.log;MenuBridge.debug=false;
        d.getScreenAreaDude("ScreenAreaStage").enterView(new SmartViewHandler("Ssm_5458",handler()));
        ViewSurvey.look(d);check(MenuBridge.log.equals(before),"without the debug file nothing is looked at or written");
        MenuBridge.debug=true;ViewSurvey.look(d);check(MenuBridge.log.equals(before+"menu: VIEW Ssm_5458 no view\n"),"with the debug file the screen is written: "+MenuBridge.log);
        ViewSurvey.look(d);ViewSurvey.look(d);check(MenuBridge.log.equals(before+"menu: VIEW Ssm_5458 no view\n"),"once, not twice a second");
        d.getScreenAreaDude("ScreenAreaStage").enterView(new SmartViewHandler("Other",handler()));ViewSurvey.look(d);
        d.getScreenAreaDude("ScreenAreaStage").enterView(new SmartViewHandler("Ssm_5458",handler()));ViewSurvey.look(d);
        check(MenuBridge.log.equals(before+"menu: VIEW Ssm_5458 no view\nmenu: VIEW Other no view\n"),"a screen opened again is not written again: "+MenuBridge.log);
        for(int i=0;i<60;i++){d.getScreenAreaDude("ScreenAreaStage").enterView(new SmartViewHandler("V"+i,handler()));ViewSurvey.look(d);}
        int lines=0;for(int i=0;i<MenuBridge.log.length();i++)if(MenuBridge.log.startsWith("menu: VIEW ",i))lines++;
        check(lines==ViewSurvey.MAX_VIEWS,"the record ends after "+ViewSurvey.MAX_VIEWS+" screens: "+lines);
        check(MenuBridge.failures==0,"no failure");MenuBridge.debug=false;
    }
    public static void main(String[] args){
        DesktopManagerImpl d=new DesktopManagerImpl();check(MenuView.find(d)==null,"nothing on the screen yet");
        ViewHandler menu=handler();SmartViewHandler sgm=new SmartViewHandler("Sgm",menu),radio=new SmartViewHandler("RadioMain",handler()),voice=new SmartViewHandler("SpeechMain",handler());
        ScreenAreaDude stage=d.getScreenAreaDude("ScreenAreaStage");stage.enterView(radio);check(MenuView.find(d)==null,"another screen");
        stage.enterView(sgm);MenuView v=MenuView.find(d);check(v!=null&&v.handler==menu&&v.name.equals("Sgm"),"main menu as before");check(MenuBridge.log.length()==0,"nothing to tell");
        ScreenAreaDude speech=d.getScreenAreaDude("ScreenAreaSpeech");speech.enterView(voice);
        v=MenuView.find(d);check(v!=null&&v.handler==menu,"voice control above the menu");
        speech.enterView(null);check("".equals(d.getCurrentViewName()),"the radio answers with an empty name from now on");
        v=MenuView.find(d);check(v!=null&&v.handler==menu&&v.name.equals("Sgm"),"after voice control");
        stage.enterView(radio);check(MenuView.find(d)==null,"menu left after voice control");
        stage.enterView(new SmartViewHandler("Fds",menu));v=MenuView.find(d);check(v!=null&&v.name.equals("Fds"),"the other kind of main menu");
        stage.enterView(new SmartViewHandler("Sgm",null));check(MenuView.find(d)==null,"no view behind the name");
        check(MenuBridge.failures==0&&MenuBridge.log.equals("menu: MENU_UNDER_LAYER above it: 'SpeechMain'\n"),"told once: "+MenuBridge.log);
        check(SkinBuilds.known("BH29.319.115-201909261449")&&SkinBuilds.is0879("BH29.319.115-201909261449"),"the build of P0879D gets the menu");
        check(SkinBuilds.known("BH29.319.120-202003251528")&&!SkinBuilds.is0879("BH29.319.120-202003251528"),"the build of P0883D gets the menu, without the 0879 resource table");
        check(!SkinBuilds.known("BH29.319.58-201801171200")&&!SkinBuilds.known("H29.319.120-202003251528")&&!SkinBuilds.known(null)&&!SkinBuilds.known(""),"no other build gets the menu");
        survey(d);
        System.out.println("MENU VIEW TESTS PASSED ("+n+" checks)");
    }
}
