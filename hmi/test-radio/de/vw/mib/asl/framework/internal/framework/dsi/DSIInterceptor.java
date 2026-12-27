package de.vw.mib.asl.framework.internal.framework.dsi;
public abstract class DSIInterceptor implements de.vw.mib.asl.framework.api.dsiproxy.DSIProxyInterceptor {
    private static java.util.Vector names=new java.util.Vector();
    protected static int getDSIListenerMethodId(Class type,String name,Class[] params){
        try{type.getMethod(name,params);}catch(Exception e){return -1;}
        if(!names.contains(name))names.addElement(name);
        return names.indexOf(name);
    }
    
    public boolean before(String s,int i,int m,Object[] a){return true;}
    public void after(String s,int i,int m,Object[] a){}
}
