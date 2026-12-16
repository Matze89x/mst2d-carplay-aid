package mst2.eu.cluster;

import de.vw.mib.asl.framework.api.framework.ASLFrameworkFactory;

/* Runs small jobs on the ASL thread, where the stock services may be touched. An error counts and never leaves this class. */
final class Asl {
    private Asl(){}

    /** true: the job was queued. */
    static boolean enqueue(Runnable job){
        try{
            ASLFrameworkFactory.getASLFrameworkAPI().getServices().getASLThreadSwitch().enqueue(job);
            return true;
        }catch(Throwable error){
            Stage.inc(Stage.GATES_ERRORS);
            if(Stage.get(Stage.GATES_ERRORS)==1)System.out.println("[mst2-eu-rgi] ASL unavailable for a cluster job: "+error);
            return false;
        }
    }
}
