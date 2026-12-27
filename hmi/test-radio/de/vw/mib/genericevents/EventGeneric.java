package de.vw.mib.genericevents;
public class EventGeneric {
    private final int kind;private final long value;
    public EventGeneric(int kind,long value){this.kind=kind;this.value=value;}
    private String text;
    public void setString(int i,String s){text=s;}
    public String getString(int i)throws GenericEventException{return text;}
    public int getReceiverEventId(){return kind;}
    public int getInt(int i)throws GenericEventException{if(kind!=1073741826&&kind!=1400026&&kind!=1073741841)throw new RuntimeException("no int");return (int)value;}
    public long getLong(int i)throws GenericEventException{if(kind!=1073744428)throw new RuntimeException("no long");return value;}
}
