package mst2.eu.menu;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

public final class MenuSettingsCheck {
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    private static void put(File file,String text)throws Exception{FileOutputStream out=new FileOutputStream(file);out.write(text.getBytes("ISO-8859-1"));out.close();}
    private static String get(File file)throws Exception{if(!file.isFile())return null;FileInputStream in=new FileInputStream(file);byte[] b=new byte[64];int n=in.read(b);in.close();return n<=0?"":new String(b,0,n,"ISO-8859-1");}
    public static void main(String[] ignored)throws Exception{
        File base=new File(System.getProperty("java.io.tmpdir"),"menucheck"+System.currentTimeMillis());
        File ram=new File(base,"ram"),fixed=new File(base,"fixed");
        ok(ram.mkdirs()&&fixed.mkdirs(),"folders");
        MenuSettings.ramDir=ram.getPath();MenuSettings.fixedDir=fixed.getPath();MenuSettings.store=new File(base,"menu.conf").getPath();
        // defaults without any file
        MenuSettings s=MenuSettings.open(null);
        ok("false".equals(s.get("settings.map"))&&"true".equals(s.get("settings.eta"))&&"t".equals(s.get("settings.layout"))&&"true".equals(s.get("settings.cluster"))
            &&"true".equals(s.get("settings.arrows"))&&"false".equals(s.get("settings.own_stream"))&&"true".equals(s.get("settings.nowplaying"))&&"true".equals(s.get("settings.cover"))&&"true".equals(s.get("settings.prescale"))&&"true".equals(s.get("settings.guard"))&&"false".equals(s.get("settings.neon"))&&"false".equals(s.get("settings.limit"))&&"0".equals(s.get("settings.stage"))&&"true".equals(s.get("settings.extern")),"defaults");
        s.set("settings.stage","9");ok(!s.isDirty(),"unknown stage is ignored");s.set("settings.stage","3");ok(s.isDirty()&&"3".equals(s.get("settings.stage")),"stage choice");s.discard();
        ok(MenuSettings.choices("settings.stage").length==7&&MenuSettings.choices("settings.layout").length==3,"choices per row");
        ok(!s.isDirty()&&s.get("settings.unknown")==null&&!s.canEdit("settings.unknown")&&s.canEdit("settings.map"),"fresh draft");
        // the copy in the own folder counts, the RAM file wins
        put(new File(fixed,"cards.mode"),"m\n");put(new File(fixed,"carplay.cluster"),"off\n");put(new File(ram,"mst2-eu-carplay.cluster"),"on\n");
        put(new File(fixed,"feat-arrows"),"0\n");   // a RAM-only switch is never read from the own folder
        s=MenuSettings.open(null);
        ok("true".equals(s.get("settings.map"))&&"true".equals(s.get("settings.cluster"))&&"true".equals(s.get("settings.arrows")),"fixed copy and RAM order");
        // change, discard, change, save
        s.set("settings.map","false");ok(s.isDirty(),"dirty");s.discard();ok(!s.isDirty()&&"true".equals(s.get("settings.map")),"discard");
        s.set("settings.layout","x");s.set("settings.eta","maybe");ok(!s.isDirty(),"invalid values are ignored");
        s.set("settings.layout","r");s.set("settings.eta","false");s.set("settings.arrows","false");s.set("settings.own_stream","true");s.set("settings.street_current","true");
        ok(s.requestApply()&&!s.isDirty()&&s.error()==null&&MenuSettings.IDLE.equals(s.applyState()),"save");
        ok("r\n".equals(get(new File(ram,"mst2-eu-layout.mode")))&&"0\n".equals(get(new File(ram,"mst2-eu-eta.mode")))&&"0\n".equals(get(new File(ram,"mst2-eu-feat-arrows")))
            &&"c\n".equals(get(new File(ram,"mst2-eu-feat-turnto")))&&"m\n".equals(get(new File(ram,"mst2-eu-cards.mode")))&&new File(ram,"mst2-eu-carrier.off").exists(),"RAM files written");
        ok("m\n".equals(get(new File(fixed,"cards.mode"))),"the own folder is never written");
        // a restart: RAM empty, restore puts the values back
        File[] old=ram.listFiles();for(int i=0;i<old.length;i++)old[i].delete();
        ok(MenuSettings.restore()==MenuSettings.TABLE.length,"restore count");
        s=MenuSettings.open(null);
        ok("r".equals(s.get("settings.layout"))&&"false".equals(s.get("settings.eta"))&&"true".equals(s.get("settings.own_stream"))&&"true".equals(s.get("settings.street_current")),"restored values");
        // switching the presence switch off removes the file
        s.set("settings.own_stream","false");ok(s.requestApply()&&!new File(ram,"mst2-eu-carrier.off").exists(),"presence switch off");
        // a damaged store does no harm
        put(new File(MenuSettings.store),"settings.layout=zz\nrubbish\n=x\nsettings.unknown=true\nsettings.eta=true\n");
        ok(MenuSettings.restore()==1&&"1\n".equals(get(new File(ram,"mst2-eu-eta.mode")))&&"r\n".equals(get(new File(ram,"mst2-eu-layout.mode"))),"damaged store");
        // no store at all, and a store that cannot be written
        new File(MenuSettings.store).delete();ok(MenuSettings.restore()==0,"no store");
        MenuSettings.store=new File(new File(base,"missing"),"menu.conf").getPath();
        s=MenuSettings.open(null);s.set("settings.eta","false");
        ok(!s.requestApply()&&"error.not_kept".equals(s.error())&&"0\n".equals(get(new File(ram,"mst2-eu-eta.mode"))),"not kept: RAM written, error told");
        // texts: every key the catalog names exists in both languages
        for(int i=0;i<MenuCatalog.ITEMS.length;i++){
            String[] item=MenuCatalog.ITEMS[i];
            ok(item.length==7,"item columns");
            ok(!MenuCatalog.text(item[1],"de").equals(item[1])&&!MenuCatalog.text(item[1],"en").equals(item[1]),"label "+item[1]);
            if("page".equals(item[2]))MenuCatalog.title(item[3]);
            else if(!"value".equals(item[2]))ok(s.canEdit(item[3]),"setting "+item[3]);
        }
        ok("de".equals(MenuCatalog.language("de_DE"))&&"en".equals(MenuCatalog.language(null))&&"en".equals(MenuCatalog.language("fr_FR")),"language");
        System.out.println("MENU SETTINGS TESTS PASSED");
    }
}
