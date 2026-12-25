package mst2.eu.cluster;

public final class NowPlayingCheck {
    private static void ok(boolean value,String message){if(!value)throw new RuntimeException(message);}
    public static void main(String[] ignored){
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
        System.out.println("NowPlayingCheck ok");
    }
}
