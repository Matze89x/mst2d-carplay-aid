package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.util.ArrayList;

/* Short trips and the boot-loop breaker, the logs to the card, the hidden page. */
public final class DailyCheck {
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    private static void put(File file,String text)throws Exception{FileOutputStream out=new FileOutputStream(file);try{out.write(text.getBytes("US-ASCII"));}finally{out.close();}}
    private static String get(File file)throws Exception{byte[] b=new byte[(int)file.length()];FileInputStream in=new FileInputStream(file);try{in.read(b);}finally{in.close();}return new String(b,"US-ASCII");}
    private static void clear(File file){File[] all=file.listFiles();for(int i=0;all!=null&&i<all.length;i++)clear(all[i]);file.delete();}

    private static void power(){
        PowerOff p=new PowerOff();
        for(int i=0;i<PowerOff.UNSEEN-1;i++)ok(!p.look(0,false),"never on: patient");
        ok(p.look(0,false)&&!p.look(0,false),"never on, off for 10 s: once");
        p=new PowerOff();
        ok(!p.look(5,false)&&!p.look(2,true)&&!p.look(0,false)&&!p.look(1,false)&&p.look(0,false),"on, then off or clock: 1.5 s");
        p=new PowerOff();p.look(2,true);
        for(int i=0;i<100;i++)ok(!p.look(0,true)&&!p.look(2,false)&&!p.look(5,false)&&!p.look(-1,false),"switched off by the key with the ignition on, on without ignition, not known: no end of a trip");
        ok(!p.look(0,false)&&!p.look(0,false)&&!p.look(2,false)&&!p.look(0,false)&&!p.look(0,false)&&p.look(1,false),"in a row");
    }

    /** DCC_BOOT_RUNS_OK of dcc_boot.h (beta.41: 12, before 3). */
    private static final int RUNS_OK=12;

    /** What the native parts do at a start (dcc_boot_decide): count, trip above the limit. */
    private static boolean boot(File journal)throws Exception{
        Object[] r=Guard.parse(journal.exists()?get(journal):null);
        char phase=r==null?'P':((Character)r[0]).charValue(),reason=r==null?'-':((Character)r[2]).charValue();int boots=r==null?1:((Integer)r[1]).intValue()+1;
        if(phase=='T')return false;
        if(boots>(phase=='P'?2:RUNS_OK)){put(journal,Guard.format('T',boots,'B'));return false;}
        put(journal,Guard.format(phase,boots,reason));
        return true;
    }

    private static void breaker(File dir)throws Exception{
        File state=new File(dir,"state"),journal=new File(dir,"boot.dat"),none=new File(dir,"nojournal");
        String s=state.getPath(),j=journal.getPath(),n=none.getPath();
        put(state,"1");
        put(journal,Guard.format('O',0,'-'));
        for(int day=0;day<30;day++){
            for(int i=0;i<4;i++){ok(boot(journal),"short trip "+day+"/"+i+" is allowed");ok(Guard.takeBack(s,j,n),"and taken back");}
            ok(boot(journal)&&Guard.confirmStep(s,j,n)==Guard.CONFIRM_DONE&&get(journal).equals("J1 O 00 - 5483\n"),"a longer trip confirms and clears the count");
        }
        // beta.51: a boot that was taken back at power-off and then stayed up (the radio went on again): the confirmation clears the take-back digit
        put(journal,Guard.format('O',0,'-'));
        for(int drive=0;drive<12;drive++){
            ok(boot(journal)&&Guard.takeBack(s,j,n),"drive "+drive+": taken back at first");
            ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_DONE&&get(journal).equals("J1 O 00 - 5483\n"),"drive "+drive+": then confirmed, the digit is gone");
        }
        put(journal,Guard.format('O',0,'9'));
        ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_DONE&&get(journal).equals("J1 O 00 - 5483\n"),"a journal O 00 9 is cleared by a confirmed boot");
        ok(Guard.confirmStep(s,j,n)==Guard.CONFIRM_DONE&&get(journal).equals("J1 O 00 - 5483\n"),"and a clean journal is left alone");
        put(journal,Guard.format('P',0,'-'));
        ok(boot(journal)&&Guard.takeBack(s,j,n)&&boot(journal)&&boot(journal)&&!boot(journal),"trial phase: the short trip is free, two crashes in a row still trip");
        ok(!Guard.takeBack(s,j,n)&&Guard.isTripped(get(journal)),"a tripped breaker is not touched");
        put(journal,Guard.format('O',0,'-'));
        for(int i=0;i<RUNS_OK;i++)ok(boot(journal),"crash "+i+" after a confirmed install still runs");
        ok(!boot(journal)&&Guard.isTripped(get(journal)),"the 13th crash in a row trips");
        put(journal,Guard.format('O',0,'-'));
        int starts=0;while(boot(journal)){starts++;Guard.takeBack(s,j,n);ok(starts<50,"ends");}
        ok(starts==Guard.TAKE_BACKS+RUNS_OK,"a radio that crashes with the ignition off: ends after "+starts);
        put(journal,Guard.format('O',1,'-'));put(state,"0");
        ok(!Guard.takeBack(s,j,n),"the native parts stayed off this boot");
        put(state,"1");put(none,"");ok(!Guard.takeBack(s,j,n),"no journal by design");none.delete();
        put(journal,Guard.format('O',0,'-'));ok(!Guard.takeBack(s,j,n)&&get(journal).equals("J1 O 00 - 5483\n"),"nothing open");
        put(journal,"J1 O 01 - 0000\n");ok(!Guard.takeBack(s,j,n),"damaged");
        journal.delete();ok(!Guard.takeBack(s,j,n)&&!journal.exists(),"never created");
    }

    private static void logs(File dir)throws Exception{
        File ram=new File(dir,"ram"),per=new File(dir,"per"),card=new File(dir,"card"),empty=new File(dir,"empty");
        ram.mkdir();per.mkdir();card.mkdir();empty.mkdir();
        put(new File(ram,"mst2-eu-stage.txt"),"a");put(new File(ram,"other"),"c");new File(ram,"mst2-eu-folder").mkdir();put(new File(per,"mst2-eu-ap.log"),"line\n");
        String[] from={ram.getPath(),per.getPath(),new File(dir,"missing").getPath()};
        ok(LogSaver.card(new String[]{new File(dir,"missing").getPath(),empty.getPath(),card.getPath()})==null,"an empty folder is no card");
        put(new File(card,"delphi.sh"),"x");
        File found=LogSaver.card(new String[]{empty.getPath(),card.getPath()});
        ok(found!=null&&found.getName().equals("card"),"the card");
        File one=LogSaver.save(card,from),two=LogSaver.save(card,from);
        ok(one.getName().equals("run-1")&&two.getName().equals("run-2")&&one.getParentFile().getName().equals("logs-from-menu"),"a new folder each time");
        ok(one.list().length==2&&get(new File(one,"mst2-eu-stage.txt")).equals("a")&&get(new File(one,"mst2-eu-ap.log")).equals("line\n"),"only the files of this project");
        ok(LogSaver.save(new File(dir,"missing"),from)==null&&LogSaver.save(card,new String[]{empty.getPath()})==null,"not writable, or nothing copied: no success");
        // 0.5.1.13: the saved folder names the installed version
        File mark=new File(dir,"installed-mark");put(mark,"MST2_EU_VW_P0879D 0.5.1.13\n");
        ok(LogSaver.version(mark,two)&&get(new File(two,LogSaver.VERSION_NAME)).equals("MST2_EU_VW_P0879D 0.5.1.13\n")&&two.list().length==3,"the installed version is put into the saved folder");
        ok(!LogSaver.version(new File(dir,"no-mark"),one)&&one.list().length==2&&LogSaver.MARKER.equals("/extbin/apps/mst2-eu-carplay-maps/.installed"),"no mark: no file, and the mark is the installer's");
        // beta.45: nothing private onto the card (the texts that look like a position or an identification are put together here, the repository holds none)
        String rmc="$"+"GP"+"RMC",gga="$"+"GN"+"GGA",id="TESTTEST"+"TEST12345";
        put(new File(ram,"mst2-eu-rgi.state"),"active=1\nstate=1\nstreet=Main St\nafter=Short Rd\nrtt=10\nsay=Turn left\nlanes=0\n");
        put(new File(ram,"mst2-eu-syslog.tmp"),"left over");
        File three=LogSaver.save(card,from);
        ok(get(new File(three,"mst2-eu-rgi.state")).equals("active=1\nstate=1\nrtt=10\nlanes=0\n"),"the working file of the arrows reaches the card without its street lines");
        ok(three.list().length==3&&!LogSaver.wanted("mst2-eu-syslog.tmp")&&LogSaver.wanted("mst2-eu-rgi.state"),"a left over raw system log is never copied");
        ok(get(new File(ram,"mst2-eu-rgi.state")).indexOf("street=Main St")>0,"the file on the radio itself stays as it is");
        StringBuffer far=new StringBuffer("far ");
        for(int i=0;i<LogSaver.LINE_MAX;i++)far.append('x');
        File raw=new File(dir,"system.raw"),clean=new File(dir,"system.txt");
        put(raw,"Jan 01 00:00:10 a normal line\nx (n=  12)[    1] NMEASentence: "+rmc+",1,A,2,N\npos "+gga+",5\nan NMEA line without a sentence\nother $PAGCD,1\nid "+id+" end\n"+id+"\n"
            +"sum ABCDEF0123456789AB kept\nlower "+id.toLowerCase()+" kept\n"+far+"\nprice $5 and GPU kept\nlast "+id);
        ok(LogSaver.copy(raw,clean,LogSaver.SYSTEM)&&get(clean).equals("Jan 01 00:00:10 a normal line\nsum ABCDEF0123456789AB kept\nlower "+id.toLowerCase()+" kept\nprice $5 and GPU kept\n"),
            "system log: position lines, lines with a 17-character identification and overlong lines are left out, the rest stays: "+get(clean));
        put(raw,"one\ntwo");
        ok(LogSaver.copy(raw,clean,LogSaver.SYSTEM)&&get(clean).equals("one\ntwo")&&LogSaver.copy(raw,clean,LogSaver.RAW)&&get(clean).equals("one\ntwo"),"a last line without an end is kept");
        ok(!LogSaver.copy(new File(dir,"missing"),clean,LogSaver.SYSTEM)&&!clean.exists(),"a filtered copy that fails leaves no file");
    }


    private static void drive(File dir)throws Exception{
        File ram=new File(dir,"dram");ram.mkdir();
        File carrier=new File(ram,"mst2-eu-carrier.state"),log=new File(dir,"mst2-eu-drive.log"),old=new File(dir,"mst2-eu-drive.log.1");
        String c="# head\nstate=2\nleaves=1\nleave_backlog=0\nleave_dropped=0\nhard_exits=0\nunits_out=";
        ok(DriveLog.number("a=5\nab=7\nb=x\n","ab")==7&&DriveLog.number("a=5\nab=7","a")==5&&DriveLog.number("a=5\nb=x\n","b")==-1&&DriveLog.number("","a")==-1,"numbers");
        DriveLog d=new DriveLog(log.getPath(),ram.getPath());
        ok(!d.look(false,"",1,0)&&!d.look(false,"",0,0)&&!log.exists(),"no CarPlay: nothing to write");
        put(carrier,c+"100\n");StringBuffer big=new StringBuffer();for(int i=0;i<60000;i++)big.append((char)('a'+i%26));put(new File(ram,"mst2-eu-stage-events.log"),big+"END\n");
        long t=1000;
        for(int i=0;i<200;i++,t+=10000)ok(!d.look(true,"day "+i,1,t),"a drive without trouble writes nothing");
        ok(d.look(true,"last",0,t)&&log.isFile()&&!old.exists(),"ignition off: written");
        String s=get(log);
        ok(s.indexOf("ignition off")>0&&s.indexOf("day 81 ")>0&&s.indexOf("day 80 ")<0&&s.indexOf("last way=2 units=100")>s.indexOf("day 199 ")&&s.indexOf("END")>0&&s.length()<60000,"the last 20 minutes in their order and the end of the events");
        ok(!d.look(false,"",0,t+=10000)&&!d.look(false,"",1,t+=10000)&&!d.look(false,"",0,t+=10000),"ignition on and off again without CarPlay: not written again");
        d=new DriveLog(log.getPath(),ram.getPath());          // the next start
        d.look(true,"two",1,t=5000);put(carrier,c.replace('0','1')+"200\n");
        ok(d.look(true,"two",1,t+=10000)&&get(old).equals(s)&&get(log).indexOf("the map broke off")>0,"a break: written at once, the drive before is kept");
        int n=0;
        for(int i=2;i<200;i++){put(carrier,"leave_backlog="+i*9+"\nleave_dropped=0\nhard_exits=0\n");if(d.look(true,"x",1,t+=10000))n++;}
        ok(n==DriveLog.SAVES-1&&get(old).equals(s),"breaks all the time: a few times per start only, "+n);
        ok(d.look(true,"off",0,t+=10000)&&new File(dir,"mst2-eu-drive.log.tmp").exists()==false,"and once more at the end");
        ok(!new DriveLog(new File(dir,"no/x").getPath(),ram.getPath()).look(true,"",1,0),"nothing");
        d=new DriveLog(new File(dir,"no/x").getPath(),ram.getPath());d.look(true,"",1,0);ok(!d.look(true,"",0,0),"not writable: no harm");
        ok(LogSaver.wanted(log.getName())&&LogSaver.wanted(old.getName()),"the menu copies it");
        ok(!LogSaver.wanted("mst2-eu-debug")&&LogSaver.wanted("mst2-eu-debug.log"),"the empty RAM mark of the debug switch is not copied as a log");
        log.delete();old.delete();
    }

    private static void debug(File dir)throws Exception{
        File mark=new File(dir,"mst2-eu-debug");
        String[] marks={new File(dir,"missing").getPath(),mark.getPath()};
        Debug d=new Debug(marks);
        ok(d.state(1000)==Debug.OPEN&&d.state(1500)==Debug.OPEN,"no marker yet: the answer is open");
        put(mark,"");
        ok(d.state(2500)==Debug.OPEN,"not looked at again within two seconds");
        ok(d.state(3000)==Debug.ON&&d.state(999999)==Debug.ON,"the marker is found: on");
        ok(new File(dir,"missing").isFile()&&new File(dir,"missing").length()==0,"found on the card: the RAM mark (first place of the list) is written, empty");
        ok(new File(dir,"missing").delete(),"(test: RAM mark removed again)");
        Debug ram=new Debug(new String[]{mark.getPath(),new File(dir,"missing").getPath()});
        ok(ram.state(1)==Debug.ON&&!new File(dir,"missing").exists(),"found at the RAM place itself: nothing else is written");
        mark.delete();ok(d.state(1000000)==Debug.ON,"and it stays on");
        d=new Debug(marks);
        ok(d.state(1000)==Debug.OPEN&&d.state(1000+Debug.LOOK_MS-1)==Debug.OPEN,"looked for during the first three minutes");
        ok(d.state(1000+Debug.LOOK_MS)==Debug.OFF,"no marker in that time: off");
        put(mark,"");ok(d.state(1000+Debug.LOOK_MS+5000)==Debug.OFF,"a marker that comes later changes nothing until the next start");
        mark.delete();
        new File(dir,"folder").mkdir();
        ok(new Debug(new String[]{new File(dir,"folder").getPath()}).state(1)==Debug.OPEN,"a folder of that name is no marker");
        ok(Debug.on(),"on a computer the switch is on");
        // 0.5.2.16: the view of the cluster goes to the CarPlay part as one character; only "normal" and "large" are known views
        ok(ViewLog.carFile(1).equals("1")&&ViewLog.carFile(2).equals("2")&&ViewLog.carFile(0).equals("0")&&ViewLog.carFile(7).equals("0")&&ViewLog.carFile(-1).equals("0"),"view for the CarPlay part: 1 normal, 2 large, everything else unknown");
    }

    /** beta.50: the day/night design of the car goes into its RAM file on every change, and only then. */
    private static void carNight(File dir)throws Exception{
        File file=new File(dir,"night.car");String before=CarNight.file;
        CarNight.file=file.getPath();CarNight.forget();
        try{
            ok("1".equals(CarNight.content(1))&&"2".equals(CarNight.content(2))&&"0".equals(CarNight.content(0))&&"0".equals(CarNight.content(-1))&&"0".equals(CarNight.content(3)),"car night: 1 day, 2 night, anything else not known");
            ok(CarNight.take(2)&&"2\n".equals(get(file)),"car night: the first value is written");
            ok(file.delete()&&!CarNight.take(2)&&!file.exists(),"car night: the same value again writes nothing");
            ok(CarNight.take(1)&&"1\n".equals(get(file))&&CarNight.take(-1)&&"0\n".equals(get(file))&&CarNight.take(2)&&"2\n".equals(get(file)),"car night: every change is written");
            // 0.5.3.15: the low beam counts too: on = night design, whatever the service says; off or not known = the service alone
            ok("2".equals(CarNight.combined(1,1))&&"2".equals(CarNight.combined(2,1))&&"2".equals(CarNight.combined(-1,1))&&"1".equals(CarNight.combined(1,0))&&"2".equals(CarNight.combined(2,0))&&"1".equals(CarNight.combined(1,-1))&&"0".equals(CarNight.combined(-1,0)),"low beam: the rule");
            CarNight.take(1);ok("1\n".equals(get(file))&&CarNight.lowBeam(1)&&"2\n".equals(get(file)),"low beam on by day: the file says night design");
            ok(!CarNight.lowBeam(1)&&CarNight.take(2)&&"2\n".equals(get(file))&&!CarNight.lowBeam(0)&&"2\n".equals(get(file)),"low beam off while the service says night: still night design");
            ok(CarNight.take(1)&&"1\n".equals(get(file))&&CarNight.lowBeam(1)&&CarNight.lowBeam(-1)&&"1\n".equals(get(file)),"low beam not known any more: the service alone counts again");
            CarNight.forget();file.delete();ok(!CarNight.lowBeam(0)&&!file.exists()&&CarNight.lowBeam(1)&&"2\n".equals(get(file))&&CarNight.take(1)&&"2\n".equals(get(file)),"low beam before the service answered: only on is written, and it stays over a day answer");
            {String keep=CarNight.file;CarNight.forget();CarNight.take(1);CarNight.file=new File(new File(dir,"missing"),"x").getPath();
            ok(!CarNight.lowBeam(1),"low beam: a write that fails is no change");CarNight.file=keep;ok(!CarNight.take(1)&&"2\n".equals(get(file)),"low beam: the failed write is made up for at the next look of the service");}
            CarNight.forget();CarNight.take(2);
            // 0.5.3.12: the record of all settings is written on a change only
            File set=new File(dir,"settings.txt");SettingsRecord.forget();
            ok(SettingsRecord.take("a=1\n",set.getPath())&&"a=1\n".equals(get(set))&&set.delete()&&!SettingsRecord.take("a=1\n",set.getPath())&&!set.exists(),"settings record: written once");
            ok(SettingsRecord.take("a=2\n",set.getPath())&&"a=2\n".equals(get(set))&&!SettingsRecord.take(null,set.getPath()),"settings record: a change is written, nothing is none");
            ok(!SettingsRecord.take("a=3\n",new File(new File(dir,"missing"),"x").getPath())&&SettingsRecord.take("a=3\n",set.getPath()),"settings record: a write that fails is tried again");
            // 0.5.3.11: the low beam, a record next to the day/night value
            File light=new File(dir,"light.car");String lightBefore=CarNight.lightFile;CarNight.lightFile=light.getPath();
            ok("1 0".equals(CarNight.lightContent(true,0))&&"0 2".equals(CarNight.lightContent(false,2)),"car light: content");
            ok(CarNight.light(true,0)&&"1 0\n".equals(get(light)),"car light: the first value is written");
            ok(light.delete()&&!CarNight.light(true,0)&&!light.exists(),"car light: the same value again writes nothing");
            ok(CarNight.light(false,0)&&"0 0\n".equals(get(light))&&CarNight.light(false,1)&&"0 1\n".equals(get(light)),"car light: every change is written, also of the validity");
            ok("2\n".equals(get(file)),"car light: the day/night file is untouched by it");
            CarNight.lightFile=new File(new File(dir,"missing"),"x").getPath();
            ok(!CarNight.light(true,0),"car light: a write that fails is no change");
            CarNight.lightFile=lightBefore;
            CarNight.file=new File(new File(dir,"missing"),"x").getPath();
            ok(!CarNight.take(1),"car night: a write that fails is no change");
            CarNight.file=file.getPath();
            ok(CarNight.take(1)&&"1\n".equals(get(file)),"car night: and is tried again at the next call");
        }finally{CarNight.file=before;CarNight.forget();}
    }

    public static void main(String[] ignored)throws Exception{
        File dir=new File(System.getProperty("java.io.tmpdir"),"daily-check");clear(dir);dir.mkdir();
        power();breaker(dir);logs(dir);drive(dir);debug(dir);carNight(dir);
        clear(dir);
        System.out.println("DailyCheck ok");
    }
}
