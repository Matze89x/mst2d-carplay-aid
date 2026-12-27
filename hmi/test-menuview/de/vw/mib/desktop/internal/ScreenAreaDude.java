package de.vw.mib.desktop.internal;
import de.vw.mib.desktop.internal.viewhandler.SmartViewHandler;
/** Stand-in of the radio class: one layer; the name is "" from the start and again after a view has left (switchViews of the radio). */
public class ScreenAreaDude{
    private SmartViewHandler current; private String name="";
    public void enterView(SmartViewHandler v){current=v;name=v==null?"":v.getShortViewHandlerName();}
    public SmartViewHandler getCurrentViewHandler(){return current;}
    public String getCurrentViewName(){return name;}
}
