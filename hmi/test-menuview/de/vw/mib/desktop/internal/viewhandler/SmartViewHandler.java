package de.vw.mib.desktop.internal.viewhandler;
import de.vw.mib.viewmanager.internal.ViewHandler;
/** Stand-in of the radio class: a view with its short name. */
public class SmartViewHandler{
    private final String name; private final ViewHandler inner;
    public SmartViewHandler(String n,ViewHandler h){name=n;inner=h;}
    public String getShortViewHandlerName(){return name;}
    public ViewHandler getViewHandler(){return inner;}
}
