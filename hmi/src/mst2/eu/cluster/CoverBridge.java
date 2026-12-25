package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;
import de.vw.mib.asl.internal.kombipictureserver.common.api.media.asl.MediaCoverArtService;
import de.vw.mib.asl.internal.kombipictureserver.usecaces.CoverArt;

import org.dsi.ifc.global.ResourceLocator;

import java.lang.reflect.Field;
import java.lang.reflect.Method;

/* The picture of the CarPlay track for the stock cover use case (beta.31, an experiment; see TrackText).
 *
 * The radio has a ready use case that answers the cluster's question for a cover (de.vw.mib.asl.internal.kombipictureserver.usecaces.CoverArt, category
 * 1480001 of the target 1480000). It asks a small service for the picture of the current media track. Here that service object is wrapped inside the one
 * use case object: while TrackText says a CarPlay picture is to be shown, the wrapper answers with the picture file the radio's own CarPlay program stored
 * (/tmp/CarPlay_AlbumArt_<n>.jpeg); at all other times it passes the stock answer through. No stock class is replaced, nothing is written.
 * ASL thread only. Every error counts in TrackText's error budget (5 errors switch title and cover off). Unchecked in a car. */
final class CoverBridge {
    static final int TARGET=1480000,CATEGORY=1480001;
    private static String pushed;
    private static boolean told;
    private CoverBridge(){}

    private static final class Service implements MediaCoverArtService {
        final MediaCoverArtService stock;
        Service(MediaCoverArtService stock){this.stock=stock;}
        public ResourceLocator getCoverArt(){
            String path=null;
            try{path=TrackText.projectedCover();}catch(Throwable ignored){}
            return path!=null?new ResourceLocator(path):stock.getCoverArt();
        }
        public boolean isCoverValid(){
            String path=null;
            try{path=TrackText.projectedCover();}catch(Throwable ignored){}
            return path!=null||stock.isCoverValid();
        }
    }

    /** The stock use case object, or null while that part of the radio is not there. */
    private static CoverArt useCase()throws Exception{
        Object target=ASLFrameworkFactory.getASLFrameworkAPI().getServices().getGenericEvents().getEventDispatcher().getTarget(TARGET);
        if(target==null)return null;
        Method find=target.getClass().getMethod("findCategory",new Class[]{Integer.TYPE});
        Object category=find.invoke(target,new Object[]{new Integer(CATEGORY)});
        return category instanceof CoverArt?(CoverArt)category:null;
    }

    /** path: the picture file to show, or null (the stock answer counts again). Called at every refresh of TrackText; acts only on a change. */
    static void update(String path)throws Exception{
        if(path==null?pushed==null:path.equals(pushed))return;
        CoverArt cover=useCase();
        if(cover==null)return;                                           // tried again at the next refresh
        Field field=CoverArt.class.getDeclaredField("_mediaCoverArtService");
        field.setAccessible(true);
        Object now=field.get(cover);
        if(!(now instanceof Service)){
            if(path==null){pushed=null;return;}                          // never wrapped and nothing to show: the use case stays untouched
            // the stock getter fetches the service and registers the use case as its listener; only then the wrapper goes into the field
            Method getter=CoverArt.class.getDeclaredMethod("getMediaCoverArtService",new Class[0]);
            getter.setAccessible(true);
            Object stock=getter.invoke(cover,new Object[0]);
            if(!(stock instanceof MediaCoverArtService))return;
            field.set(cover,new Service((MediaCoverArtService)stock));
            if(!(field.get(cover) instanceof Service))throw new Exception("the cover wrapper did not stay");
            if(!told){told=true;Stage.event("cover: wrapper in place");}
        }
        pushed=path;
        Method update=CoverArt.class.getDeclaredMethod("_updateCoverArt",new Class[]{Boolean.TYPE});
        update.setAccessible(true);
        update.invoke(cover,new Object[]{Boolean.TRUE});
    }
}
