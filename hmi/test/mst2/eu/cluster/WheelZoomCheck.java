package mst2.eu.cluster;

import java.io.File;
import java.io.FileInputStream;

public final class WheelZoomCheck {
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    private static String get(File file)throws Exception{if(!file.isFile())return "";FileInputStream in=new FileInputStream(file);byte[] b=new byte[64];int n=in.read(b);in.close();return n<=0?"":new String(b,0,n,"US-ASCII");}
    public static void main(String[] ignored)throws Exception{
        File file=new File(System.getProperty("java.io.tmpdir"),"zoomcheck"+System.currentTimeMillis());
        WheelZoom z=new WheelZoom(file.getPath());
        // 0.5.3.14: a press in the menu: "in" zooms in whatever the choice for the wheel keys says; off passes nothing on
        ok(WheelZoom.menuSteps(1,null)==1&&WheelZoom.menuSteps(-1,null)==-1&&WheelZoom.menuSteps(1,"n")==1&&WheelZoom.menuSteps(5,"n")==1&&WheelZoom.menuSteps(-9,"n")==-1,"menu zoom: one step per press");
        ok(WheelZoom.menuSteps(1,"u")==-1&&WheelZoom.menuSteps(-1,"u")==1,"menu zoom: turned first when the wheel keys are turned round, so that in stays in");
        ok(WheelZoom.menuSteps(1,"x")==0&&WheelZoom.menuSteps(-1,"0")==0&&WheelZoom.menuSteps(0,"n")==0,"menu zoom: off and no step pass nothing on");
        z.steps(0);ok(!file.exists(),"a stop alone writes nothing");
        z.steps(1);z.steps(1);z.steps(-1);ok("00000002 00000001\n".equals(get(file)),"single steps");
        z.steps(50);ok("00000010 00000001\n".equals(get(file)),"a large step is limited");
        z.steps(WheelZoom.HOLD_OUT);Thread.sleep(620);z.steps(0);
        String held=get(file);Thread.sleep(400);
        ok(held.startsWith("00000010 0000000")&&held.compareTo("00000010 00000003\n")>=0&&held.compareTo("00000010 00000005\n")<=0&&held.equals(get(file)),"held key: "+held);
        z.steps(WheelZoom.HOLD_IN);Thread.sleep(WheelZoom.HOLD_GAP_MS*(WheelZoom.HOLD_MAX+3));
        String top=get(file);ok(top.startsWith("00000022 "),"a held key without its end stops by itself: "+top);
        z.steps(1);ok(get(file).startsWith("00000023 "),"and goes on after that");
        ok(WheelZoom.text(0,99999999).equals("00000000 99999999\n"),"text");
        new WheelZoom(new File(file,"none").getPath()).steps(1);   // a file that cannot be written does no harm
        file.delete();
        System.out.println("WHEEL ZOOM TESTS PASSED");
    }
}
