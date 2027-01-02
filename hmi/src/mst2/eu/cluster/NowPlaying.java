package mst2.eu.cluster;

/* What the phone is playing, read from the now-playing object the radio's own iAP2 driver keeps (beta.30).
 * The driver writes the object /pps/iap2/nowplaying when iap2.cfg says [nowplaying] enable=yes. It is plain text: a first line "@nowplaying" and then one
 * attribute per line, "name:encoding:value" (encoding empty = text, "n" = number); a line may start with a flag in square brackets.
 * Read here: MediaItemTitle, MediaItemArtist, MediaItemAlbumTitle, PlaybackStatus (Playing, Paused, Stopped, SeekForward, SeekBackward), and for the
 * cover (beta.31) MediaItemArtworkFileTransferIdentifier and MediaItemArtworkSize: the radio's own CarPlay program stores the picture of the
 * track as /tmp/CarPlay_AlbumArt_<identifier>.jpeg. AID2 build, for the progress bar: MediaItemPlaybackDurationInMilliseconds and PlaybackElapsedTimeInMilliseconds.
 * Pure: no file access, no factory class; the file is read by TrackText. Never throws. */
final class NowPlaying {
    static final String FILE="/pps/iap2/nowplaying";
    static final int MAX_TEXT=120;                    // characters taken over per field (the cluster shows far less)
    static final int UNKNOWN=0,STOPPED=1,PLAYING=2,PAUSED=3;

    final String title,artist,album;
    final int playback;
    final long artId,artSize,duration,elapsed;          // -1 = not told; the last two in milliseconds

    private NowPlaying(String title,String artist,String album,int playback,long artId,long artSize,long duration,long elapsed){
        this.title=title;this.artist=artist;this.album=album;this.playback=playback;this.artId=artId;this.artSize=artSize;
        this.duration=duration;this.elapsed=elapsed;
    }

    static final NowPlaying NONE=new NowPlaying("","","",UNKNOWN,-1,-1,-1,-1);

    /** Something worth showing: a title, and the phone has not stopped. A pause keeps the text. */
    boolean usable(){return title.length()>0&&playback!=STOPPED;}

    /** The position does not count: it changes all the time. */
    /** 0.5.3.13: true = the title has to go out to the cluster once more. The cover part changed the source it tells the cluster (CarPlay to USB or back); the
     *  title went out BEFORE that change, and a cluster that empties its title line when the source changes would stay empty. Only while our text is used at all. */
    static boolean titleAgain(boolean sourceSwitched,boolean enabled,boolean carplayAudio){return sourceSwitched&&enabled&&carplayAudio;}

    /** 0.5.3.18: while CarPlay plays and a title is known, the title goes out again every KEEP_ROUNDS rounds of the reader (a round is about one second), also when
     *  nothing changed. A cluster that missed or dropped one status then shows the right title a moment later. xPaiiN/mst2-carplay-vc (read, nothing copied) sends at
     *  least once a second for its progress line; we have no such line and send less often. */
    static final int KEEP_ROUNDS=3;
    static boolean keepAlive(int rounds,boolean enabled,boolean carplayAudio,boolean usable){return enabled&&carplayAudio&&usable&&rounds%KEEP_ROUNDS==0;}

    boolean same(NowPlaying other){
        return other!=null&&duration==other.duration&&playback==other.playback&&artId==other.artId&&artSize==other.artSize&&title.equals(other.title)&&artist.equals(other.artist)&&album.equals(other.album);
    }

    private static String clean(String value){
        StringBuffer out=new StringBuffer();
        for(int i=0;i<value.length()&&out.length()<MAX_TEXT;i++){
            char c=value.charAt(i);
            if(c=='\\'&&i+1<value.length()&&(value.charAt(i+1)=='n'||value.charAt(i+1)=='t')){out.append(' ');i++;continue;}
            out.append(c<' '?' ':c);
        }
        return out.toString().trim();
    }

    static final String ART_PREFIX="/tmp/CarPlay_AlbumArt_",ART_SUFFIX=".jpeg";

    /** The file the radio's CarPlay program stores the picture of this track in; null when the phone told no picture. */
    String artPath(){return artId<0||artId>0xffffffffL?null:ART_PREFIX+artId+ART_SUFFIX;}

    private static long number(String value){
        value=value.trim();
        if(value.length()==0||value.length()>10)return -1;
        long n=0;
        for(int i=0;i<value.length();i++){char c=value.charAt(i);if(c<'0'||c>'9')return -1;n=n*10+(c-'0');}
        return n;
    }

    private static int playback(String value){
        if(value.equals("Playing")||value.equals("SeekForward")||value.equals("SeekBackward"))return PLAYING;
        if(value.equals("Paused"))return PAUSED;
        if(value.equals("Stopped"))return STOPPED;
        return UNKNOWN;
    }

    /** The content of the object as text; null, an empty text or a text that is not the now-playing object give NONE. */
    static NowPlaying parse(String text){
        if(text==null)return NONE;
        String title="",artist="",album="";
        int state=UNKNOWN;
        long artId=-1,artSize=-1,duration=-1,elapsed=-1;
        boolean head=false;
        int at=0;
        while(at<text.length()){
            int end=text.indexOf('\n',at);
            if(end<0)end=text.length();
            String line=text.substring(at,end);
            at=end+1;
            if(line.endsWith("\r"))line=line.substring(0,line.length()-1);
            if(line.startsWith("[")){int close=line.indexOf(']');if(close<0)continue;line=line.substring(close+1);}
            if(line.startsWith("@")){head=line.equals("@nowplaying");continue;}
            int first=line.indexOf(':');
            if(first<=0)continue;
            int second=line.indexOf(':',first+1);
            if(second<0)continue;
            String name=line.substring(0,first),value=line.substring(second+1);
            if(name.equals("MediaItemTitle"))title=clean(value);
            else if(name.equals("MediaItemArtist"))artist=clean(value);
            else if(name.equals("MediaItemAlbumTitle"))album=clean(value);
            else if(name.equals("PlaybackStatus"))state=playback(value.trim());
            else if(name.equals("MediaItemArtworkFileTransferIdentifier"))artId=number(value);
            else if(name.equals("MediaItemArtworkSize"))artSize=number(value);
            else if(name.equals("MediaItemPlaybackDurationInMilliseconds"))duration=number(value);
            else if(name.equals("PlaybackElapsedTimeInMilliseconds"))elapsed=number(value);
        }
        if(!head)return NONE;
        return new NowPlaying(title,artist,album,state,artId,artSize,duration,elapsed);
    }
}
