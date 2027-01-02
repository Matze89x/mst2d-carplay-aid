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
        ok("auto".equals(s.get("settings.mapview"))&&"true".equals(s.get("settings.eta"))&&"true".equals(s.get("settings.cluster"))
            &&"true".equals(s.get("settings.arrows"))&&"h".equals(s.get("settings.view_key"))&&"g".equals(s.get("settings.text")),"defaults");
        s.set("settings.view_key","9");ok(!s.isDirty(),"unknown choice is ignored");
        ok(!s.isDirty()&&s.get("settings.unknown")==null&&!s.canEdit("settings.unknown")&&s.canEdit("settings.mapview"),"fresh draft");
        // the copy in the own folder counts, the RAM file wins
        put(new File(fixed,"cards.mode"),"m\n");put(new File(fixed,"carplay.cluster"),"off\n");put(new File(ram,"mst2-eu-carplay.cluster"),"on\n");
        put(new File(fixed,"feat-arrows"),"0\n");   // a RAM-only switch is never read from the own folder
        s=MenuSettings.open(null);
        ok("m".equals(s.get("settings.mapview"))&&"true".equals(s.get("settings.cluster"))&&"true".equals(s.get("settings.arrows")),"fixed copy and RAM order");
        // change, discard, change, save
        s.set("settings.mapview","c");ok(s.isDirty(),"dirty");s.discard();ok(!s.isDirty()&&"m".equals(s.get("settings.mapview")),"discard");
        s.set("settings.view_key","q");s.set("settings.eta","maybe");ok(!s.isDirty(),"invalid values are ignored");
        s.set("settings.eta","false");s.set("settings.arrows","false");s.set("settings.direct","true");s.set("settings.text","o");
        ok(s.requestApply()&&!s.isDirty()&&s.error()==null&&MenuSettings.IDLE.equals(s.applyState()),"save");
        ok(get(new File(ram,"mst2-eu-layout.mode"))==null&&"0\n".equals(get(new File(ram,"mst2-eu-eta.mode")))&&"0\n".equals(get(new File(ram,"mst2-eu-feat-arrows")))
            &&"c\n".equals(get(new File(ram,"mst2-eu-feat-turnto")))&&get(new File(ram,"mst2-eu-cards.mode"))==null&&new File(ram,"mst2-eu-feat-direct").exists(),"RAM files written, only the changed ones");
        ok("m\n".equals(get(new File(fixed,"cards.mode"))),"the own folder is never written");
        // 0.5.2.9: the speed limit sign is no choice of the menu any more; a stored choice of an earlier version is ignored and writes no file
        ok(!s.canEdit("settings.speedsign")&&s.get("settings.speedsign")==null,"speed limit sign: no row of the menu");
        {boolean row=false;for(int i=0;i<MenuCatalog.ITEMS.length;i++)row|=MenuCatalog.ITEMS[i][3].indexOf("speed")>=0;ok(!row,"speed limit sign: not in the catalogue");}
        // beta.49: the upper edge of the map: a row as a whole number in its own file, read back by the whole word (100, 120, 140 and 160 share a first character)
        ok("auto".equals(s.get("settings.top"))&&get(new File(ram,"mst2-eu-feat-top"))==null,"upper edge: automatic unless chosen, no file");
        {String[] tops=MenuSettings.choices("settings.top");ok(tops.length==10&&"auto".equals(tops[0])&&"0".equals(tops[1])&&"160".equals(tops[9]),"upper edge: automatic and nine rows");
        for(int i=tops.length-1;i>=0;i--){s.set("settings.top",tops[i]);ok(s.requestApply()&&(tops[i]+"\n").equals(get(new File(ram,"mst2-eu-feat-top"))),"upper edge "+tops[i]+": written");
            s=MenuSettings.open(null);ok(tops[i].equals(s.get("settings.top")),"upper edge "+tops[i]+": read back");}}
        s.set("settings.top","90");s.set("settings.top","1600");s.set("settings.top","");ok(!s.isDirty()&&"auto".equals(s.get("settings.top")),"upper edge: only the offered rows");
        // 0.5.1.10: the lower edge, the same words
        ok("auto".equals(s.get("settings.bottom"))&&get(new File(ram,"mst2-eu-feat-bottom"))==null,"lower edge: automatic unless chosen, no file");
        {String[] rows=MenuSettings.choices("settings.bottom");ok(rows.length==10&&"auto".equals(rows[0])&&"160".equals(rows[9]),"lower edge: automatic and 0 to 160");
        for(int i=rows.length-1;i>=0;i--){s.set("settings.bottom",rows[i]);ok(s.requestApply()&&(rows[i]+"\n").equals(get(new File(ram,"mst2-eu-feat-bottom"))),"lower edge "+rows[i]+": written");
            s=MenuSettings.open(null);ok(rows[i].equals(s.get("settings.bottom")),"lower edge "+rows[i]+": read back");}}
        s.set("settings.bottom","90");ok(!s.isDirty()&&"auto".equals(s.get("settings.bottom")),"lower edge: only the rows of the list");
        s.set("settings.bottom","100");ok(s.requestApply()&&s.takeReconnect()&&"100\n".equals(get(new File(ram,"mst2-eu-feat-bottom"))),"lower edge 100: written, new connection");
        s.set("settings.bottom","auto");ok(s.requestApply()&&"auto\n".equals(get(new File(ram,"mst2-eu-feat-bottom"))),"lower edge automatic again");s=MenuSettings.open(null);
        // 0.5.2.4: position of the phone's displays
        ok("b".equals(s.get("settings.side"))&&get(new File(ram,"mst2-eu-feat-side"))==null,"position of the displays: small unless chosen, no file");
        {String[] rows=MenuSettings.choices("settings.side");ok(rows.length==5&&"b".equals(rows[0])&&"f".equals(rows[1])&&"l".equals(rows[2])&&"r".equals(rows[3])&&"x".equals(rows[4]),"0.5.3.21: position of the displays: small, large, left, right, off");
        for(int i=rows.length-1;i>=0;i--){s.set("settings.side",rows[i]);ok(s.requestApply()&&(rows[i]+"\n").equals(get(new File(ram,"mst2-eu-feat-side"))),"position "+rows[i]+": written");
            s=MenuSettings.open(null);ok(rows[i].equals(s.get("settings.side")),"position "+rows[i]+": read back");}}
        s.set("settings.side","b");s.requestApply();s=MenuSettings.open(null);s.set("settings.side","m");s.set("settings.side","auto");s.set("settings.side","p");s.set("settings.side","left");ok(!s.isDirty()&&"b".equals(s.get("settings.side")),"position of the displays: only the five choices");
        s.set("settings.side","r");ok(s.requestApply()&&s.takeReconnect()&&"r\n".equals(get(new File(ram,"mst2-eu-feat-side"))),"position right: written, new connection");
        // 0.5.3.21: the switch "Follow the cluster view (test)" left the menu (no cluster names its view); a kept value and its file are cleaned out, "auto"/"p" of earlier versions count as small
        ok(s.get("settings.views")==null||!"true".equals(s.get("settings.views")),"cluster view switch: no setting any more");
        {boolean row=false;for(int i=0;i<MenuCatalog.ITEMS.length;i++)if("settings.views".equals(MenuCatalog.ITEMS[i][3]))row=true;ok(!row,"cluster view switch: no row any more");}
        s.set("settings.side","b");ok(s.requestApply()&&"b\n".equals(get(new File(ram,"mst2-eu-feat-side"))),"position small again");s=MenuSettings.open(null);
        // 0.5.2.3: display scaling of the radio's screen
        ok("100".equals(s.get("settings.mainscale"))&&get(new File(ram,"mst2-eu-feat-mainscale"))==null,"radio screen scaling: 100 unless chosen, no file");
        {String[] rows=MenuSettings.choices("settings.mainscale");ok(rows.length==5&&"100".equals(rows[0])&&"110".equals(rows[1])&&"115".equals(rows[2])&&"120".equals(rows[3])&&"125".equals(rows[4]),"radio screen scaling: the five steps");
        for(int i=rows.length-1;i>=0;i--){s.set("settings.mainscale",rows[i]);ok(s.requestApply()&&(rows[i]+"\n").equals(get(new File(ram,"mst2-eu-feat-mainscale"))),"radio screen scaling "+rows[i]+": written");
            s=MenuSettings.open(null);ok(rows[i].equals(s.get("settings.mainscale")),"radio screen scaling "+rows[i]+": read back");}}
        s.set("settings.mainscale","130");s.set("settings.mainscale","1");s.set("settings.mainscale","auto");ok(!s.isDirty()&&"100".equals(s.get("settings.mainscale")),"radio screen scaling: only the five steps");
        s.set("settings.mainscale","115");ok(s.requestApply()&&s.takeReconnect()&&"115\n".equals(get(new File(ram,"mst2-eu-feat-mainscale"))),"radio screen scaling 115: written, new connection");
        s.set("settings.mainscale","100");ok(s.requestApply()&&"100\n".equals(get(new File(ram,"mst2-eu-feat-mainscale"))),"radio screen scaling 100 again");s=MenuSettings.open(null);
        s.set("settings.top","120");ok(s.requestApply(),"upper edge 120 for the restart below");
        // a restart: RAM empty, restore puts the values back
        File[] old=ram.listFiles();for(int i=0;i<old.length;i++)old[i].delete();
        // 0.5.3.12: the debug record of all settings: every row once, the value that counts, also rows nobody changed
        {String all=MenuSettings.summary();int n=0;for(int i=0;i<all.length();i++)if(all.charAt(i)=='\n')n++;
        ok(n==MenuSettings.TABLE.length+1&&all.endsWith("aid="+MenuSettings.aid()+"\n"),"summary: one line per row and the cluster");
        for(int i=0;i<MenuSettings.TABLE.length;i++){String id=(String)MenuSettings.TABLE[i][0];int at=all.indexOf(id+"=");ok((at==0||all.charAt(at-1)=='\n')&&all.indexOf("\n"+id+"=",at+1)<0,"summary: "+id+" once");}
        ok(all.indexOf("\nsettings.follow=always\n")>0&&all.indexOf("\nsettings.turn_when=std\n")>0&&all.indexOf("\nsettings.direct=false\n")>0,"summary: rows nobody changed carry their built in value");}
        ok(MenuSettings.restore()==MenuSettings.TABLE.length-1&&"m\n".equals(get(new File(ram,"mst2-eu-cards.mode")))&&get(new File(MenuSettings.store)).indexOf("settings.fps=")<0,"restore count: every row but the rate nobody chose");
        ok(MenuSettings.summary().indexOf("\nsettings.top=120\n")>0&&MenuSettings.summary().startsWith("settings.mapview=m\n"),"summary: after a restart the saved values");
        s=MenuSettings.open(null);
        ok("false".equals(s.get("settings.eta"))&&"true".equals(s.get("settings.direct"))&&"o".equals(s.get("settings.text")),"restored values");
        ok("120".equals(s.get("settings.top"))&&"120\n".equals(get(new File(ram,"mst2-eu-feat-top"))),"upper edge: back after a restart");
        s.set("settings.top","auto");ok(s.requestApply()&&"auto\n".equals(get(new File(ram,"mst2-eu-feat-top"))),"upper edge automatic again");s=MenuSettings.open(null);
        // 0.5.2.17: no row "Map colours" any more: no row, not in the catalogue, a kept choice leaves the store and the RAM at the next start, the other values stay
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"night.conf").getPath();File nightFile=new File(ram,"mst2-eu-feat-night");
        ok(MenuSettings.choices("settings.night").length==0&&MenuSettings.open(null).get("settings.night")==null,"map colours: no row of the menu");
        for(int i=0;i<MenuCatalog.ITEMS.length;i++)ok(!"settings.night".equals(MenuCatalog.ITEMS[i][3]),"map colours: not in the catalogue");
        for(int i=0;i<MenuSettings.TABLE.length;i++)ok(!"feat-night".equals(MenuSettings.TABLE[i][1]),"map colours: the menu writes no colour file");
        String sideWas=get(new File(ram,"mst2-eu-feat-side"));
        put(new File(MenuSettings.store),"settings.side=r\nsettings.night=night\nsettings.eta=false\n");put(nightFile,"night\n");
        ok(MenuSettings.restore()==2,"map colours: the two other kept values are put back");
        ok(!nightFile.exists()&&"settings.side=r\nsettings.eta=false\n".equals(get(new File(MenuSettings.store))),"map colours: the kept choice is gone from the store and the RAM, so the colours go by the car");
        // nothing else may leave with it: a store without that row stays byte for byte, a row whose name only begins alike stays, and without a store (new installation) none is made
        put(new File(MenuSettings.store),"settings.side=r\nsettings.eta=false\n");long stamp=new File(MenuSettings.store).lastModified();
        ok(MenuSettings.restore()==2&&"settings.side=r\nsettings.eta=false\n".equals(get(new File(MenuSettings.store)))&&new File(MenuSettings.store).lastModified()==stamp,"map colours: a store without the row is not rewritten");
        put(new File(MenuSettings.store),"settings.nightly=1\nsettings.side=r\nsettings.night=day\n");MenuSettings.restore();
        ok("settings.nightly=1\nsettings.side=r\n".equals(get(new File(MenuSettings.store))),"map colours: only the exact row leaves, a name that begins alike stays");
        new File(MenuSettings.store).delete();MenuSettings.restore();
        ok(!new File(MenuSettings.store).exists(),"map colours: without a store (new installation) nothing is looked up and none is made");
        s=MenuSettings.open(null);s.set("settings.side",sideWas==null?"b":sideWas.trim());s.set("settings.eta","true");ok(s.requestApply(),"map colours: the state as before");MenuSettings.store=oldStore;s=MenuSettings.open(null);}
        // switching the presence switch off removes the file
        s.set("settings.direct","false");ok(s.requestApply()&&!new File(ram,"mst2-eu-feat-direct").exists(),"presence switch off");
        // the view: a file with the view and no size, no file for the normal one, the installed file is not taken for a view
        put(new File(fixed,"display.conf"),"width=1010\n");s=MenuSettings.open(null);
        File view=new File(ram,"mst2-eu-display.conf");
        ok("w".equals(s.get("settings.view"))&&"n".equals(s.get("settings.zoom"))&&"false".equals(s.get("settings.direct"))&&!view.exists(),"view default");
        String[] views=MenuSettings.choices("settings.view");
        for(int i=1;i<views.length;i++){
            s.set("settings.view",views[i]);ok(s.requestApply()&&("# view="+views[i]+" fps=auto\nview="+i+"\n").equals(get(view)),"view "+views[i]+": the view only, no size, no rate");
            ok(views[i].equals(MenuSettings.open(null).get("settings.view")),"view read back "+views[i]);
            if(System.getProperty("viewdir")!=null){byte[] all=new byte[600];FileInputStream in=new FileInputStream(view);int n=in.read(all);in.close();put(new File(System.getProperty("viewdir"),"view-"+views[i]+".conf"),new String(all,0,n,"ISO-8859-1"));}
        }
        view.delete();MenuSettings.restore();ok(view.exists(),"view restored");
        // view and rate share the file: each keeps what the other says, also after a restart
        s=MenuSettings.open(null);ok("12".equals(s.get("settings.fps")),"rate default (0.5.1.8: 12)");
        String[] rates=MenuSettings.choices("settings.fps");
        for(int i=0;i<rates.length;i++){
            String want=rates[i].equals("12")?"# view=z fps=auto\nview=3\n":"# view=z fps="+rates[i]+"\nview=3\nfps="+rates[i]+"\n";
            s.set("settings.view","z");s.set("settings.fps",rates[i]);ok(s.requestApply()&&want.equals(get(view)),"rate "+rates[i]);
            ok((get(new File(MenuSettings.store)).indexOf("settings.fps="+rates[i]+"\n")>=0)==!rates[i].equals("12")&&(get(new File(MenuSettings.store)).indexOf("settings.fps=")>=0)==!rates[i].equals("12"),"only an own rate is kept: "+rates[i]);
            ok(rates[i].equals(MenuSettings.open(null).get("settings.fps"))&&"z".equals(MenuSettings.open(null).get("settings.view")),"rate read back "+rates[i]);
            view.delete();MenuSettings.restore();ok(want.equals(get(view)),"rate restored "+rates[i]);
        }
        s.set("settings.view","w");s.set("settings.fps","15");ok(s.requestApply()&&"# view=w fps=15\nview=0\nfps=15\n".equals(get(view)),"normal view with another rate keeps the file");
        s.set("settings.fps","99");ok("15".equals(s.get("settings.fps")),"unknown rate ignored");
        s.set("settings.fps","12");ok(s.requestApply()&&!view.exists(),"both normal: no file");
        put(view,"# view=z\nwidth=1010\n");s=MenuSettings.open(null);ok("z".equals(s.get("settings.view"))&&"12".equals(s.get("settings.fps")),"file of the version before");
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
        s.set("settings.view_key","d");ok(s.requestApply()&&!s.takeReconnect(),"another key way");
        s.set("settings.view_key","h");ok(s.requestApply()&&!s.takeReconnect(),"and back");
        s.set("settings.arrows","false");ok(s.requestApply()&&!s.takeReconnect(),"arrows are not a matter of the phone");s.set("settings.arrows","true");s.requestApply();s.takeReconnect();
        // the file names the view and never a size (the same texts are given to the native reader in display_host.c)
        ok("# view=w fps=auto\nview=0".equals(MenuSettings.display("w",null))&&"# view=z fps=auto\nview=3".equals(MenuSettings.display("z",null))&&"# view=k fps=10\nview=1\nfps=10".equals(MenuSettings.display("k","10"))
            &&"# view=v fps=12\nview=2\nfps=12".equals(MenuSettings.display("v","12"))&&MenuSettings.display("z","20").indexOf("width")<0&&MenuSettings.display("z","20").indexOf("safe")<0,"display file: view and rate, no size");
        // 0.5.1: the third size, without and with the middle part (display_host.c gives the same texts to the native reader)
        ok("# view=s fps=auto\nview=4".equals(MenuSettings.display("s",null))&&"# view=y fps=15\nview=5\nfps=15".equals(MenuSettings.display("y","15")),"display file: views 4 and 5");
        // both clusters in one package: the rate without an own choice follows the kind the video part wrote and the way of the picture
        {
            String[] real=MenuSettings.aidFiles;
            File now=new File(ram,"aid-now"),kept=new File(ram,"aid-kept"),direct=new File(ram,"mst2-eu-feat-direct"),conf=new File(MenuSettings.store);
            boolean directWas=direct.exists();String etaWas=MenuSettings.open(null).get("settings.eta");
            MenuSettings.aidFiles=new String[]{now.getPath(),kept.getPath()};
            direct.delete();view.delete();
            ok(MenuSettings.aid()==1&&"12".equals(MenuSettings.rate()),"no file: the 12.3 inch cluster, 12 through the factory encoder");
            put(direct,"menu\n");ok("20".equals(MenuSettings.rate()),"12.3 inch, picture directly: 20");direct.delete();
            put(kept,"2");
            ok(MenuSettings.aid()==2&&"12".equals(MenuSettings.rate()),"kept from before: the 10.25 inch cluster, 12 pictures through the factory encoder");
            put(direct,"menu\n");ok("15".equals(MenuSettings.rate()),"10.25 inch, picture directly: 15");direct.delete();
            put(now,"1\n");
            ok(MenuSettings.aid()==1&&"12".equals(MenuSettings.rate()),"what was recognised now wins over what was kept");
            now.delete();kept.delete();
            // Save BEFORE the cluster is recognised (found by a reader of beta.37): changing only another row must not pin the rate of the 12.3 inch cluster
            s=MenuSettings.open(null);ok("12".equals(s.get("settings.fps")),"not recognised yet: 12 shown");
            s.set("settings.eta","true".equals(etaWas)?"false":"true");
            ok(s.requestApply()&&get(conf).indexOf("settings.fps=")<0&&!view.exists(),"another row only: no rate kept, no display file");
            put(kept,"2");
            ok(MenuSettings.restore()>0&&!view.exists()&&"12".equals(MenuSettings.open(null).get("settings.fps")),"after the next start the 10.25 inch cluster has its own rate");
            // a view chosen before the recognition carries no size and no rate
            kept.delete();
            s=MenuSettings.open(null);s.set("settings.view","k");
            ok(s.requestApply()&&"# view=k fps=auto\nview=1\n".equals(get(view))&&get(conf).indexOf("settings.fps=")<0&&get(conf).indexOf("settings.view=k\n")>=0,"view before the recognition: no size in the file");
            put(kept,"2");
            ok("12".equals(MenuSettings.open(null).get("settings.fps"))&&"k".equals(MenuSettings.open(null).get("settings.view")),"recognised afterwards: the same file, the rate of this cluster");
            view.delete();ok(MenuSettings.restore()>0&&"# view=k fps=auto\nview=1\n".equals(get(view)),"and after a restart");
            // the switch "picture directly" changes the rate nobody chose: the phone has to connect again; on the 12.3 inch cluster it does not
            s=MenuSettings.open(null);s.takeReconnect();s.set("settings.direct","true");
            ok(s.requestApply()&&s.takeReconnect()&&"15".equals(s.get("settings.fps"))&&!s.isDirty()&&get(conf).indexOf("settings.fps=")<0&&"# view=k fps=auto\nview=1\n".equals(get(view)),"10.25 inch: directly on, 15, new connection");
            s.set("settings.direct","false");ok(s.requestApply()&&s.takeReconnect()&&"12".equals(s.get("settings.fps")),"10.25 inch: directly off, 12, new connection");
            // an own rate is kept and written; the rate that applies anyway is not
            s.set("settings.fps","20");
            ok(s.requestApply()&&s.takeReconnect()&&"# view=k fps=20\nview=1\nfps=20\n".equals(get(view))&&get(conf).indexOf("settings.fps=20\n")>=0,"own rate on the 10.25 inch cluster");
            view.delete();ok(MenuSettings.restore()>0&&"# view=k fps=20\nview=1\nfps=20\n".equals(get(view))&&"20".equals(MenuSettings.open(null).get("settings.fps")),"own rate after a restart");
            s.set("settings.direct","true");ok(s.requestApply()&&!s.takeReconnect()&&"20".equals(s.get("settings.fps")),"an own rate does not move with the switch, no new connection");
            s.set("settings.fps","15");ok(s.requestApply()&&"# view=k fps=auto\nview=1\n".equals(get(view))&&get(conf).indexOf("settings.fps=")<0,"choosing the rate that applies anyway: not kept");
            s.set("settings.view","w");s.set("settings.direct","false");ok(s.requestApply()&&!view.exists(),"normal view, no own rate: no file");
            kept.delete();
            s=MenuSettings.open(null);s.takeReconnect();s.set("settings.direct","true");ok(s.requestApply()&&s.takeReconnect()&&"20".equals(s.get("settings.fps")),"0.5.1.8: 12.3 inch: directly on, 20, new connection");
            // back to what the checks below expect
            s.set("settings.direct",directWas?"true":"false");s.set("settings.eta",etaWas);ok(s.requestApply()&&direct.exists()==directWas&&!view.exists(),"state as before");
            MenuSettings.aidFiles=real;
            s=MenuSettings.open(null);s.takeReconnect();
        }
        // the key of the steering wheel changes the same setting as the menu, and it is kept
        File cards=new File(ram,"mst2-eu-cards.mode"),eta=new File(ram,"mst2-eu-eta.mode");
        s.set("settings.mapview","c");s.set("settings.eta","true");s.set("settings.view_key","d");s.requestApply();
        ok(!MenuSettings.flipView()&&"m\n".equals(get(cards))&&"1\n".equals(get(eta))&&"d\n".equals(get(new File(ram,"mst2-eu-feat-viewkey"))),"key: map alone, the rest stays");
        ok("m".equals(MenuSettings.open(null).get("settings.mapview"))&&cards.delete()&&MenuSettings.restore()>10&&"m\n".equals(get(cards)),"kept");
        s.set("settings.view_key","h");ok(s.requestApply()&&"m\n".equals(get(cards))&&"m".equals(s.get("settings.mapview"))&&get(new File(MenuSettings.store)).indexOf("settings.mapview=m\n")>=0,"an open menu does not undo the key");
        ok(MenuSettings.flipView()&&"c\n".equals(get(cards))&&get(new File(MenuSettings.store)).indexOf("settings.mapview=c\n")>=0&&get(new File(MenuSettings.store)).indexOf("settings.mapview=m")<0,"and back");
        s=MenuSettings.open(null);s.set("settings.mapview","m");MenuSettings.flipView();ok(s.requestApply()&&"m\n".equals(get(cards)),"the owner's choice in the menu wins");
        // the file of the version before: names that are gone are not written, the others are taken over
        File[] all0=ram.listFiles();for(int i=0;i<all0.length;i++)all0[i].delete();
        put(new File(MenuSettings.store),"settings.map=false\nsettings.layout=l\nsettings.speedlimit=true\nsettings.byview=true\nsettings.street_current=false\nsettings.full_text=true\nsettings.refresh=s\nsettings.card_way=q\nsettings.viewkey=g\nsettings.stage=0\nsettings.limit=true\nsettings.zoom=u\nlearned.viewkey=13/78/s\n");
        ok(MenuSettings.restore()==1&&"auto\n".equals(get(cards))&&get(new File(MenuSettings.store)).indexOf("settings.map=")<0&&get(new File(MenuSettings.store)).indexOf("settings.layout=")<0&&ram.listFiles().length==2&&!new File(ram,"mst2-eu-feat-refresh").exists()&&!new File(ram,"mst2-eu-speedlimit.mode").exists(),"file of mapa8, the way of mapa10 is gone; 0.5.2.18: its view choice is dropped, the view is automatic; its old speed limit name does not switch the sign on");s=MenuSettings.open(null);
        ok("h".equals(s.get("settings.view_key"))&&"u".equals(s.get("settings.zoom"))&&"g".equals(s.get("settings.text")),"new defaults");
        put(new File(MenuSettings.store),"settings.map=true\nsettings.street_current=true\nsettings.full_text=false\n");ok(MenuSettings.restore()==1&&"auto\n".equals(get(cards))&&"o".equals(MenuSettings.open(null).get("settings.text")),"current street of the version before; 0.5.2.18: its map alone is dropped, the view is automatic");
        ok(MenuSettings.flipView()&&"c\n".equals(get(cards))&&get(new File(MenuSettings.store)).indexOf("settings.map=")<0&&get(new File(MenuSettings.store)).indexOf("settings.mapview=c\n")>=0,"the key leaves automatic for the cards and that is kept under the new name");
        s.set("settings.mapview","c");s.set("settings.eta","true");s.requestApply();
        // 0.5.2.18: the map view is "Automatic" as delivered, and for everybody once at the update; an own choice made afterwards is kept; reset gives automatic
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"view18.conf").getPath();String sideWas=get(new File(ram,"mst2-eu-feat-side"));
        cards.delete();ok(MenuSettings.restore()==0&&"auto\n".equals(get(cards))&&!new File(MenuSettings.store).exists()&&"auto".equals(MenuSettings.open(null).get("settings.mapview")),"view: a new installation shows automatic, its file says auto, no store is made");
        put(new File(MenuSettings.store),"settings.map_view=c\nsettings.side=r\n");put(cards,"c\n");
        ok(MenuSettings.restore()==1&&"auto\n".equals(get(cards))&&"settings.side=r\n".equals(get(new File(MenuSettings.store))),"view: update with a kept 'with instructions': automatic, the other value stays");
        put(new File(MenuSettings.store),"settings.side=r\nsettings.map_view=m\n");put(cards,"m\n");
        ok(MenuSettings.restore()==1&&"auto\n".equals(get(cards))&&"settings.side=r\n".equals(get(new File(MenuSettings.store))),"view: update with a kept 'map only': automatic");
        s=MenuSettings.open(null);s.set("settings.mapview","c");
        ok(s.requestApply()&&"c\n".equals(get(cards))&&get(new File(MenuSettings.store)).indexOf("settings.mapview=c\n")>=0,"view: an own choice afterwards is written and stored");
        cards.delete();ok(MenuSettings.restore()>=1&&"c\n".equals(get(cards))&&get(new File(MenuSettings.store)).indexOf("settings.mapview=c\n")>=0,"view: the own choice survives the next start");
        s=MenuSettings.open(null);s.defaults();ok("auto".equals(s.get("settings.mapview")),"view: reset offers automatic");s.discard();
        s.set("settings.mapview","auto");ok(s.requestApply()&&"auto\n".equals(get(cards))&&get(new File(MenuSettings.store)).indexOf("settings.mapview=auto\n")>=0,"view: automatic chosen again is written and stored");
        cards.delete();ok(MenuSettings.restore()>=1&&"auto\n".equals(get(cards)),"view: and it stays automatic after the next start");
        s=MenuSettings.open(null);s.set("settings.side",sideWas==null?"b":sideWas.trim());s.set("settings.mapview","c");ok(s.requestApply(),"view: the state as before");MenuSettings.store=oldStore;s=MenuSettings.open(null);}
        // a damaged store does no harm
        put(new File(MenuSettings.store),"settings.view_key=zz\nrubbish\n=x\nsettings.unknown=true\nsettings.eta=true\n");
        ok(MenuSettings.restore()==1&&"1\n".equals(get(new File(ram,"mst2-eu-eta.mode")))&&!"zz\n".equals(get(new File(ram,"mst2-eu-feat-viewkey"))),"damaged store");
        // no store at all, and a store that cannot be written
        new File(MenuSettings.store).delete();ok(MenuSettings.restore()==0,"no store");
        MenuSettings.store=new File(new File(base,"missing"),"menu.conf").getPath();
        s=MenuSettings.open(null);s.set("settings.eta","false");
        ok(!s.requestApply()&&"error.not_kept".equals(s.error())&&"0\n".equals(get(new File(ram,"mst2-eu-eta.mode"))),"not kept: RAM written, error told");
        // the choices of one row are told apart by their first letter
        for(int i=0;i<MenuSettings.TABLE.length;i++){
            String[] all=MenuSettings.choices((String)MenuSettings.TABLE[i][0]);
            if("settings.fps".equals(MenuSettings.TABLE[i][0]))continue;
            // the languages and the rows of the upper edge are told apart by the whole word (many share a first character), all other rows by the first letter
            if("settings.top".equals(MenuSettings.TABLE[i][0])||"settings.bottom".equals(MenuSettings.TABLE[i][0])||"settings.mainscale".equals(MenuSettings.TABLE[i][0])){for(int a=0;a<all.length;a++)for(int b=a+1;b<all.length;b++)ok(!all[a].equals(all[b]),"language twice: "+all[a]);continue;}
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
            else if("zoom".equals(item[2]))ok(("zoom.in".equals(item[3])||"zoom.out".equals(item[3]))&&!s.canEdit(item[3]),"a zoom row is no setting");
            else if("reset".equals(item[2]))ok("settings.reset".equals(item[3])&&!s.canEdit(item[3]),"the reset row is no setting");
            else if(!"value".equals(item[2]))ok(s.canEdit(item[3]),"setting "+item[3]);
        }
        ok("de".equals(MenuCatalog.language("auto","de_DE"))&&"pl".equals(MenuCatalog.language("auto","pl_PL"))&&"en".equals(MenuCatalog.language("auto",null))&&"en".equals(MenuCatalog.language("auto","ja_JP"))&&"en".equals(MenuCatalog.language("auto","zh_CN"))&&"en".equals(MenuCatalog.language("auto","ar_SA"))&&"en".equals(MenuCatalog.language("auto","en_SA"))&&"en".equals(MenuCatalog.language("xx","de_DE"))
            &&"pl".equals(MenuCatalog.language("pl","de_DE"))&&"en".equals(MenuCatalog.language("en","pl_PL"))&&"de".equals(MenuCatalog.language("de",null)),"language");
        ok("Zapisz".equals(MenuCatalog.text("ui.save","pl"))&&"Save".equals(MenuCatalog.text("ui.save","en"))&&"Speichern".equals(MenuCatalog.text("ui.save","de")),"columns");
        // the further languages (MenuLanguages, made from the text files): found by the radio's language or by the choice, complete, English where a text has no translation
        ok("fr".equals(MenuCatalog.language("auto","fr_FR"))&&"fr".equals(MenuCatalog.language("auto","fr_CA"))&&"pt".equals(MenuCatalog.language("auto","pt_BR"))&&"pt".equals(MenuCatalog.language("auto","pt_PT"))
            &&"es".equals(MenuCatalog.language("auto","es_MX"))&&"no".equals(MenuCatalog.language("auto","no_NO"))&&"hr".equals(MenuCatalog.language("auto","bs_BA"))&&"sr".equals(MenuCatalog.language("auto","sr_RS"))
            &&"uk".equals(MenuCatalog.language("auto","uk_UA"))&&"el".equals(MenuCatalog.language("el","de_DE"))&&"sv".equals(MenuCatalog.language("sv",null)),"further languages by the radio and by the choice");
        // 0.5.3.6: the version stands first and the whole value fits the value column (18 characters)
        ok("0.5.2 P0879D".equals(MenuCatalog.identity("MST2_EU_VW_P0879D 0.5.2"))&&"0.5.3.6 P0883D".equals(MenuCatalog.identity(" MST2_EU_VW_P0883D 0.5.3.6\n")),"information page: version first, then the short train");
        ok("0.5.2".equals(MenuCatalog.identity("0.5.2"))&&MenuCatalog.identity(null)==null&&MenuCatalog.identity("MST2_EU_VW_P0879D 0.5.10.22").length()<=18,"information page: a bare version stays, nothing stays nothing, the longest value fits");
        ok(MenuLanguages.CODES.length==24&&MenuLanguages.NAMES.length==24&&MenuLanguages.KEYS.length==121,"further languages: 24 with 121 texts");
        for(int i=0;i<MenuLanguages.CODES.length;i++){
            String code=MenuLanguages.CODES[i];String[] table=MenuLanguages.table(i);
            ok(code.equals(MenuCatalog.language(code,"de_DE"))&&code.equals(MenuCatalog.language("auto",code+"_XX")),"language found: "+code);
            ok(table.length==MenuLanguages.KEYS.length,"texts of "+code);
            for(int k=0;k<table.length;k++)ok(table[k]!=null&&table[k].length()>0&&table[k].equals(MenuCatalog.text(MenuLanguages.KEYS[k],code)),"text "+MenuLanguages.KEYS[k]+" of "+code);
            ok("px".equals(MenuCatalog.text("ui.pixels",code))&&"20".equals(MenuCatalog.text("choice.20",code))&&"Deutsch".equals(MenuCatalog.text("choice.de",code)),"English where "+code+" has no text");
            ok(MenuLanguages.NAMES[i].equals(MenuCatalog.text("choice."+code,"de"))&&MenuLanguages.NAMES[i].equals(MenuCatalog.text("choice."+code,code))&&MenuLanguages.NAMES[i].equals(MenuCatalog.text("choice."+code,"pl")),"name of "+code);
        }
        for(int k=0;k<MenuLanguages.KEYS.length;k++)ok(!MenuCatalog.text(MenuLanguages.KEYS[k],"en").equals(MenuLanguages.KEYS[k])&&MenuCatalog.text(MenuLanguages.KEYS[k],"en").length()>0,"key of the further languages unknown to the menu: "+MenuLanguages.KEYS[k]);
        // every text of the menu that is a sentence or a word has a translation; only names and numbers stay as they are
        for(int i=0;i<MenuCatalog.TEXT.length;i++){
            String k=MenuCatalog.TEXT[i][0];boolean asIs="ui.pixels".equals(k)||"ui.project_credit".equals(k)||"choice.pl".equals(k)||"choice.en".equals(k)||"choice.de".equals(k)||(k.startsWith("choice.")&&k.charAt(7)>='0'&&k.charAt(7)<='9');
            boolean there=false;for(int a=0;a<MenuLanguages.KEYS.length;a++)if(MenuLanguages.KEYS[a].equals(k))there=true;
            ok(MenuCatalog.TEXT[i][2].length()==0||asIs||there,"no translation for "+k);
        }
        ok("Enregistrer".equals(MenuCatalog.text("ui.save","fr"))&&"Guardar".equals(MenuCatalog.text("ui.save","es"))&&"Salva".equals(MenuCatalog.text("ui.save","it"))&&"Opslaan".equals(MenuCatalog.text("ui.save","nl"))&&"Fran\u00e7ais".equals(MenuCatalog.text("choice.fr","en"))
            &&"Save".equals(MenuCatalog.text("ui.save","xx"))&&"ui.nothing".equals(MenuCatalog.text("ui.nothing","fr"))&&MenuLanguages.text("xx","ui.save")==null&&MenuLanguages.text("fr","ui.nothing")==null,"texts of the further languages");
        // 0.5.2.14: the name "CarPlay settings", one main page with headings, further pages "Advanced" and "System"
        ok("CarPlay Einstellungen".equals(MenuCatalog.text("page.root","de"))&&"CarPlay settings".equals(MenuCatalog.text("page.root","en"))&&"R\u00e9glages CarPlay".equals(MenuCatalog.text("page.root","fr"))&&"CarPlay-inst\u00e4llningar".equals(MenuCatalog.text("page.root","sv")),"name of the menu in the languages");
        {int main=0,pages=0,zooms=0;String heads="";String last="";
            for(int i=0;i<MenuCatalog.ITEMS.length;i++){String[] item=MenuCatalog.ITEMS[i];
                ok(item[5].length()==0||!MenuCatalog.text(item[5],"en").equals(item[5]),"heading without a text: "+item[5]);
                if(!"root".equals(item[0]))continue;
                if("page".equals(item[2]))pages++;else if("zoom".equals(item[2]))zooms++;else main++;
                if(!last.equals(item[5])){last=item[5];heads+=item[5]+" ";}}
            ok(main==9&&pages==2&&zooms==2,"main page: nine settings (0.5.3.22), two zoom rows and two further pages");
            ok("page.map page.guidance page.keys group.more ".equals(heads),"main page: four headings in this order, each once");
            ok(MenuCatalog.PAGES.length==4&&"advanced".equals(MenuCatalog.PAGES[1][0])&&"system".equals(MenuCatalog.PAGES[2][0])&&"status".equals(MenuCatalog.PAGES[3][0]),"pages: main, advanced, system, information");
            String where="";for(int i=0;i<MenuCatalog.ITEMS.length;i++)if("settings.reset".equals(MenuCatalog.ITEMS[i][3])||"status".equals(MenuCatalog.ITEMS[i][3]))where+=MenuCatalog.ITEMS[i][0]+" ";
            ok("system system ".equals(where),"reset and information live on the page System");}
        // 0.5.2.6: the row "Reset settings"
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"reset.conf").getPath();s=MenuSettings.open(null);
        s.set("settings.side","r");s.set("settings.mainscale","125");s.set("settings.bottom","100");s.set("settings.eta","false");s.set("settings.fps","20");
        ok(s.requestApply()&&"r\n".equals(get(new File(ram,"mst2-eu-feat-side"))),"before the reset: own values are stored");
        s=MenuSettings.open(null);s.defaults();
        ok(s.isDirty()&&"r\n".equals(get(new File(ram,"mst2-eu-feat-side"))),"reset: only the draft changes, nothing is written before Save");
        ok("b".equals(s.get("settings.side"))&&"100".equals(s.get("settings.mainscale"))&&"auto".equals(s.get("settings.bottom"))&&"true".equals(s.get("settings.eta"))&&"12".equals(s.get("settings.fps")),"reset: the rows show the values of the package");
        for(int i=0;i<MenuSettings.TABLE.length;i++){Object[] r=MenuSettings.TABLE[i];if("settings.fps".equals(r[0]))continue;ok(r[5].equals(s.get((String)r[0])),"reset: "+r[0]);}
        ok(s.requestApply()&&"b\n".equals(get(new File(ram,"mst2-eu-feat-side")))&&"100\n".equals(get(new File(ram,"mst2-eu-feat-mainscale"))),"reset and Save: written");
        s=MenuSettings.open(null);ok(!s.isDirty()&&"b".equals(s.get("settings.side")),"reset and Save: read back");
        MenuSettings.store=oldStore;}
        // 0.5.2.13: two rows for the arrows of the radio; unchanged unless chosen, their files carry the chosen word
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"gate.conf").getPath();s=MenuSettings.open(null);
        File when=new File(ram,"mst2-eu-feat-turnwhen"),follow=new File(ram,"mst2-eu-feat-follow");
        ok("std".equals(s.get("settings.turn_when"))&&"always".equals(s.get("settings.follow")),"arrows: as before unless chosen");
        ok(MenuSettings.choices("settings.turn_when").length==3&&MenuSettings.choices("settings.follow").length==5,"arrows: three and five choices");
        s.set("settings.turn_when","early");s.set("settings.follow","3km");ok(s.requestApply()&&"early\n".equals(get(when))&&"3km\n".equals(get(follow)),"arrows: the files carry the choice");
        when.delete();follow.delete();ok(MenuSettings.restore()>=2&&"early\n".equals(get(when))&&"3km\n".equals(get(follow)),"arrows: put back at the next start");
        s=MenuSettings.open(null);ok("early".equals(s.get("settings.turn_when"))&&"3km".equals(s.get("settings.follow")),"arrows: read back");
        s.set("settings.turn_when","next");s.set("settings.follow","never");ok(s.requestApply()&&"next\n".equals(get(when))&&"never\n".equals(get(follow)),"arrows: always and never");
        s=MenuSettings.open(null);s.set("settings.turn_when","std");s.set("settings.follow","always");ok(s.requestApply(),"arrows: the state as before");MenuSettings.store=oldStore;}
        // 0.5.2.12: music is always on: no rows, no page, a switch that was kept "off" leaves the store and the RAM at the next start
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"music.conf").getPath();String[] gone={"nowplaying","cover","mediascreen"};
        for(int g=0;g<gone.length;g++){ok(MenuSettings.open(null).get("settings."+gone[g])==null&&!MenuSettings.open(null).canEdit("settings."+gone[g]),"music: no row "+gone[g]);
            for(int i=0;i<MenuCatalog.ITEMS.length;i++)ok(!("settings."+gone[g]).equals(MenuCatalog.ITEMS[i][3])&&!"media".equals(MenuCatalog.ITEMS[i][0])&&!"media".equals(MenuCatalog.ITEMS[i][3]),"music: not in the catalogue");
            put(new File(ram,"mst2-eu-feat-"+gone[g]),"0\n");}
        String sideNow=get(new File(ram,"mst2-eu-feat-side"));
        put(new File(MenuSettings.store),"settings.nowplaying=false\nsettings.side=r\nsettings.cover=false\nsettings.mediascreen=false\n");
        ok(MenuSettings.restore()==1,"music: only the other kept value is put back");
        for(int g=0;g<gone.length;g++)ok(!new File(ram,"mst2-eu-feat-"+gone[g]).exists(),"music: the switch file of "+gone[g]+" is gone, so it is on");
        ok("settings.side=r\n".equals(get(new File(MenuSettings.store))),"music: the kept switches are gone from the store");
        s=MenuSettings.open(null);s.set("settings.side",sideNow==null?"b":sideNow.trim());ok(s.requestApply(),"music: the state as before");MenuSettings.store=oldStore;}
        // 0.5.2.11: no language choice any more: no row, not in the catalogue, a kept choice leaves the store and the RAM at the next start, the other values stay
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"lang.conf").getPath();File langFile=new File(ram,"mst2-eu-menu-language");
        ok(MenuSettings.choices("settings.language").length==0&&MenuSettings.open(null).get("settings.language")==null,"language: no row of the menu");
        for(int i=0;i<MenuCatalog.ITEMS.length;i++)ok(!"settings.language".equals(MenuCatalog.ITEMS[i][3]),"language: not in the catalogue");
        String sideWas=get(new File(ram,"mst2-eu-feat-side"));
        put(new File(MenuSettings.store),"settings.side=r\nsettings.language=fr\nsettings.eta=false\n");put(langFile,"fr\n");
        ok(MenuSettings.restore()==2,"language: the two other kept values are put back");
        ok(!langFile.exists()&&"settings.side=r\nsettings.eta=false\n".equals(get(new File(MenuSettings.store))),"language: the kept choice is gone from the store and the RAM");
        ok("fr".equals(MenuCatalog.language(null,"fr_FR"))&&"de".equals(MenuCatalog.language(null,"de_DE"))&&"en".equals(MenuCatalog.language(null,"xx_XX")),"language: the one of the radio, English where we have no texts");
        s=MenuSettings.open(null);s.set("settings.side",sideWas==null?"b":sideWas.trim());s.set("settings.eta","true");ok(s.requestApply(),"language: the state as before");MenuSettings.store=oldStore;}
        // 0.5.2.10: the map view has a third choice, automatic; its file says "auto", and the key of the steering wheel leaves it for the cards
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"auto.conf").getPath();s=MenuSettings.open(null);String was=s.get("settings.mapview");
        String[] three=MenuSettings.choices("settings.mapview");ok(three.length==3&&"c".equals(three[0])&&"m".equals(three[1])&&"auto".equals(three[2]),"map view: cards, map, automatic");
        s.set("settings.mapview","auto");ok(s.requestApply()&&"auto\n".equals(get(new File(ram,"mst2-eu-cards.mode"))),"map view automatic: its file says auto");
        s=MenuSettings.open(null);ok("auto".equals(s.get("settings.mapview")),"map view automatic: read back");
        ok(MenuSettings.flipView()&&"c\n".equals(get(new File(ram,"mst2-eu-cards.mode"))),"the key of the steering wheel leaves automatic for the cards");
        s=MenuSettings.open(null);s.set("settings.mapview",was);ok(s.requestApply(),"the view as it was");MenuSettings.store=oldStore;}
        // 0.5.2.9: a stored "on" of the speed limit sign from an earlier version switches nothing on
        {String oldStore=MenuSettings.store;MenuSettings.store=new File(base,"sign.conf").getPath();new File(ram,"mst2-eu-speedlimit.mode").delete();
        put(new File(MenuSettings.store),"settings.speedsign=true\nsettings.eta=false\n");
        ok(MenuSettings.restore()==1&&!new File(ram,"mst2-eu-speedlimit.mode").exists()&&"0\n".equals(get(new File(ram,"mst2-eu-eta.mode"))),"speed limit sign: a stored 'on' of an earlier version switches nothing on, the row beside it is applied");
        MenuSettings.store=oldStore;}
        // 0.5.3.14: the two zoom rows of the stock-look menu: an action that acts at once, the page stays, nothing is stored
        {final int[] zoomed={0,0};final String[] zoomChoice={"n"};
        StockMenu.Env world=new StockMenu.Env(){
            public String get(String id){return "settings.zoom".equals(id)?zoomChoice[0]:"true";}
            public boolean set(String id,String value){throw new RuntimeException("a zoom row stores nothing");}
            public boolean reset(){throw new RuntimeException("a zoom row resets nothing");}
            public void zoom(int steps){zoomed[0]+=steps;zoomed[1]++;}
            public boolean editable(String id){return true;}
            public String info(String id){return null;}
            public String text(String key){return key;}
        };
        StockMenu menu=new StockMenu(world);menu.open();
        StockMenu.Row[] rows=menu.rows();ok(rows.length==1&&menu.tap(rows[0]),"zoom rows: into the own page");
        rows=menu.rows();StockMenu.Row in=null,out=null;int wheel=-1,first=-1;
        for(int i=0;i<rows.length;i++){if("zoom.in".equals(rows[i].id)){in=rows[i];first=i;}if("zoom.out".equals(rows[i].id))out=rows[i];if("settings.zoom".equals(rows[i].id))wheel=i;}
        ok(in!=null&&out!=null&&wheel>=0&&first==wheel+1&&in.style==StockMenu.ACTION&&out.style==StockMenu.ACTION&&in.selectable()&&out.selectable(),"zoom rows: both there, below the wheel row, usable");
        ok("action.zoom_in".equals(in.text)&&"action.zoom_out".equals(out.text)&&in.value.length()==0,"zoom rows: their labels, no value");
        String title=menu.title();
        ok(!menu.tap(in)&&zoomed[0]==1&&zoomed[1]==1&&title.equals(menu.title()),"zoom in: one step in, the page stays and is not drawn again");
        ok(!menu.tap(out)&&!menu.tap(out)&&zoomed[0]==-1&&zoomed[1]==3&&title.equals(menu.title()),"zoom out: one step out per press");
        zoomChoice[0]="x";rows=menu.rows();
        for(int i=0;i<rows.length;i++)if(rows[i].id.startsWith("zoom."))ok(!rows[i].selectable()&&rows[i].locked()&&!menu.tap(rows[i]),"zoom rows: grey while the zoom is off");
        ok(zoomed[1]==3,"zoom rows: off passes nothing on");
        for(int c=0;c<3;c++){String lang=c==0?"de":c==1?"en":"pl";ok(!MenuCatalog.text("action.zoom_in",lang).equals("action.zoom_in")&&!MenuCatalog.text("action.zoom_out",lang).equals(MenuCatalog.text("action.zoom_in",lang))&&!MenuCatalog.text("short.zoom_step",lang).equals("short.zoom_step"),"zoom rows: texts in "+lang);}}
        {File viewsFile=new File(ram,"mst2-eu-feat-views"),sideFile=new File(ram,"mst2-eu-feat-side");ram.mkdirs();MenuSettings.store=new File(ram,"store21.conf").getPath();
         put(new File(MenuSettings.store),"settings.views=false\nsettings.eta=true\n");put(viewsFile,"0\n");MenuSettings.restore();
         ok(!viewsFile.exists()&&"settings.eta=true\n".equals(get(new File(MenuSettings.store))),"cluster view switch: the kept value and its file are gone after the start");
         put(sideFile,"auto\n");ok("b".equals(MenuSettings.open(null).get("settings.side")),"position: auto of an earlier version counts as small");
         put(sideFile,"p\n");ok("b".equals(MenuSettings.open(null).get("settings.side")),"position: middle of an earlier version counts as small");
         sideFile.delete();new File(MenuSettings.store).delete();}
        // 0.5.3.22: the row "Instruction position" left the menu: no setting, no row, a kept value and its file are cleaned out at the start
        {File layoutFile=new File(ram,"mst2-eu-layout.mode");MenuSettings.store=new File(ram,"store22.conf").getPath();
         put(new File(MenuSettings.store),"settings.layout=l\nsettings.eta=true\n");put(layoutFile,"l\n");MenuSettings.restore();
         ok(!layoutFile.exists()&&"settings.eta=true\n".equals(get(new File(MenuSettings.store))),"instruction position: the kept value and its file are gone after the start");
         boolean row22=false;for(int i=0;i<MenuCatalog.ITEMS.length;i++)if("settings.layout".equals(MenuCatalog.ITEMS[i][3]))row22=true;
         boolean table22=false;for(int i=0;i<MenuSettings.TABLE.length;i++)if("settings.layout".equals(MenuSettings.TABLE[i][0]))table22=true;
         ok(!row22&&!table22,"instruction position: no row and no setting any more");new File(MenuSettings.store).delete();}
        // 0.5.3.23: the note behind the tile of the main menu: a text in every language that names the place of the menu in that language
        {String[] langs={"de","en","pl","fr","nl","ru","tr","el"};for(int i=0;i<langs.length;i++){String note=MenuCatalog.text("ui.moved",langs[i]);
         ok(!"ui.moved".equals(note)&&note.indexOf("App-Connect > "+MenuCatalog.text("page.root",langs[i]))>0,"note behind the tile: names App-Connect and the page in "+langs[i]);}}
        System.out.println("MENU SETTINGS TESTS PASSED");
    }
}
