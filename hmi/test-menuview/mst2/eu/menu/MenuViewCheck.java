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
        System.out.println("MENU VIEW TESTS PASSED ("+n+" checks)");
    }
}
