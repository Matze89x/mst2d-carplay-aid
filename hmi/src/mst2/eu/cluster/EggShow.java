package mst2.eu.cluster;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.nio.ByteBuffer;

/* AID2 build: the hidden page of the menu, a small dancing figure. This class owns the time and the files, the page itself (package mst2.eu.menu) only draws a picture.
 *
 * The pictures (four bytes per dot, not packed) and the film for the cluster (H.264) come from the jar (tools/make-egg.py). The pictures go to the page as they are: the first version
 * gave the radio JPEG files to load, the page stayed white on most tries; the second one gave it 16 bits per dot, and the radio drew none of them (car, 2026-12-27): its drawing
 * takes pictures of any kind but shows only those with red, green, blue and alpha as one byte each (checked in the program of the radio). The film lies in RAM while the page
 * is open: mst2-eu-egg.h264 for the video part, and last of all the file mst2-eu-egg, which says "play it": as long as it is there and the map of the phone runs in the
 * cluster, the video part shows the film in its place (native/delphi-qnx/include/dcc_egg.h). Everything is removed at the end; the page closes by itself after a minute.
 * A picture that the radio has not finished yet is not followed by the next one: the dance gets coarser then, never later. No class of the radio in here. */
public final class EggShow implements Runnable {
    /** The page. All calls come from the thread of the show. */
    public interface Screen {
        /** All pictures, before the first show(): red, green, blue, alpha, one byte each, the top line first. */
        void pictures(ByteBuffer[] pictures,int width,int height);
        /** Show this one of them. */
        void show(int picture);
        /** true: the last picture is on the screen, the next one may come. */
        boolean ready();
        /** The show is over by itself (time, or it is not possible here): close the page. */
        void over();
        /** For the log: how the drawing went. */
        String report();
    }
    static final String RAM="/dev/shmem/mst2-eu-egg",JAR="/mst2/eu/cluster/egg/";
    static final long MOST_MS=60000;
    static final int PATIENCE=25;                 // so many times "not ready" in a row, then the next picture all the same
    private static final Object ONE=new Object();

    private final Screen screen;private final String ram;
    private volatile boolean stop;
    EggShow(Screen screen,String ram){this.screen=screen;this.ram=ram;}

    static EggShow start(Screen screen){
        EggShow show=new EggShow(screen,RAM);
        Thread thread=new Thread(show,"mst2-eu-egg");
        thread.setDaemon(true);thread.start();
        return show;
    }

    /** The page is closed: ends the show and removes the files, soon and in its own thread. */
    public void stop(){stop=true;}

    /** true: the jar carries the pictures. */
    public static boolean there(){
        InputStream in=null;
        try{in=EggShow.class.getResourceAsStream(JAR+"radio.bin");return in!=null;}catch(Throwable error){return false;}
        finally{if(in!=null)try{in.close();}catch(Throwable ignored){}}
    }

    private static int le(byte[] b,int at,int bytes){int v=0;for(int i=0;i<bytes;i++)v|=(b[at+i]&255)<<(8*i);return v;}
    /** Milliseconds per piece, 0 = not such a file. */
    static int period(byte[] b){return b!=null&&b.length>=8&&b[0]=='E'&&b[1]=='G'&&b[2]=='G'&&b[3]=='1'?le(b,6,2):0;}
    /** Where the pieces begin, one more at the end; null = not such a file. */
    static int[] pieces(byte[] b){
        int ms=period(b);
        if(ms<20||ms>1000)return null;
        int count=le(b,4,2),at=8+4*count;
        if(count<1||count>99||b.length<at)return null;
        int[] begin=new int[count+1];
        for(int i=0;i<count;i++){
            int length=le(b,8+4*i,4)&0x7FFFFFFF;
            begin[i]=at;
            if(length<1||length>b.length-at)return null;
            at+=length;
        }
        begin[count]=at;
        return at==b.length?begin:null;
    }

    private static byte[] resource(String name)throws Exception{
        InputStream in=EggShow.class.getResourceAsStream(JAR+name);
        if(in==null)throw new Exception(name+" is not in the jar");
        try{
            byte[] all=new byte[65536];int used=0;
            for(;;){
                int n=in.read(all,used,all.length-used);
                if(n<0)break;
                used+=n;
                if(used==all.length){if(used>1024*1024)throw new Exception(name+" too long");byte[] more=new byte[used*2];System.arraycopy(all,0,more,0,used);all=more;}
            }
            byte[] exact=new byte[used];System.arraycopy(all,0,exact,0,used);
            return exact;
        }finally{in.close();}
    }
    private static void write(String path,byte[] data,int from,int length)throws Exception{
        FileOutputStream out=new FileOutputStream(path);
        try{out.write(data,from,length);}finally{out.close();}
    }
    private static void fill(InputStream in,byte[] to)throws Exception{
        for(int used=0;used<to.length;){int n=in.read(to,used,to.length-used);if(n<0)throw new Exception("radio.bin too short");used+=n;}
    }
    /** "EGG3", number of pictures, time per picture in ms, width, height (2 bytes each, low byte first), then the pictures. Returns the time per picture. */
    static int load(InputStream in,Screen screen)throws Exception{
        byte[] head=new byte[12];fill(in,head);
        int count=le(head,4,2),ms=le(head,6,2),width=le(head,8,2),height=le(head,10,2);
        if(head[0]!='E'||head[1]!='G'||head[2]!='G'||head[3]!='3'||count<1||count>99||ms<20||ms>1000||width<8||width>800||height<8||height>480||count*width*height>2000000)
            throw new Exception("radio.bin damaged");
        byte[] one=new byte[width*height*4];
        ByteBuffer[] all=new ByteBuffer[count];
        for(int i=0;i<count;i++){
            fill(in,one);
            all[i]=ByteBuffer.allocateDirect(one.length);
            all[i].put(one,0,one.length);all[i].rewind();
        }
        screen.pictures(all,width,height);
        return count*1024+ms;
    }

    public void run(){
        synchronized(ONE){                        // the files belong to one show at a time
            int shown=0;String problem=null;
            try{
                if(!stop){
                    film();
                    InputStream in=EggShow.class.getResourceAsStream(JAR+"radio.bin");
                    if(in==null)throw new Exception("radio.bin is not in the jar");
                    int loaded;
                    try{loaded=load(in,screen);}finally{in.close();}
                    shown=play(loaded>>10,loaded&1023);
                }
            }catch(Throwable error){problem=error.toString();}
            boolean self=!stop;
            new File(ram).delete();new File(ram+".h264").delete();
            if(self)try{screen.over();}catch(Throwable ignored){}
            String report="";
            try{report=", "+screen.report();}catch(Throwable ignored){}
            Stage.event("hidden page: "+(problem==null?shown+" pictures":problem)+report);
        }
    }

    /** The film for the cluster; without it only the radio dances. */
    private void film(){
        try{
            byte[] film=resource("cluster.bin");
            if(pieces(film)==null)throw new Exception("cluster.bin damaged");
            write(ram+".h264",film,0,film.length);
            write(ram,new byte[]{'1'},0,1);
        }catch(Throwable error){Stage.event("hidden page: no film for the cluster: "+error);}
    }

    private int play(int count,int period)throws InterruptedException{
        long gone=0,last=System.currentTimeMillis();int on=-1,refused=0,shown=0;
        while(!stop&&gone<MOST_MS&&count>0){
            int want=(int)(gone/period%count);
            if(want!=on){
                if(screen.ready()||++refused>=PATIENCE){refused=0;on=want;shown++;screen.show(want);}
            }
            Thread.sleep(20);
            long now=System.currentTimeMillis(),step=now-last;last=now;
            gone+=step<0||step>1000?20:step;
        }
        return shown;
    }
}
