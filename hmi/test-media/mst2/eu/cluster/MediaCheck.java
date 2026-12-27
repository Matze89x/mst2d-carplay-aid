package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.framework.ASLFrameworkAPI;
import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.internal.avdc.audio.browser.transformer.ExtendedListEntry;
import de.vw.mib.asl.internal.list.impl.GenericASLList;
import de.vw.mib.asl.internal.media.clients.browser.cover.CoverBrowserListHandler;
import de.vw.mib.asl.internal.media.clients.player.CapabilityProperties;
import org.dsi.ifc.global.ResourceLocator;
import org.dsi.ifc.media.Capabilities;
import generated.de.vw.mib.asl.internal.ListManager;
import generated.de.vw.mib.asl.internal.avdc.audio.transformer.AVDCAudioCurrentTrackInfoCollector;

import java.lang.reflect.InvocationHandler;
import java.lang.reflect.Method;
import java.lang.reflect.Proxy;

/* MediaScreen against the row class of the radio (MIBHMI.jar) and a stand-in for the list. */
public final class MediaCheck {
    static int checks;static String details="",numbers="";
    static void check(boolean ok,String what){checks++;if(!ok){System.out.println("FAILED: "+what+"\n"+Stage.log);System.exit(1);}}
    static Object any(Class type){
        return Proxy.newProxyInstance(MediaCheck.class.getClassLoader(),new Class[]{type},new InvocationHandler(){
            public Object invoke(Object self,Method method,Object[] in)throws Throwable{
                if(method.getName().equals("valueChangedInteger")){numbers+=in[0]+"="+in[1]+" ";return null;}
                if(method.getName().equals("valueChangedBoolean")){details+=in[0]+"="+in[1]+" ";return null;}
                Class back=method.getReturnType();
                return back.isInterface()?any(back):null;
            }
        });
    }
    static NowPlaying track(String title,String artist){return NowPlaying.parse("@nowplaying\nMediaItemTitle::"+title+"\nMediaItemArtist::"+artist+"\nMediaItemAlbumTitle::Album\nPlaybackStatus::Playing\n");}
    static NowPlaying time(String state,int length){return NowPlaying.parse("@nowplaying\nMediaItemTitle::Time\nMediaItemPlaybackDurationInMilliseconds:n:"+length+"\nPlaybackStatus::"+state+"\n");}
    static AVDCAudioCurrentTrackInfoCollector row(){return (AVDCAudioCurrentTrackInfoCollector)ListManager.list.rows[0];}

    public static void main(String[] in){
        ASLFrameworkFactory.api=(ASLFrameworkAPI)any(ASLFrameworkAPI.class);
        GenericASLList list=ListManager.list;
        AVDCAudioCurrentTrackInfoCollector radio=new AVDCAudioCurrentTrackInfoCollector();radio.avdc_audio_current_track_info__title=" ";
        Object[] stock=new AVDCAudioCurrentTrackInfoCollector[]{radio};list.rows=stock;
        MediaScreen.update(false,NowPlaying.NONE,null,-1);check(list.updates==0&&ListManager.asked==0,"nothing wanted: the list is not even looked at");
        MediaScreen.update(true,track("Song","Band"),null,-1);
        check(ListManager.asked==58&&list.updates==1&&row()!=radio&&row().avdc_audio_current_track_info__title.equals("Song")&&row().avdc_audio_current_track_info__artist.equals("Band")&&row().avdc_audio_current_track_info__album.equals("Album")&&row().avdc_audio_current_track_info__cover==null,"empty row exchanged");
        check(list.rows instanceof AVDCAudioCurrentTrackInfoCollector[],"the radio casts the array to this type");
        check(details.equals("2781=true 2781=true 48=false "),"details on: "+details);
        MediaScreen.update(true,track("Song","Band"),null,-1);check(list.updates==1,"same track: not written again");
        MediaScreen.update(true,track("Song","Band"),"/tmp/CarPlay_AlbumArt_1.jpeg",-1);check(list.updates==2&&row().avdc_audio_current_track_info__cover!=null&&row().avdc_audio_current_track_info__is_cover_available,"cover follows");
        MediaScreen.update(true,track("Next","Band"),null,-1);check(list.updates==3&&row().avdc_audio_current_track_info__title.equals("Next")&&row().avdc_audio_current_track_info__cover==null,"next track");
        // the radio writes its empty row again: ours comes back
        list.rows=stock;MediaScreen.update(true,track("Next","Band"),null,-1);check(list.updates==4&&row().avdc_audio_current_track_info__title.equals("Next"),"after an empty row of the radio");
        // CarPlay ends: the row of the radio is back
        MediaScreen.update(false,NowPlaying.NONE,null,-1);check(list.rows==stock&&list.updates==5&&details.indexOf("2781=false 2781=false ")>0,"row of the radio put back");
        MediaScreen.update(false,NowPlaying.NONE,null,-1);check(list.updates==5,"only once");
        // a track of the radio itself is never touched
        radio.avdc_audio_current_track_info__title="Own";MediaScreen.update(true,track("Song","Band"),null,-1);check(list.rows==stock&&list.updates==5,"own track of the radio stays");
        radio.avdc_audio_current_track_info__title="";radio.avdc_audio_current_track_info__filename="a.mp3";MediaScreen.update(true,track("Song","Band"),null,-1);check(list.rows==stock,"own file without a title stays");
        radio.avdc_audio_current_track_info__filename="";MediaScreen.update(true,track("Song","Band"),null,-1);check(list.updates==6,"empty again: ours");
        // the radio starts its own track meanwhile, then CarPlay ends: nothing is put back over it
        AVDCAudioCurrentTrackInfoCollector own=new AVDCAudioCurrentTrackInfoCollector();own.avdc_audio_current_track_info__title="Own 2";Object[] played=new AVDCAudioCurrentTrackInfoCollector[]{own};
        list.rows=played;MediaScreen.update(true,track("Song","Band"),null,-1);MediaScreen.update(false,NowPlaying.NONE,null,-1);check(list.rows==played&&list.updates==6,"own track started meanwhile stays");
        // the radio writes into our row in place
        list.rows=stock;MediaScreen.update(true,track("Song","Band"),null,-1);row().avdc_audio_current_track_info__title="Own 3";Object[] same=list.rows;
        MediaScreen.update(false,NowPlaying.NONE,null,-1);check(list.rows==same,"a row the radio wrote into is not taken back");
        list.rows=null;MediaScreen.update(true,track("Song","Band"),null,-1);check(row().avdc_audio_current_track_info__title.equals("Song"),"no rows at all");
        MediaScreen.update(false,NowPlaying.NONE,null,-1);
        // the picture in the middle and the buttons
        GenericASLList covers=ListManager.covers;ExtendedListEntry entry=CoverBrowserListHandler.entry();ResourceLocator radioCover=new ResourceLocator("radio");
        entry.setVisibleCover(radioCover);CoverBrowserListHandler.active(radioCover);covers.size=0;covers.single=0;list.rows=stock;
        Capabilities before=new Capabilities();CapabilityProperties.updateCapabilities(before);
        MediaScreen.update(true,track("Song","Band"),"/tmp/1.jpeg",-1);
        check(MediaScreen.showing()&&covers.size==1&&covers.single==1&&covers.last==entry&&entry.isActive&&"/tmp/1.jpeg".equals(entry.getVisibleCover().url),"cover in the middle");
        Capabilities mine=CapabilityProperties.now();check(mine!=before&&mine.skipFwd&&mine.skipBwd&&mine.play&&mine.pause&&mine.detailInfos&&mine.resume&&!mine.playTime&&numbers.endsWith("29=1 "),"buttons on: "+numbers);
        int told=CapabilityProperties.updates;MediaScreen.update(true,track("Song","Band"),"/tmp/1.jpeg",-1);check(covers.single==1&&CapabilityProperties.updates==told,"nothing new: nothing written");
        MediaScreen.update(true,track("Two","Band"),"/tmp/2.jpeg",-1);check(covers.single==2&&"/tmp/2.jpeg".equals(entry.getVisibleCover().url),"next cover");
        entry.setVisibleCover(null);CapabilityProperties.updateCapabilities(null);MediaScreen.update(true,track("Two","Band"),"/tmp/2.jpeg",-1);
        check(covers.single==3&&entry.getVisibleCover()!=null&&CapabilityProperties.now()!=null,"the radio took both back: ours again");
        MediaScreen.update(true,NowPlaying.parse("@nowplaying\nMediaItemTitle::Two\nPlaybackStatus::Paused\n"),"/tmp/2.jpeg",-1);check(numbers.endsWith("29=2 "),"pause: "+numbers);
        MediaScreen.update(true,track("Three","Band"),null,-1);check(entry.getVisibleCover()==radioCover&&covers.single==4,"a track without a cover");
        MediaScreen.update(true,track("Three","Band"),"/tmp/3.jpeg",-1);CoverBrowserListHandler.open(true);MediaScreen.update(true,track("Four","Band"),"/tmp/4.jpeg",-1);
        check(covers.single==5&&MediaScreen.showing(),"an album list is open: no cover, the rest goes on");CoverBrowserListHandler.open(false);
        MediaScreen.update(true,track("Four","Band"),"/tmp/4.jpeg",-1);check(covers.single==6,"closed again");
        MediaScreen.update(false,NowPlaying.NONE,null,-1);check(!MediaScreen.showing()&&entry.getVisibleCover()==radioCover&&CapabilityProperties.now()==null,"all given back");
        // the radio starts its own source: its buttons and its cover stay
        MediaScreen.update(true,track("Song","Band"),"/tmp/1.jpeg",-1);CapabilityProperties.updateCapabilities(before);ResourceLocator cd=new ResourceLocator("cd");entry.setVisibleCover(cd);
        MediaScreen.update(false,NowPlaying.NONE,null,-1);check(CapabilityProperties.now()==before&&entry.getVisibleCover()==cd,"own source started meanwhile");
        // back from the CD: its old row does not stand in the way when the USB button stands for the phone
        list.rows=played;MediaScreen.update(true,track("Song","Band"),null,-1);check(list.rows==played,"without the choice: stays");
        MediaKey.phone=true;MediaScreen.update(true,track("Song","Band"),null,-1);check(row().avdc_audio_current_track_info__title.equals("Song"),"with the choice: the phone");
        MediaKey.phone=false;MediaScreen.update(false,NowPlaying.NONE,null,-1);check(list.rows==played,"and back");
        // the button: the stock part writes its own state, the driver presses
        list.rows=stock;radio.avdc_audio_current_track_info__title=" ";CapabilityProperties.updateCapabilities(null);numbers="";
        NowPlaying plays=time("Playing",200000),rests=time("Paused",200000);
        MediaScreen.update(true,plays,null,-1);MediaScreen.update(true,plays,null,-1);check(numbers.equals("29=1 29=1 "),"written at every look: "+numbers);
        numbers="";MediaScreen.pressed(false);check(numbers.equals("29=2 "),"pause pressed: at once");MediaScreen.update(true,plays,null,-1);check(numbers.equals("29=2 29=2 "),"the phone has not answered yet");
        MediaScreen.update(true,rests,null,-1);MediaScreen.update(true,plays,null,-1);check(numbers.equals("29=2 29=2 29=2 29=1 "),"answered; then the phone counts again: "+numbers);
        // the progress bar
        check(details.endsWith("48=false ")&&!CapabilityProperties.now().playTime,"position not known: no bar");
        numbers="";MediaScreen.update(true,plays,null,61500);
        check(numbers.equals("29=1 14=139000 13=61500 ")&&details.endsWith("48=true ")&&CapabilityProperties.now().playTime&&CapabilityProperties.now().totalPlaytime&&!CapabilityProperties.now().setTimePos&&row().avdc_audio_current_track_info__total_time==200000,"progress bar: "+numbers+details);
        told=CapabilityProperties.updates;int rowsTold=list.updates;MediaScreen.update(true,plays,null,62500);check(CapabilityProperties.updates==told&&list.updates==rowsTold&&numbers.endsWith("14=138000 13=62500 "),"goes on, nothing else written");
        numbers="";MediaScreen.time(63100);check(numbers.equals("14=137000 13=63100 ")&&CapabilityProperties.updates==told&&list.updates==rowsTold,"the next second in between: "+numbers);
        numbers="";MediaScreen.time(-1);check(numbers.equals(""),"position lost: nothing");
        MediaScreen.update(true,track("Radio stream","Band"),null,5000);numbers="";MediaScreen.time(6000);check(numbers.equals(""),"no bar: no time");check(details.endsWith("48=false ")&&row().avdc_audio_current_track_info__total_time==0,"no length: no bar");
        MediaScreen.update(true,plays,null,1000);numbers="";MediaScreen.update(false,NowPlaying.NONE,null,-1);check(numbers.equals("13=0 14=0 ")&&CapabilityProperties.now()==null&&list.rows==stock,"given back");
        MediaScreen.pressed(true);MediaScreen.time(9000);check(numbers.equals("13=0 14=0 "),"pressed without our row: nothing");
        CapabilityProperties.updateCapabilities(before);MediaScreen.update(true,plays,null,1000);MediaScreen.update(true,track("Radio stream","Band"),null,-1);MediaScreen.update(false,NowPlaying.NONE,null,-1);check(CapabilityProperties.now()==before,"the buttons of the radio come back also when the bar came and went");
        check(Stage.log.indexOf("progress bar on")>0,"told");
        check(Stage.log.indexOf("failed")<0,"no error");
        System.out.println("MediaCheck: "+checks+" checks ok");
    }
}
