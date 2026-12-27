package generated.de.vw.mib.asl.internal;

import de.vw.mib.asl.internal.list.impl.GenericASLList;

/* Stand-in: one list. */
public final class ListManager {
    public static final GenericASLList list=new GenericASLList(),covers=new GenericASLList();
    public static int asked;
    public static GenericASLList getGenericASLList(int id){if(id==2350)return covers;asked=id;return list;}
}
