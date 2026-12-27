package org.dsi.ifc.media;
public class MediaInfo {
    private final long device,media;private final int type,flags;private final String id,name,mount;private final MediaCapabilities caps;
    public MediaInfo(long d,long m,int t,String u,String n,String p,int f,MediaCapabilities c){device=d;media=m;type=t;id=u;name=n;mount=p;flags=f;caps=c;}
    public long getDeviceID(){return device;} public long getMediaID(){return media;} public int getMediaType(){return type;} public int getFlags(){return flags;}
    public String getUniqueMediaID(){return id;} public String getName(){return name;} public String getMountPoint(){return mount;} public MediaCapabilities getMediaCaps(){return caps;}
}
