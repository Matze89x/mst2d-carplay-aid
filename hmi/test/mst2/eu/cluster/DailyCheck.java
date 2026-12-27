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

    /** What the native parts do at a start (dcc_boot_decide): count, trip above the limit. */
    private static boolean boot(File journal)throws Exception{
        Object[] r=Guard.parse(journal.exists()?get(journal):null);
        char phase=r==null?'P':((Character)r[0]).charValue(),reason=r==null?'-':((Character)r[2]).charValue();int boots=r==null?1:((Integer)r[1]).intValue()+1;
        if(phase=='T')return false;
        if(boots>(phase=='P'?2:3)){put(journal,Guard.format('T',boots,'B'));return false;}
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
        put(journal,Guard.format('P',0,'-'));
        ok(boot(journal)&&Guard.takeBack(s,j,n)&&boot(journal)&&boot(journal)&&!boot(journal),"trial phase: the short trip is free, two crashes in a row still trip");
        ok(!Guard.takeBack(s,j,n)&&Guard.isTripped(get(journal)),"a tripped breaker is not touched");
        put(journal,Guard.format('O',0,'-'));
        ok(boot(journal)&&boot(journal)&&boot(journal)&&!boot(journal),"three crashes in a row still trip");
        put(journal,Guard.format('O',0,'-'));
        int starts=0;while(boot(journal)){starts++;Guard.takeBack(s,j,n);ok(starts<50,"ends");}
        ok(starts==Guard.TAKE_BACKS+3,"a radio that crashes with the ignition off: ends after "+starts);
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
        put(new File(ram,"mst2-eu-stage.txt"),"a");put(new File(ram,"mst2-eu-egg-01.jpg"),"b");put(new File(ram,"other"),"c");new File(ram,"mst2-eu-folder").mkdir();put(new File(per,"mst2-eu-ap.log"),"line\n");
        String[] from={ram.getPath(),per.getPath(),new File(dir,"missing").getPath()};
        ok(LogSaver.card(new String[]{new File(dir,"missing").getPath(),empty.getPath(),card.getPath()})==null,"an empty folder is no card");
        put(new File(card,"delphi.sh"),"x");
        File found=LogSaver.card(new String[]{empty.getPath(),card.getPath()});
        ok(found!=null&&found.getName().equals("card"),"the card");
        File one=LogSaver.save(card,from),two=LogSaver.save(card,from);
        ok(one.getName().equals("zapis-1")&&two.getName().equals("zapis-2")&&one.getParentFile().getName().equals("logi-z-menu"),"a new folder each time");
        ok(one.list().length==2&&get(new File(one,"mst2-eu-stage.txt")).equals("a")&&get(new File(one,"mst2-eu-ap.log")).equals("line\n"),"only the files of this project");
        ok(LogSaver.save(new File(dir,"missing"),from)==null&&LogSaver.save(card,new String[]{empty.getPath()})==null,"not writable, or nothing copied: no success");
    }

    private static void egg(final File dir)throws Exception{
        ok(EggShow.pieces(null)==null&&EggShow.pieces(new byte[7])==null&&EggShow.pieces("EGG1xxxxxxxxxxxx".getBytes())==null,"no such file");
        byte[] two={'E','G','G','1',2,0,78,0,1,0,0,(byte)128,2,0,0,0,9,8,7};
        int[] at=EggShow.pieces(two);
        ok(EggShow.period(two)==78&&at.length==3&&at[0]==16&&at[1]==17&&at[2]==19,"two pieces, the key bit is no length");
        for(int i=0;i<two.length;i++){byte[] cut=new byte[i];System.arraycopy(two,0,cut,0,i);ok(EggShow.pieces(cut)==null,"cut at "+i);}
        byte[] small=new byte[12+2*8*8*4];small[0]='E';small[1]='G';small[2]='G';small[3]='3';small[4]=2;small[6]=78;small[8]=8;small[10]=8;for(int i=12;i<small.length;i++)small[i]=(byte)(i<268?1:2);
        final int[] got=new int[1];
        EggShow.Screen taker=new EggShow.Screen(){public void pictures(java.nio.ByteBuffer[] p,int w,int h){got[0]=p.length*1000+p[0].get(255)*100+p[1].get(0)*10+(w==8&&h==8?1:0);}public void show(int n){}public boolean ready(){return true;}public void over(){}public String report(){return "";}};
        int loaded=EggShow.load(new java.io.ByteArrayInputStream(small),taker);
        ok(loaded>>10==2&&(loaded&1023)==78&&got[0]==2121,"two raw pictures: "+got[0]);
        for(int i=0;i<small.length;i+=i<12?1:37){byte[] cut=new byte[i];System.arraycopy(small,0,cut,0,i);boolean bad=false;try{EggShow.load(new java.io.ByteArrayInputStream(cut),taker);}catch(Exception e){bad=true;}ok(bad,"raw pictures cut at "+i);}
        if(!EggShow.there()){System.out.println("  (no pictures of the hidden page here: show not run)");return;}
        final String ram=new File(dir,"mst2-eu-egg").getPath();
        final ArrayList seen=new ArrayList();final boolean[] over=new boolean[1],film=new boolean[1];final int[] size=new int[1];
        EggShow show=new EggShow(new EggShow.Screen(){
            public void pictures(java.nio.ByteBuffer[] p,int w,int h){size[0]=p.length;for(int i=0;i<p.length;i++)if(p[i].remaining()!=w*h*4||!p[i].isDirect()||(p[i].get(0)&255)!=255||(p[i].get(1)&255)!=255||(p[i].get(3)&255)!=255)throw new RuntimeException("picture "+i);}
            public void show(int n){if(n<0||n>=size[0])throw new RuntimeException("no picture "+n);if(new File(ram).isFile()&&EggShowFiles.whole(ram+".h264"))film[0]=true;seen.add(new Integer(n));}
            public String report(){return "test";}
            public boolean ready(){return true;}
            public void over(){over[0]=true;}
        },ram);
        Thread t=new Thread(show);t.start();Thread.sleep(1500);show.stop();t.join(5000);
        ok(!t.isAlive()&&!over[0]&&film[0]&&seen.size()>=5&&seen.size()<=11,"the show runs in step: "+seen.size());
        ok(seen.get(0).toString().equals("0")&&seen.get(1).toString().equals("1"),"in order");
        String[] left=dir.list();for(int i=0;i<left.length;i++)ok(!left[i].startsWith("mst2-eu-egg"),"everything removed, still there: "+left[i]);
        over[0]=false;
        t=new Thread(new EggShow(new EggShow.Screen(){public void pictures(java.nio.ByteBuffer[] p,int w,int h){throw new RuntimeException("not here");}public void show(int p){}public String report(){return "";}public boolean ready(){return true;}public void over(){over[0]=true;}},new File(dir,"missing/x").getPath()));
        t.start();t.join(5000);
        ok(over[0],"not possible here: the page is closed");
    }
    static final class EggShowFiles{static boolean whole(String path){try{File f=new File(path);byte[] b=new byte[(int)f.length()];FileInputStream in=new FileInputStream(f);try{in.read(b);}finally{in.close();}return EggShow.pieces(b)!=null;}catch(Exception e){return false;}}}

    private static void near(int is,int hour,int minute,String what){ok(Math.abs(is-hour*60-minute)<=12,what+": "+is/60+":"+is%60);}
    private static void daynight(File dir)throws Exception{
        ok(DayNight.weekday(2026,12,27)==0&&DayNight.weekday(2024,2,29)==4,"weekday");
        ok(!DayNight.summer(2026,3,28)&&DayNight.summer(2026,3,29)&&DayNight.summer(2026,10,24)&&!DayNight.summer(2026,10,25)&&!DayNight.summer(2026,12,27),"summer time 2026");
        // sun 3 degrees below the horizon at 52 N 19 E: about 20 to 25 minutes outside sunrise and sunset
        int[] winter=DayNight.borders(2026,12,27),spring=DayNight.borders(2026,3,20),high=DayNight.borders(2026,6,21);
        near(winter[0],7,28,"winter light");near(winter[1],15,51,"winter dark");near(spring[0],5,39,"spring light");near(spring[1],18,3,"spring dark");near(high[0],4,4,"summer light");near(high[1],21,29,"summer dark");
        ok(DayNight.look(2026,12,27,11,20)==DayNight.DAY&&DayNight.look(2026,12,27,14,17)==DayNight.DAY&&DayNight.look(2026,12,27,20,31)==DayNight.NIGHT&&DayNight.look(2026,12,27,5,0)==DayNight.NIGHT,"the times of the drives");
        ok(DayNight.look(2015,2,1,7,0)==DayNight.UNKNOWN&&DayNight.look(2026,13,1,7,0)==DayNight.UNKNOWN&&DayNight.look(2026,1,1,24,0)==DayNight.UNKNOWN,"no valid clock");
        for(int y=2020;y<2100;y+=9)for(int m=1;m<=12;m++)for(int d=1;d<=31;d++){int[] b=DayNight.borders(y,m,d);ok(b[0]>180&&b[0]<480&&b[1]>900&&b[1]<1320&&DayNight.look(y,m,d,12,0)==DayNight.DAY&&DayNight.look(y,m,d,0,30)==DayNight.NIGHT,"every day "+y+"-"+m+"-"+d);}
        File f=new File(dir,"night");
        ok(DayNight.write(f.getPath(),1)&&get(f).equals("1")&&DayNight.write(f.getPath(),0)&&get(f).equals("0")&&DayNight.write(f.getPath(),-1)&&get(f).equals("-")&&!DayNight.write(new File(dir,"no/x").getPath(),1),"file");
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
        log.delete();old.delete();
    }

    public static void main(String[] ignored)throws Exception{
        File dir=new File(System.getProperty("java.io.tmpdir"),"daily-check");clear(dir);dir.mkdir();
        power();breaker(dir);logs(dir);daynight(dir);drive(dir);egg(dir);
        clear(dir);
        System.out.println("DailyCheck ok");
    }
}
