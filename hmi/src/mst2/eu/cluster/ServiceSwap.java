package mst2.eu.cluster;

import de.vw.mib.bap.mqbab2.common.api.APIFactory;

import java.lang.reflect.Field;

/* Replaces one service in the static slot of the BAP APIFactory by a wrapper and puts the stock service back later.
 * The slot is found by TYPE (the one static field of APIFactory whose type is the service interface), not by name, so a renamed field of
 * another build does not matter; no or several matching fields: nothing is touched. The BAP functions ask APIFactory for the service on
 * every read (checked in the Function base class), so a wrapper in the slot is seen by all of them.
 * All methods are called on the ASL thread only. */
final class ServiceSwap {
    private final Class type;
    private Field slot;

    ServiceSwap(Class type){this.type=type;}

    private Field slot()throws Exception{
        if(slot!=null)return slot;
        Field found=null;
        Field[] fields=APIFactory.class.getDeclaredFields();
        for(int i=0;i<fields.length;i++){
            if(fields[i].getType()==type){
                if(found!=null)throw new Exception("more than one service slot of type "+type.getName());
                found=fields[i];
            }
        }
        if(found==null)throw new Exception("no service slot of type "+type.getName());
        found.setAccessible(true);
        slot=found;
        return slot;
    }

    /** The service object the slot holds now (null when it is still empty). */
    Object current()throws Exception{return slot().get(null);}

    /** true: the slot holds the wrapper now. Nothing is changed when another party has replaced the stock service in the meantime. */
    boolean install(Object stock,Object wrapper)throws Exception{
        Field field=slot();
        Object now=field.get(null);
        if(now==wrapper)return true;
        if(now!=stock)return false;
        field.set(null,wrapper);
        return field.get(null)==wrapper;
    }

    /** true: the slot holds the stock service again (or never held our wrapper). */
    boolean remove(Object stock,Object wrapper)throws Exception{
        Field field=slot();
        Object now=field.get(null);
        if(now!=wrapper)return now==stock;
        field.set(null,stock);
        return field.get(null)==stock;
    }
}
