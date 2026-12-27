package mst2.eu.cluster;
final class KombiStreamRecovery { static void writeAtomic(String f,String t){if(f.endsWith("playkey"))RadioCheck.calls+="key:"+t.substring(0,10)+" ";else if(f.endsWith("keys.log"))RadioCheck.keys=t;else RadioCheck.written=t;} }
