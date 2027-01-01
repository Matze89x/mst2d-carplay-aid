package mst2.eu.cluster;

public final class NowPlayingCheck {
    static NowPlaying at(String title,int length,int position,String state){return NowPlaying.parse("@nowplaying\nMediaItemTitle::"+title+"\nMediaItemPlaybackDurationInMilliseconds:n:"+length+(position<0?"":"\nPlaybackElapsedTimeInMilliseconds:n:"+position)+"\nPlaybackStatus::"+state+"\n");}
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    private static void views(){
        ViewLog log=new ViewLog();
        if(log.take()!=null)throw new RuntimeException("empty view log");
        if(!log.note(5,"50/54/0","1")||log.note(6,"50/54/0","1")||!log.note(7,"50/54/0","0"))throw new RuntimeException("only changes");
        String text=log.take();
        if(text.indexOf("seen 3\n5 50/54/0 1\n7 50/54/0 0\n")<0||log.take()!=null)throw new RuntimeException("view log text "+text);
        for(int i=0;i<100;i++)log.note(i,"a",""+i);
        for(int i=0;i<1000;i++)log.note(i,"k"+i,"v");
        int lines=0;text=log.take();for(int i=0;i<text.length();i++)if(text.charAt(i)=='\n')lines++;
        if(lines!=ViewLog.LINES+1)throw new RuntimeException("limits "+lines);
        if(!"2 (large) validity 1".equals(ViewLog.view(2,1))||!"1 (normal) validity 0".equals(ViewLog.view(1,0))||!"0 (unknown) validity 2".equals(ViewLog.view(0,2))
            ||!"3 (display view 1) validity 1".equals(ViewLog.view(3,1))||!"12 (display view 10) validity 1".equals(ViewLog.view(12,1))
            ||!"13 (not named) validity 1".equals(ViewLog.view(13,1))||!"-1 (not named) validity 0".equals(ViewLog.view(-1,0)))throw new RuntimeException("cluster view names (0.5.1.11)");
        if(!"1".equals(ViewLog.carFile(1))||!"2".equals(ViewLog.carFile(2))||!"0".equals(ViewLog.carFile(0))||!"0".equals(ViewLog.carFile(3))||!"0".equals(ViewLog.carFile(-1)))throw new RuntimeException("cluster view for the CarPlay part (0.5.1.12)");
        if(!"len=2".equals(ViewLog.bytes(41,new byte[]{65,66}))||!"len=5 01 ff 00 02".equals(ViewLog.bytes(50,new byte[]{1,-1,0,2,3})))throw new RuntimeException("no content of phone units");
    }
    public static void main(String[] ignored){views();
        NowPlaying a=NowPlaying.parse("@nowplaying\nMediaItemTitle::Blue Monday\nMediaItemArtist::New Order\nMediaItemAlbumTitle::Substance\nPlaybackStatus::Playing\nPlaybackElapsedTimeInMilliseconds:n:1200\n");
        ok(a.title.equals("Blue Monday")&&a.artist.equals("New Order")&&a.album.equals("Substance")&&a.playback==NowPlaying.PLAYING&&a.usable(),"plain object");
        NowPlaying b=NowPlaying.parse("[n]@nowplaying\r\n[n]MediaItemTitle::A: B\\nC\r\nPlaybackStatus::Paused\r\n");
        ok(b.title.equals("A: B C")&&b.artist.equals("")&&b.playback==NowPlaying.PAUSED&&b.usable(),"flags, CR, colon and escaped line break in a value; pause keeps the text");
        ok(!NowPlaying.parse("@nowplaying\nMediaItemTitle::X\nPlaybackStatus::Stopped\n").usable(),"stopped is not shown");
        ok(!NowPlaying.parse("@nowplaying\nMediaItemArtist::X\nPlaybackStatus::Playing\n").usable(),"no title is not shown");
        ok(NowPlaying.parse(null)==NowPlaying.NONE&&NowPlaying.parse("")==NowPlaying.NONE&&NowPlaying.parse("@other\nMediaItemTitle::X\n")==NowPlaying.NONE,"missing or foreign object");
        ok(NowPlaying.parse("@nowplaying\nMediaItemTitle\n:::\nMediaItemTitle:\n").title.equals(""),"broken lines are skipped");
        StringBuffer many=new StringBuffer("@nowplaying\nMediaItemTitle::");
        for(int i=0;i<500;i++)many.append('x');
        ok(NowPlaying.parse(many.toString()).title.length()==NowPlaying.MAX_TEXT,"long text is cut");
        ok(a.same(NowPlaying.parse("@nowplaying\nPlaybackStatus::Playing\nMediaItemAlbumTitle::Substance\nMediaItemArtist::New Order\nMediaItemTitle::Blue Monday\n"))&&!a.same(b)&&!a.same(null),"same");
        NowPlaying c=NowPlaying.parse("@nowplaying\nMediaItemTitle::X\nMediaItemArtworkFileTransferIdentifier:n:17\nMediaItemArtworkSize:n:40123\nPlaybackStatus::Playing\n");
        ok(c.artId==17&&c.artSize==40123&&"/tmp/CarPlay_AlbumArt_17.jpeg".equals(c.artPath()),"picture file of the track");
        ok(a.artId==-1&&a.artPath()==null&&NowPlaying.parse("@nowplaying\nMediaItemTitle::X\nMediaItemArtworkFileTransferIdentifier:n:1x\n").artPath()==null,"no or broken picture number");
        ok(!c.same(NowPlaying.parse("@nowplaying\nMediaItemTitle::X\nMediaItemArtworkFileTransferIdentifier:n:18\nMediaItemArtworkSize:n:40123\nPlaybackStatus::Playing\n")),"another picture is a change");
        // the position in the track
        ok(a.elapsed==1200,"position read");
        ok(at("A",200000,5000,"Playing").same(at("A",200000,9000,"Playing"))&&!at("A",200000,5000,"Playing").same(at("A",100000,5000,"Playing"))&&at("A",200000,5000,"Playing").duration==200000,"the position alone is no change, the length is");
        TrackClock k=new TrackClock();
        final long L=TrackClock.LEAD_MS;
        ok(k.look(at("A",200000,5000,"Playing"),1000)==5000+L&&k.look(at("A",200000,5000,"Playing"),1250)==5250+L&&k.look(at("A",200000,5000,"Playing"),3100)==7100+L,"counted between two messages");
        ok(k.look(at("A",200000,7000,"Playing"),4100)==8100+L&&k.look(at("A",200000,7000,"Playing"),5100)==9000+L,"a second late: the count goes slower, not back");
        ok(k.look(at("A",200000,3000,"Playing"),5100)==3000+L,"far off: taken at once");
        ok(k.look(at("A",200000,7900,"Paused"),5100)==7900&&k.look(at("A",200000,7900,"Paused"),9100)==7900&&k.look(at("A",200000,7900,"Playing"),10100)==8900,"pause: exactly what the phone says");
        ok(k.look(at("A",200000,150000,"Playing"),11100)==150000+L,"a jump");
        ok(k.look(at("A",200000,150000,"Playing"),5000000)==150250+L&&k.look(at("A",200000,150000,"Playing"),100)==150500+L,"the clock of the radio was set");
        ok(k.look(at("B",60000,150000,"Playing"),5100)==L&&k.look(at("B",60000,150000,"Playing"),6100)==1000+L,"next track, the old position still in the file");
        ok(k.look(at("B",60000,0,"Playing"),7100)==L&&k.look(at("C",60000,0,"Playing"),8100)==1000+L,"position first, title a moment later");
        for(int i=0;i<70;i++)k.look(at("C",60000,0,"Playing"),9100+i*1000);ok(k.look(at("C",60000,0,"Playing"),80000)==60000,"not beyond the end");
        ok(k.look(at("D",60000,0,"Playing"),81000)==L,"both begin at 0");
        ok(k.look(at("D",60000,-1,"Playing"),82000)==-1&&k.look(NowPlaying.NONE,83000)==-1&&k.look(null,84000)==-1&&k.look(at("D",60000,4000,"Playing"),85000)==4000+L,"not told, nothing plays, and again");
        // even seconds: messages up to a second early or late, looks as the reader makes them; every second on the screen lasts about a second, and the end is right
        k=new TrackClock();java.util.Random chance=new java.util.Random(7);long time=1000,told=0,change=time,second=-1;boolean first=true;
        while(time<301000){
            long real=time-1000;
            if(real%7000<300&&real-told>3000)told=real+chance.nextInt(1601)-800;
            long p=k.look(at("E",400000,(int)Math.max(0,told),"Playing"),time);
            if(p/1000!=second){
                ok(p/1000==second+1,"no second left out, never back: "+second+" -> "+p/1000);
                if(second>=0&&!first)ok(time-change>=860&&time-change<=1150,"second "+second+" lasted "+(time-change));
                first=second<0;second=p/1000;change=time;
            }
            ok(Math.abs(p-L-real)<1700,"near the phone "+(p-L-real));
            time+=k.untilNext(250);
        }
        ok(new TrackClock().untilNext(250)==250,"nothing plays: the long pause");
        System.out.println("NowPlayingCheck ok");
    }
}
