import struct,sys
def vl(n):
    b=[n&127]; n>>=7
    while n: b.insert(0,(n&127)|128); n>>=7
    return bytes(b)
def track(ev):
    ev.sort(key=lambda e:e[0]); out=b''; t=0
    for tt,d in ev: out+=vl(tt-t)+d; t=tt
    return b'MTrk'+struct.pack('>I',len(out)+4)+out+b'\x00\xff\x2f\x00'
name,bass,cello=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); tpq=480; tr=[track([(0,b'\xff\x51\x03'+(500000).to_bytes(3,'big'))])]
keys=[33,36,40]
for ch,prog,on,up in ((0,43,bass,0),(1,42,cello,12)):
    if not on: continue
    ev=[(0,bytes([0xC0|ch,prog]))]
    for i,k in enumerate(keys):
        ev.append((i*10*tpq,bytes([0x90|ch,k+up,85]))); ev.append((i*10*tpq+6*tpq,bytes([0x80|ch,k+up,0])))
    tr.append(track(ev))
open(name+'.mid','wb').write(b'MThd'+struct.pack('>IHHH',6,1,len(tr),tpq)+b''.join(tr))
