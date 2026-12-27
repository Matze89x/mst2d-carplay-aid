package de.vw.mib.asl.internal.avdc.audio.browser.transformer;
import org.dsi.ifc.global.ResourceLocator;
public class ExtendedListEntry {
    public boolean isActive; private ResourceLocator visible;
    public ResourceLocator getVisibleCover(){return visible;}
    public void setVisibleCover(ResourceLocator r){visible=r;}
}
