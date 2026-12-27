#!/usr/bin/env python3
"""Number a module of the radio is registered under, read from the radio's start list (hmi/HMI/res/configurationmanager.res).
usage: target-id.py <configurationmanager.res> <class name without package>
The file is a row of objects; object 3 = class names of the modules, object 4 = the start list. In the start list a module is the pair
(index of the name, number). The pair must be the only one with that index and a number of a module (7 digits or 4 digits)."""
import struct,sys
def load(b):
    o=0
    def num():
        nonlocal o; v=struct.unpack_from('<i',b,o)[0]; o+=4; return v
    def text():
        nonlocal o; n=num(); s=b[o:o+2*n].decode('utf-16le'); o+=2*n; return s
    out=[]
    for _ in range(num()):
        t=num()
        if t==0: out.append(text())
        elif t==9: out.append(num())
        elif t==1: out.append([text() if num()==0 else num() and None for _ in range(num())])
        else:
            f,z={2:('b',1),3:('H',2),4:('h',2),5:('i',4),6:('q',8),7:('f',4),8:('d',8)}[t]; n=num()
            out.append(list(struct.unpack_from('<%d%s'%(n,f),b,o))); o+=z*n
    assert o==len(b); return out
r=load(open(sys.argv[1],'rb').read()); names,row=r[3],r[4]
i=[k for k,n in enumerate(names) if n and n.endswith('.'+sys.argv[2])]; assert len(i)==1,i
hit=[row[k+1] for k in range(len(row)-1) if row[k]==i[0] and row[k+1]>=1000000]; assert len(hit)==1,hit
print(hit[0])
