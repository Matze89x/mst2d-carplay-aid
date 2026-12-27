package de.vw.mib.asl.internal.impl.system.content;
import de.vw.mib.asl.internal.system.processor.stage.StageContentProcessor;
public class StageContentRequestProcessorImpl implements de.vw.mib.asl.api.system.content.StageContentRequestProcessor {
    private Object menuManager=new Object(); private StageContentProcessor stageContentProcessor;
    public void set(StageContentProcessor p){stageContentProcessor=p;}
    public void process(de.vw.mib.asl.api.system.content.AbstractStageContentRequest r){}
}
