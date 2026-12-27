package mst2.eu.cluster;

import de.vw.mib.asl.api.devicehandling.ASLDeviceHandlingFactory;
import de.vw.mib.asl.api.devicehandling.Device;
import de.vw.mib.asl.api.devicehandling.Devices;
import de.vw.mib.asl.api.devicehandling.Medium;
import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.framework.api.framework.Services;
import de.vw.mib.asl.internal.avdc.audio.browser.transformer.ExtendedListEntry;
import de.vw.mib.asl.internal.list.impl.GenericASLList;
import de.vw.mib.asl.internal.media.clients.browser.cover.CoverBrowserListHandler;
import de.vw.mib.asl.internal.media.clients.player.CapabilityProperties;
import de.vw.mib.asl.internal.media.playback.CurrentAudioSourceState;
import de.vw.mib.asl.internal.media.sourcehandling.controller.SourceIconController;
import generated.de.vw.mib.asl.internal.ListManager;
import generated.de.vw.mib.asl.internal.avdc.audio.transformer.AVDCAudioCurrentTrackInfoCollector;

import org.dsi.ifc.global.ResourceLocator;
import org.dsi.ifc.media.Capabilities;

import java.lang.reflect.Field;

/* AID2 build, an experiment: the CarPlay track on the MEDIA screen of the radio itself.
 *
 * Stock behaviour: the screen reads title, artist, album and cover from one list with one row (58, written by the class TrackInfo of the media part). While
 * CarPlay plays, the media part has no active source and writes an empty row. Here: while CarPlay is the audio source and the phone has a title, that empty
 * row is exchanged for one with the values of the phone; a row with a track of the radio's own is never touched. When CarPlay stops, the row of the radio is
 * put back. Only what the screen shows is changed: no source is chosen, no audio connection is asked for or given up.
 *
 * The picture on that screen does not come from this list (its cover is only the blurred background) but from the list of the cover flow (2350): as long as
 * no album list is open it has one row, a fixed entry of CoverBrowserListHandler with the cover of the active track. That entry gets the picture of the
 * phone, and the one of the radio back at the end. The buttons of the screen are grey without an active source; while our row is there the radio is told
 * that back, next, play and pause are possible. What is pressed is handed to the phone by MediaKey.
 *
 * Play and pause (read from the views of P0879D, viewhandler.zip): the button shows "pause" when property 29 is 1, 6 or 7, and "play" with every other number; pressed it
 * sends "pause" with 1 and "play" with 2, nothing with any other number. These are the numbers of the media part, not those of its player (3 = playing, 5 = paused), which
 * were written here before: so the button showed "play" all the time and did nothing. The stock part writes its own state now and then: ours is written at every look.
 *
 * Progress bar: it is there when the source is ready (property 9) and property 48 says that time and length are known. It takes the position from property 13
 * and the length from the row, both in milliseconds; property 14 is the time that is left. The position comes from TrackClock, four times a second, and is written
 * when the second on the screen changes (time()). It cannot be dragged.
 *
 * The same class writes down (events of the diagnosis, only changes, at most NOTES lines) what the media part knows of its sources while CarPlay plays: type,
 * flags, number of media, error of the medium, the source it marks and the state of the screen. That tells why USB 1 cannot be chosen. No names.
 *
 * ASL thread only. Own error budget; off alone: /dev/shmem/mst2-eu-feat-mediascreen with "0" as first character. Unchecked in a car. */
final class MediaScreen {
    static final String SWITCH="/dev/shmem/mst2-eu-feat-mediascreen";
    static final int TRACK_LIST=58,COVER_LIST=2350,DETAILS_PROPERTY=2781,STATE_PROPERTY=29,STATE_PLAYING=1,STATE_PAUSED=2,TIME_KNOWN=48,TIME_PLAYED=13,TIME_LEFT=14,ERROR_LIMIT=3,NOTES=40;
    static final long PRESSED_MS=4000;

    private static AVDCAudioCurrentTrackInfoCollector ours;      // the row handed over last, null = the row of the radio is in place
    private static Object[] stock;                               // the row of the radio that was there before
    private static NowPlaying shown;
    private static String shownCover;
    private static int errors,notes;
    private static String lastSources="";
    private static boolean told;
    private static int coverErrors,buttonErrors,expected,untold;
    private static long expectedAt;
    private static boolean timeTold;
    private static boolean flowTold;
    private static ResourceLocator picture;                      // the picture in the cover flow, null = the one of the radio is there
    private static Capabilities buttons,stockButtons;            // what the radio was told last, null = its own values are in place
    private MediaScreen(){}

    /** want: CarPlay plays or the USB button stands for the phone, this part is on and the phone has a title. cover: the complete picture file or null.
     *  at: the position in the track in milliseconds, -1 = not known. */
    static void update(boolean want,NowPlaying now,String cover,long at){
        if(errors>=ERROR_LIMIT)return;
        try{
            row(want,now,cover);
        }catch(Throwable error){
            errors++;Stage.event("media screen: failed: "+error);
        }
        if(coverErrors<ERROR_LIMIT)try{picture(ours==null?null:cover);}
        catch(Throwable error){coverErrors++;Stage.event("media screen: cover failed: "+error);}
        if(buttonErrors<ERROR_LIMIT)try{buttons(ours!=null,now,at);}
        catch(Throwable error){buttonErrors++;Stage.event("media screen: buttons failed: "+error);}
    }

    /** true: the screen shows the track of the phone (ASL thread). */
    static boolean showing(){return ours!=null;}

    private static Object of(Class type,String name)throws Exception{
        Field field=type.getDeclaredField(name);
        field.setAccessible(true);
        return field.get(null);
    }

    /** The picture in the middle of the screen. null: the one of the radio comes back. */
    private static void picture(String cover)throws Exception{
        if(cover==null&&picture==null)return;
        ExtendedListEntry entry=(ExtendedListEntry)of(CoverBrowserListHandler.class,"TEMP_COVER");
        if(((Boolean)of(CoverBrowserListHandler.class,"mCoverFlowEnabled")).booleanValue()){       // an album list is open: its rows are not ours
            if(!flowTold){flowTold=true;Stage.event("media screen: an album list is open, no cover");}
            picture=null;
            return;
        }
        GenericASLList list=ListManager.getGenericASLList(COVER_LIST);
        if(list==null||entry==null)return;
        if(cover==null){
            boolean mine=entry.getVisibleCover()==picture;
            picture=null;
            if(!mine)return;
            entry.setVisibleCover((ResourceLocator)of(CoverBrowserListHandler.class,"mActiveTrackCover"));
        }else{
            if(picture!=null&&entry.getVisibleCover()==picture&&cover.equals(picture.url)&&list.getSize()>0)return;
            if(picture==null)Stage.event("media screen: cover handed to the MEDIA screen, rows "+list.getSize());
            picture=new ResourceLocator(cover);
            entry.isActive=true;
            entry.setVisibleCover(picture);
        }
        if(list.getSize()<1)list.setSize(1);
        list.updateListItem(0,entry);
    }

    /** The driver pressed play or pause: the button follows at once, the phone is believed again when it says the same or after PRESSED_MS. */
    static void pressed(boolean play){
        if(buttons==null||buttonErrors>=ERROR_LIMIT)return;
        try{
            expected=play?STATE_PLAYING:STATE_PAUSED;expectedAt=System.currentTimeMillis();
            number(STATE_PROPERTY,expected);
        }catch(Throwable error){buttonErrors++;Stage.event("media screen: button failed: "+error);}
    }

    /** The number for the button: what the phone says, but the press of the driver for a moment. */
    private static int state(int phone){
        int says=phone==NowPlaying.PAUSED?STATE_PAUSED:STATE_PLAYING;
        long since=System.currentTimeMillis()-expectedAt;
        if(expected==says||since<0||since>=PRESSED_MS)expected=0;
        return expected==0?says:expected;
    }

    /** Back, next, play and pause of the screen and its progress bar: possible while our row is there. */
    private static void buttons(boolean on,NowPlaying now,long at)throws Exception{
        if(!on&&buttons==null)return;
        Object there=of(CapabilityProperties.class,"mCapabilities");
        if(!on){
            boolean mine=there==buttons;
            Capabilities back=stockButtons;
            buttons=null;stockButtons=null;expected=0;
            if(mine){
                number(TIME_PLAYED,0);number(TIME_LEFT,0);
                CapabilityProperties.updateCapabilities(back);if(back==null)details(false);
            }
            return;
        }
        boolean time=now.duration>0&&at>=0;
        boolean fresh=buttons==null||there!=buttons||buttons.playTime!=time;
        if(fresh){
            if(buttons==null)Stage.event("media screen: buttons switched on, before "+(there==null?"none":"some"));
            if(there!=buttons)stockButtons=(Capabilities)there;
            Capabilities next=new Capabilities();
            next.skipFwd=next.skipBwd=next.play=next.pause=next.resume=next.detailInfos=true;
            next.playTime=next.totalPlaytime=time;
            CapabilityProperties.updateCapabilities(next);
            buttons=next;
            details(true);
        }
        number(STATE_PROPERTY,state(now.playback));
        services().getASLPropertyManager().valueChangedBoolean(TIME_KNOWN,time);
        if(time){
            length=now.duration;
            position(at);
        }
        if(time&&!timeTold){timeTold=true;Stage.event("media screen: progress bar on");}
        if(!time&&!timeTold&&++untold==10)Stage.event("media screen: no progress bar so far, the phone tells the length: "+(now.duration>0?"yes":"no")+", the position: "+(at>=0?"yes":"no"));
    }

    private static long length;
    private static void position(long at){
        long left=length/1000-at/1000;
        number(TIME_LEFT,(int)(left<0?0:left*1000));number(TIME_PLAYED,(int)at);
    }

    /** The next second of the same track, between two calls of update. */
    static void time(long at){
        if(ours==null||buttons==null||!buttons.playTime||at<0||buttonErrors>=ERROR_LIMIT)return;
        try{position(at);}catch(Throwable error){buttonErrors++;Stage.event("media screen: time failed: "+error);}
    }

    private static void number(int property,int value){services().getASLPropertyManager().valueChangedInteger(property,value);}

    private static boolean blank(String text){return text==null||text.trim().length()==0;}

    /** true: the row holds a track of the radio's own media player. */
    static boolean stockTrack(Object row){
        if(!(row instanceof AVDCAudioCurrentTrackInfoCollector))return false;
        AVDCAudioCurrentTrackInfoCollector info=(AVDCAudioCurrentTrackInfoCollector)row;
        return !blank(info.avdc_audio_current_track_info__title)||!blank(info.avdc_audio_current_track_info__filename)||!blank(info.avdc_audio_current_track_info__artist);
    }

    static AVDCAudioCurrentTrackInfoCollector make(NowPlaying now,String cover){
        AVDCAudioCurrentTrackInfoCollector info=new AVDCAudioCurrentTrackInfoCollector();
        info.avdc_audio_current_track_info__title=now.title;
        info.avdc_audio_current_track_info__artist=now.artist;
        info.avdc_audio_current_track_info__album=now.album;
        info.avdc_audio_current_track_info__cover=cover==null?null:new ResourceLocator(cover);
        info.avdc_audio_current_track_info__is_cover_available=cover!=null;
        info.avdc_audio_current_track_info__total_time=now.duration>0&&now.duration<Integer.MAX_VALUE?(int)now.duration:0;
        return info;
    }

    private static void row(boolean want,NowPlaying now,String cover){
        if(!want&&ours==null)return;
        GenericASLList list=ListManager.getGenericASLList(TRACK_LIST);
        if(list==null)return;
        Object[] rows=list.getDSIObjects();
        Object first=rows!=null&&rows.length>0?rows[0]:null;
        // the row is still ours only when nobody wrote into it either (the radio fills its row in place)
        boolean mine=ours!=null&&first==ours&&shown!=null&&shown.title.equals(ours.avdc_audio_current_track_info__title);
        if(!want){
            if(mine&&stock!=null){
                list.updateList(stock);
                if(!stockTrack(stock.length>0?stock[0]:null))details(false);
            }
            ours=null;stock=null;shown=null;shownCover=null;
            return;
        }
        if(!mine){
            if(stockTrack(first)&&first!=ours&&!MediaKey.standsForPhone()){ours=null;stock=null;shown=null;return;}     // the radio plays something itself
            stock=rows;
        }else if(now.same(shown)&&(cover==null?shownCover==null:cover.equals(shownCover)))return;
        AVDCAudioCurrentTrackInfoCollector next=make(now,cover);
        list.updateList(new AVDCAudioCurrentTrackInfoCollector[]{next});
        ours=next;shown=now;shownCover=cover;
        details(true);
        if(!told){told=true;Stage.event("media screen: track of the phone handed to the MEDIA screen, cover "+(cover==null?"no":"yes"));}
    }

    private static void details(boolean on){services().getASLPropertyManager().valueChangedBoolean(DETAILS_PROPERTY,on);}
    private static Services services(){return ASLFrameworkFactory.getASLFrameworkAPI().getServices();}

    /** Writes down what the media part knows of its sources when it changed. */
    static void note(){
        if(notes>=NOTES)return;
        String text;
        try{text=sources();}catch(Throwable error){text="not readable: "+error;}
        if(text.equals(lastSources))return;
        lastSources=text;notes++;
        Stage.event("media sources: "+text);
    }

    private static String sources()throws Exception{
        StringBuffer out=new StringBuffer();
        Field marked=SourceIconController.class.getDeclaredField("previousAudioSource");
        marked.setAccessible(true);
        out.append("marked=").append(marked.getInt(SourceIconController.getInstance())).append(" state=").append(CurrentAudioSourceState.get());
        Devices all=ASLDeviceHandlingFactory.getDeviceHandlingApi().getDevices();
        for(int i=0;all!=null&&i<all.count()&&i<12;i++){
            Device device=all.get(i);
            if(device==null||device.getCurrentInfo()==null)continue;
            out.append(" [type=").append(device.getCurrentInfo().getDeviceType()).append(" flags=").append(Integer.toHexString(device.getCurrentInfo().getFlags()))
                .append(" listed=").append(device.getCurrentState().isListed()?1:0).append(" media=").append(device.getMediumCount());
            for(int m=0;m<device.getMediumCount()&&m<4;m++){
                Medium medium=device.getMedium(m);
                if(medium.getCurrentInfo()==null)continue;
                out.append(" (type=").append(medium.getCurrentInfo().getMediaType()).append(" flags=").append(Integer.toHexString(medium.getCurrentInfo().getFlags()))
                    .append(" error=").append(medium.getCurrentState().getErrorType()).append(" playable=").append(medium.getCurrentState().isPlayable()?1:0).append(')');
            }
            out.append(']');
        }
        return out.toString();
    }
}
