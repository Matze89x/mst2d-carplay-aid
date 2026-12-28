package mst2.eu.menu;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

public final class MenuSettingsCheck {
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    private static void put(File file,String text)throws Exception{FileOutputStream out=new FileOutputStream(file);out.write(text.getBytes("ISO-8859-1"));out.close();}
    private static String get(File file)throws Exception{if(!file.isFile())return null;FileInputStream in=new FileInputStream(file);byte[] b=new byte[4096];int n=in.read(b);in.close();return n<=0?"":new String(b,0,n,"ISO-8859-1");}
    public static void main(String[] ignored)throws Exception{
        File base=new File(System.getProperty("java.io.tmpdir"),"menucheck"+System.currentTimeMillis());
        File ram=new File(base,"ram"),fixed=new File(base,"fixed");
        ok(ram.mkdirs()&&fixed.mkdirs(),"folders");
        MenuSettings.ramDir=ram.getPath();MenuSettings.fixedDir=fixed.getPath();MenuSettings.store=new File(base,"menu.conf").getPath();
        // defaults without any file
        MenuSettings s=MenuSettings.open(null);
        ok("c".equals(s.get("settings.map_view"))&&"true".equals(s.get("settings.eta"))&&"t".equals(s.get("settings.layout"))&&"true".equals(s.get("settings.cluster"))
            &&"true".equals(s.get("settings.arrows"))&&"true".equals(s.get("settings.nowplaying"))&&"true".equals(s.get("settings.cover"))&&"h".equals(s.get("settings.view_key"))&&"g".equals(s.get("settings.text")),"defaults");
        s.set("settings.layout","9");ok(!s.isDirty(),"unknown choice is ignored");
        ok(!s.isDirty()&&s.get("settings.unknown")==null&&!s.canEdit("settings.unknown")&&s.canEdit("settings.map_view"),"fresh draft");
        // the copy in the own folder counts, the RAM file wins
        put(new File(fixed,"cards.mode"),"m\n");put(new File(fixed,"carplay.cluster"),"off\n");put(new File(ram,"mst2-eu-carplay.cluster"),"on\n");
        put(new File(fixed,"feat-arrows"),"0\n");   // a RAM-only switch is never read from the own folder
        s=MenuSettings.open(null);
        ok("m".equals(s.get("settings.map_view"))&&"true".equals(s.get("settings.cluster"))&&"true".equals(s.get("settings.arrows")),"fixed copy and RAM order");
        // change, discard, change, save
        s.set("settings.map_view","c");ok(s.isDirty(),"dirty");s.discard();ok(!s.isDirty()&&"m".equals(s.get("settings.map_view")),"discard");
        s.set("settings.layout","x");s.set("settings.eta","maybe");ok(!s.isDirty(),"invalid values are ignored");
        s.set("settings.layout","r");s.set("settings.eta","false");s.set("settings.arrows","false");s.set("settings.direct","true");s.set("settings.text","o");
        ok(s.requestApply()&&!s.isDirty()&&s.error()==null&&MenuSettings.IDLE.equals(s.applyState()),"save");
        ok("r\n".equals(get(new File(ram,"mst2-eu-layout.mode")))&&"0\n".equals(get(new File(ram,"mst2-eu-eta.mode")))&&"0\n".equals(get(new File(ram,"mst2-eu-feat-arrows")))
            &&"c\n".equals(get(new File(ram,"mst2-eu-feat-turnto")))&&get(new File(ram,"mst2-eu-cards.mode"))==null&&new File(ram,"mst2-eu-feat-direct").exists(),"RAM files written, only the changed ones");
        ok("m\n".equals(get(new File(fixed,"cards.mode"))),"the own folder is never written");
        // a restart: RAM empty, restore puts the values back
        File[] old=ram.listFiles();for(int i=0;i<old.length;i++)old[i].delete();
        ok(MenuSettings.restore()==MenuSettings.TABLE.length&&"m\n".equals(get(new File(ram,"mst2-eu-cards.mode"))),"restore count");
        s=MenuSettings.open(null);
        ok("r".equals(s.get("settings.layout"))&&"false".equals(s.get("settings.eta"))&&"true".equals(s.get("settings.direct"))&&"o".equals(s.get("settings.text")),"restored values");
        // the colours of the map: the first letter is what the native part reads
        ok("auto".equals(s.get("settings.night")),"colours default");s.set("settings.night","day");ok(s.requestApply()&&"day\n".equals(get(new File(ram,"mst2-eu-feat-night"))),"always light");
        s.set("settings.night","night");ok(s.requestApply()&&"night\n".equals(get(new File(ram,"mst2-eu-feat-night")))&&"night".equals(MenuSettings.open(null).get("settings.night")),"always dark");
        s.set("settings.night","auto");ok(s.requestApply()&&"auto\n".equals(get(new File(ram,"mst2-eu-feat-night")))&&!s.takeReconnect(),"by itself, without a new connection");
        // switching the presence switch off removes the file
        s.set("settings.direct","false");ok(s.requestApply()&&!new File(ram,"mst2-eu-feat-direct").exists(),"presence switch off");
        // the view: a whole display file, no file for the normal one, the installed file is not taken for a view
        put(new File(fixed,"display.conf"),"width=1010\n");s=MenuSettings.open(null);
        File view=new File(ram,"mst2-eu-display.conf");
        ok("w".equals(s.get("settings.view"))&&"n".equals(s.get("settings.zoom"))&&"false".equals(s.get("settings.direct"))&&!view.exists(),"view default");
        String[] views=MenuSettings.choices("settings.view");
        for(int i=1;i<views.length;i++){
            s.set("settings.view",views[i]);ok(s.requestApply()&&get(view).startsWith("# view="+views[i]+" fps=20\nwidth=800\nheight=480\nmm_w="),"view "+views[i]);
            ok(views[i].equals(MenuSettings.open(null).get("settings.view")),"view read back "+views[i]);
            if(System.getProperty("viewdir")!=null){byte[] all=new byte[600];FileInputStream in=new FileInputStream(view);int n=in.read(all);in.close();put(new File(System.getProperty("viewdir"),"view-"+views[i]+".conf"),new String(all,0,n,"ISO-8859-1"));}
        }
        view.delete();MenuSettings.restore();ok(view.exists(),"view restored");
        // view and rate share the file: each keeps what the other says, also after a restart
        s=MenuSettings.open(null);ok("20".equals(s.get("settings.fps")),"rate default");
        String[] rates=MenuSettings.choices("settings.fps");
        for(int i=0;i<rates.length;i++){
            s.set("settings.view","z");s.set("settings.fps",rates[i]);ok(s.requestApply()&&get(view).startsWith("# view=z fps="+rates[i]+"\n")&&get(view).endsWith("\nfps="+rates[i]+"\n"),"rate "+rates[i]);
            ok(rates[i].equals(MenuSettings.open(null).get("settings.fps"))&&"z".equals(MenuSettings.open(null).get("settings.view")),"rate read back "+rates[i]);
            view.delete();MenuSettings.restore();ok(rates[i].equals("20")?get(view).startsWith("# view=z fps=20\n"):get(view).startsWith("# view=z fps="+rates[i]+"\n"),"rate restored "+rates[i]);
        }
        s.set("settings.view","w");s.set("settings.fps","15");ok(s.requestApply()&&get(view).startsWith("# view=w fps=15\n"),"normal view with another rate keeps the file");
        s.set("settings.fps","99");ok("15".equals(s.get("settings.fps")),"unknown rate ignored");
        s.set("settings.fps","20");ok(s.requestApply()&&!view.exists(),"both normal: no file");
        put(view,"# view=z\nwidth=1010\n");s=MenuSettings.open(null);ok("z".equals(s.get("settings.view"))&&"20".equals(s.get("settings.fps")),"file of the version before");
        s=MenuSettings.open(null);s.set("settings.view","w");s.set("settings.zoom","u");s.set("settings.direct","true");
        ok(s.requestApply()&&!view.exists()&&"u\n".equals(get(new File(ram,"mst2-eu-feat-zoom")))&&new File(ram,"mst2-eu-feat-direct").exists(),"view back to normal, zoom, direct");
        ok(new File(ram,"mst2-eu-feat-direct").delete()&&MenuSettings.restore()>0&&new File(ram,"mst2-eu-feat-direct").exists(),"the direct way comes back after a restart");
        // one row for the text, two files
        File whole=new File(ram,"mst2-eu-feat-fulltext"),street=new File(ram,"mst2-eu-feat-turnto");
        String[][] texts={{"g","1\n","t\n"},{"j","0\n","t\n"},{"o","0\n","c\n"}};
        for(int i=0;i<texts.length;i++){
            s.set("settings.text",texts[i][0]);ok(s.requestApply()&&texts[i][1].equals(get(whole))&&texts[i][2].equals(get(street))&&texts[i][0].equals(MenuSettings.open(null).get("settings.text")),"text "+texts[i][0]);
            whole.delete();street.delete();ok(MenuSettings.restore()>0&&texts[i][0].equals(MenuSettings.open(null).get("settings.text")),"text after a restart "+texts[i][0]);
        }
        s.set("settings.text","g");s.requestApply();
        File lines=new File(ram,"mst2-eu-feat-lines");
        ok("a".equals(s.get("settings.long_text"))&&"a\n".equals(get(lines)),"long texts in turn by default");
        s.set("settings.long_text","f");ok("a".equals(s.get("settings.long_text")),"a way of the version before is not taken");
        s.set("settings.long_text","e");ok(s.requestApply()&&"e\n".equals(get(lines))&&lines.delete()&&MenuSettings.restore()>0&&"e\n".equals(get(lines)),"one line comes back after a restart");
        // the file the version before left behind: its row "settings.lines" (e was its default) must not switch the new way off
        put(new File(MenuSettings.store),"settings.lines=e\nsettings.eta=false\n");lines.delete();
        ok(MenuSettings.restore()==1&&!lines.exists()&&"a".equals(MenuSettings.open(null).get("settings.long_text")),"old row for long texts is ignored");
        File menuLanguage=new File(ram,"mst2-eu-menu-language");String[] languages=MenuSettings.choices("settings.language");
        ok(languages.length==4&&"auto".equals(MenuSettings.open(null).get("settings.language")),"language default");
        for(int i=0;i<languages.length;i++){
            s.set("settings.language",languages[i]);ok(s.requestApply()&&menuLanguage.delete()&&MenuSettings.restore()>0&&languages[i].equals(MenuSettings.open(null).get("settings.language")),"language "+languages[i]+" comes back after a restart");
        }
        File screen=new File(ram,"mst2-eu-feat-mediascreen");
        s.set("settings.mediascreen","false");ok(s.requestApply()&&"0\n".equals(get(screen))&&"false".equals(MenuSettings.open(null).get("settings.mediascreen")),"media screen off");
        // Save tells once when the phone has to connect again
        s=MenuSettings.open(null);s.takeReconnect();s.set("settings.eta","true");ok(s.requestApply()&&!s.takeReconnect(),"no new connection for a live setting");
        String[][] slow={{"settings.view","k"},{"settings.fps","10"},{"settings.cluster","false"}};
        for(int i=0;i<slow.length;i++){
            String was=(String)s.get(slow[i][0]);
            s.set(slow[i][0],slow[i][1]);ok(s.requestApply()&&s.takeReconnect()&&!s.takeReconnect(),"new connection for "+slow[i][0]);
            s.set(slow[i][0],slow[i][1]);ok(s.requestApply()&&!s.takeReconnect(),"same value again: none");
            s.set(slow[i][0],was);ok(s.requestApply()&&s.takeReconnect(),"and back");
        }
        // the map options never need a new connection
        s.set("settings.layout","l");ok(s.requestApply()&&!s.takeReconnect(),"another place");
        s.set("settings.layout","t");ok(s.requestApply()&&!s.takeReconnect(),"and back");
        s.set("settings.arrows","false");ok(s.requestApply()&&!s.takeReconnect(),"arrows are not a matter of the phone");s.set("settings.arrows","true");s.requestApply();s.takeReconnect();
        ok(MenuSettings.display("w","20").indexOf("width=800\nheight=480\nmm_w=193\nmm_h=116\nsafe_x=127\nsafe_y=52\nsafe_w=546\nsafe_h=346\n")>0&&MenuSettings.display("v","20").indexOf("safe_w=546\n")>0&&MenuSettings.display("k","20").indexOf("safe_x=270\nsafe_y=52\nsafe_w=260\n")>0,"the views keep the window of the 12.3 inch cluster");
        // both clusters in one package: the numbers follow the kind the video part wrote
        {
            String[] real=MenuSettings.aidFiles;
            File now=new File(ram,"aid-now"),kept=new File(ram,"aid-kept");
            MenuSettings.aidFiles=new String[]{now.getPath(),kept.getPath()};
            ok(MenuSettings.aid()==1&&"20".equals(MenuSettings.rate()),"no file: the 12.3 inch cluster");
            java.io.FileOutputStream o=new java.io.FileOutputStream(kept);o.write('2');o.close();
            ok(MenuSettings.aid()==2&&"15".equals(MenuSettings.rate()),"kept from before: the 10.25 inch cluster, 15 pictures");
            ok(MenuSettings.display("w","10").indexOf("width=1010\nheight=376\nmm_w=244\nmm_h=91\nsafe_x=0\nsafe_y=38\nsafe_w=1010\nsafe_h=262\nfps=10")>0,"its numbers");
            ok(MenuSettings.display("z","12").indexOf("mm_w=317\nmm_h=118\nsafe_x=375\nsafe_y=38\nsafe_w=260\nsafe_h=298\nfps=12")>0,"more map and centred for it");
            o=new java.io.FileOutputStream(now);o.write('1');o.write('\n');o.close();
            ok(MenuSettings.aid()==1&&MenuSettings.display("w","20").indexOf("width=800\n")>0,"what was recognised now wins over what was kept");
            now.delete();kept.delete();MenuSettings.aidFiles=real;
        }
        // the key of the steering wheel changes the same setting as the menu, and it is kept
        File cards=new File(ram,"mst2-eu-cards.mode"),eta=new File(ram,"mst2-eu-eta.mode");
        s.set("settings.map_view","c");s.set("settings.eta","true");s.set("settings.layout","l");s.requestApply();
        ok(!MenuSettings.flipView()&&"m\n".equals(get(cards))&&"1\n".equals(get(eta))&&"l\n".equals(get(new File(ram,"mst2-eu-layout.mode"))),"key: map alone, the rest stays");
        ok("m".equals(MenuSettings.open(null).get("settings.map_view"))&&cards.delete()&&MenuSettings.restore()>10&&"m\n".equals(get(cards)),"kept");
        s.set("settings.layout","r");ok(s.requestApply()&&"m\n".equals(get(cards))&&"m".equals(s.get("settings.map_view"))&&get(new File(MenuSettings.store)).indexOf("settings.map_view=m\n")>=0,"an open menu does not undo the key");
        ok(MenuSettings.flipView()&&"c\n".equals(get(cards))&&get(new File(MenuSettings.store)).indexOf("settings.map_view=c\n")>=0&&get(new File(MenuSettings.store)).indexOf("settings.map_view=m")<0,"and back");
        s=MenuSettings.open(null);s.set("settings.map_view","m");MenuSettings.flipView();ok(s.requestApply()&&"m\n".equals(get(cards)),"the owner's choice in the menu wins");
        // the file of the version before: names that are gone are not written, the others are taken over
        File[] all0=ram.listFiles();for(int i=0;i<all0.length;i++)all0[i].delete();
        put(new File(MenuSettings.store),"settings.map=false\nsettings.layout=l\nsettings.speedlimit=true\nsettings.byview=true\nsettings.street_current=false\nsettings.full_text=true\nsettings.refresh=s\nsettings.card_way=q\nsettings.viewkey=g\nsettings.stage=0\nsettings.limit=true\nsettings.zoom=u\nlearned.viewkey=13/78/s\n");
        ok(MenuSettings.restore()==3&&"c\n".equals(get(cards))&&ram.listFiles().length==3&&!new File(ram,"mst2-eu-feat-refresh").exists(),"file of mapa8, the way of mapa10 is gone");s=MenuSettings.open(null);
        ok("h".equals(s.get("settings.view_key"))&&"u".equals(s.get("settings.zoom"))&&"g".equals(s.get("settings.text")),"new defaults");
        put(new File(MenuSettings.store),"settings.map=true\nsettings.street_current=true\nsettings.full_text=false\n");ok(MenuSettings.restore()==2&&"m\n".equals(get(cards))&&"o".equals(MenuSettings.open(null).get("settings.text")),"map alone and current street of the version before");
        ok(MenuSettings.flipView()&&get(new File(MenuSettings.store)).indexOf("settings.map=")<0,"the old name goes with the first change");
        s.set("settings.map_view","c");s.set("settings.eta","true");s.set("settings.layout","r");s.requestApply();
        // a damaged store does no harm
        put(new File(MenuSettings.store),"settings.layout=zz\nrubbish\n=x\nsettings.unknown=true\nsettings.eta=true\n");
        ok(MenuSettings.restore()==1&&"1\n".equals(get(new File(ram,"mst2-eu-eta.mode")))&&"r\n".equals(get(new File(ram,"mst2-eu-layout.mode"))),"damaged store");
        // no store at all, and a store that cannot be written
        new File(MenuSettings.store).delete();ok(MenuSettings.restore()==0,"no store");
        MenuSettings.store=new File(new File(base,"missing"),"menu.conf").getPath();
        s=MenuSettings.open(null);s.set("settings.eta","false");
        ok(!s.requestApply()&&"error.not_kept".equals(s.error())&&"0\n".equals(get(new File(ram,"mst2-eu-eta.mode"))),"not kept: RAM written, error told");
        // the choices of one row are told apart by their first letter
        for(int i=0;i<MenuSettings.TABLE.length;i++){
            String[] all=MenuSettings.choices((String)MenuSettings.TABLE[i][0]);
            if("settings.fps".equals(MenuSettings.TABLE[i][0]))continue;
            for(int a=0;a<all.length;a++)for(int b=a+1;b<all.length;b++)ok(all[a].charAt(0)!=all[b].charAt(0),"choices "+MenuSettings.TABLE[i][0]);
        }
        // texts: every row has all three languages, every key is there once, every choice has a name
        for(int i=0;i<MenuCatalog.TEXT.length;i++){
            String[] row=MenuCatalog.TEXT[i];ok(row.length==4,"columns of "+row[0]);
            ok((row[1].length()==0)==(row[2].length()==0)&&(row[1].length()==0)==(row[3].length()==0),"a language is missing: "+row[0]);
            for(int k=i+1;k<MenuCatalog.TEXT.length;k++)ok(!row[0].equals(MenuCatalog.TEXT[k][0]),"twice: "+row[0]);
        }
        for(int i=0;i<MenuSettings.TABLE.length;i++){
            String[] all=MenuSettings.choices((String)MenuSettings.TABLE[i][0]);
            for(int a=0;a<all.length;a++)ok(!MenuCatalog.text("choice."+all[a],"pl").equals("choice."+all[a]),"name of choice "+all[a]);
        }
        // every setting has exactly one row, every page is reached from the first one
        for(int i=0;i<MenuSettings.TABLE.length;i++){int n=0;for(int k=0;k<MenuCatalog.ITEMS.length;k++)if(MenuCatalog.ITEMS[k][3].equals(MenuSettings.TABLE[i][0]))n++;ok(n==1,"rows of "+MenuSettings.TABLE[i][0]+": "+n);}
        for(int i=1;i<MenuCatalog.PAGES.length;i++){int n=0;for(int k=0;k<MenuCatalog.ITEMS.length;k++)if("page".equals(MenuCatalog.ITEMS[k][2])&&MenuCatalog.ITEMS[k][3].equals(MenuCatalog.PAGES[i][0]))n++;ok(n==1,"way to "+MenuCatalog.PAGES[i][0]);}
        // no text without a use
        for(int i=0;i<MenuCatalog.TEXT.length;i++){String k=MenuCatalog.TEXT[i][0];if(!k.startsWith("setting.")&&!k.startsWith("short."))continue;boolean used=false;for(int a=0;a<MenuCatalog.ITEMS.length;a++)if(MenuCatalog.ITEMS[a][1].equals(k)||MenuCatalog.ITEMS[a][6].equals(k))used=true;ok(used,"unused text "+k);}
        // every key the catalog names exists
        for(int i=0;i<MenuCatalog.ITEMS.length;i++){
            String[] item=MenuCatalog.ITEMS[i];
            ok(item.length==7,"item columns");
            ok(!MenuCatalog.text(item[1],"de").equals(item[1])&&!MenuCatalog.text(item[1],"en").equals(item[1])&&(item[6].length()==0||!MenuCatalog.text(item[6],"pl").equals(item[6])),"label "+item[1]);
            if("page".equals(item[2]))MenuCatalog.title(item[3]);
            else if(!"value".equals(item[2]))ok(s.canEdit(item[3]),"setting "+item[3]);
        }
        ok("de".equals(MenuCatalog.language("auto","de_DE"))&&"pl".equals(MenuCatalog.language("auto","pl_PL"))&&"en".equals(MenuCatalog.language("auto",null))&&"en".equals(MenuCatalog.language("auto","fr_FR"))
            &&"pl".equals(MenuCatalog.language("pl","de_DE"))&&"en".equals(MenuCatalog.language("en","pl_PL"))&&"de".equals(MenuCatalog.language("de",null)),"language");
        ok("Zapisz".equals(MenuCatalog.text("ui.save","pl"))&&"Save".equals(MenuCatalog.text("ui.save","en"))&&"Speichern".equals(MenuCatalog.text("ui.save","de")),"columns");
        System.out.println("MENU SETTINGS TESTS PASSED");
    }
}
