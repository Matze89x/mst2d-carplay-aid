package mst2.eu.cluster;

import java.io.FileInputStream;

/**
 * Reads the RAM file the native video part writes about the display offer (read only here, no firmware classes: unit tested on the host).
 *
 * /dev/shmem/mst2-eu-instructions holds "native\n" when the URL offered to the phone is the map form and "carplay\n" otherwise (see
 * ClusterRules.instructionsCarplay for what the bundle does with it). The file is tiny, so at most MAX_BYTES are read; the state reader looks at it
 * every POLL_MS. Nothing here throws: a file that is missing or cannot be read gives null, which means "publish as before".
 */
final class InstructionsFile {
    static final String FILE="/dev/shmem/mst2-eu-instructions";
    static final int MAX_BYTES=16;
    static final long POLL_MS=2000;

    private InstructionsFile(){}

    /** The first MAX_BYTES bytes of the file as text ("" for an empty file); null when the file is missing or cannot be read. */
    static String read(String path){
        try{
            byte[] bytes=new byte[MAX_BYTES];
            FileInputStream input=new FileInputStream(path);
            int used=0;
            try{while(used<bytes.length){int n=input.read(bytes,used,bytes.length-used);if(n<0)break;used+=n;}}finally{input.close();}
            return new String(bytes,0,used,"US-ASCII");
        }catch(Throwable ignored){return null;}
    }

    /** true when it is time to look at the file again (the very first call, every POLL_MS, and when the clock went back). */
    static boolean due(long last,long now){return last==0||now<last||now-last>=POLL_MS;}
}
