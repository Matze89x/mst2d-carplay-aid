package de.vw.mib.asl.internal.media.clients.browser.cover;
import de.vw.mib.asl.internal.avdc.audio.browser.transformer.ExtendedListEntry;
import org.dsi.ifc.global.ResourceLocator;
public class CoverBrowserListHandler {
    private static boolean mCoverFlowEnabled;
    private static final ExtendedListEntry TEMP_COVER=new ExtendedListEntry();
    private static ResourceLocator mActiveTrackCover;
    public static void open(boolean on){mCoverFlowEnabled=on;}
    public static void active(ResourceLocator r){mActiveTrackCover=r;}
    public static ExtendedListEntry entry(){return TEMP_COVER;}
}
