package de.vw.mib.asl.internal.system.processor.stage;
public class StageContentProcessor extends de.vw.mib.asl.api.system.contentprocessor.AbstractContentProcessor {
    private String lastUserMode="HMI_MEDIA";
    public String getLastUserMode(){return lastUserMode;}
    public void requestContent(String content){lastUserMode=content;updateContent(content);}
}
