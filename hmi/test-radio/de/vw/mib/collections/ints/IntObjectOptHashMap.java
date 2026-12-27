package de.vw.mib.collections.ints;
public class IntObjectOptHashMap {
    private final java.util.Hashtable t=new java.util.Hashtable();
    public Object get(int k){return t.get(new Integer(k));}
    public Object put(int k,Object v){return v==null?t.remove(new Integer(k)):t.put(new Integer(k),v);}
}
