package de.vw.mib.asl.api.system.contentprocessor;
import de.vw.mib.app.desktop.ContentManager;
public abstract class AbstractContentProcessor {
    private final String screenArea="Stage"; private ContentManager contentManager;
    public void installContentManager(ContentManager m){contentManager=m;}
    public ContentManager manager(){return contentManager;}
    public final void updateContent(String content){contentManager.updateContent(screenArea,content);}
    public abstract void requestContent(String content);
}
