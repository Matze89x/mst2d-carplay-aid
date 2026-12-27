package de.vw.mib.asl.internal.list.impl;

/* Stand-in for the list of the radio: keeps the array it is given. */
public final class GenericASLList {
    public Object[] rows=new Object[0];
    public int updates;
    public int size,single;public Object last;
    public int getSize(){return size;}
    public void setSize(int n){size=n;}
    public void updateListItem(int i,Object o){if(i>=size)throw new RuntimeException("no row "+i);single++;last=o;}
    public Object[] getDSIObjects(){return rows;}
    public void updateList(Object[] next){rows=next;updates++;}
}
