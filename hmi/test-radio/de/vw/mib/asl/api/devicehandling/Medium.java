package de.vw.mib.asl.api.devicehandling;
public class Medium {
    private final Device parent; public final MediumState state=new MediumState();
    public Medium(Device d){parent=d;}
    public Device getParent(){return parent;}
    public MediumState getCurrentState(){return state;}
}
