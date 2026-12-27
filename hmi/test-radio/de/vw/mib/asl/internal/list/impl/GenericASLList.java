package de.vw.mib.asl.internal.list.impl;
public final class GenericASLList { public int updates; public int getSize(){return 3;} public Object getRowItemCacheOnly(int i){return i==1?null:"row";} public void updateListItem(int i,Object o){updates++;} }
