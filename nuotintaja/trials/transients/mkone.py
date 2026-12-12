import struct,sys
def vl(n):
    b=[n&127]; n>>=7
    while n: b.insert(0,(n&127)|128); n>>=7
    return bytes(b)
def track(ev):
    ev.sort(key=lambda e:e[0]); out=b''; t=0
    for tt,d in ev: out+=vl(tt-t)+d; t=tt
    return b'MTrk'+struct.pack('>I',len(out)+4)+out+b'\x00\xff\x2f\x00'
name,prog,keys=sys.argv[1],int(sys.argv[2]),[int(k) for k in sys.argv[3].split(',')]
ch=9 if prog<0 else 0; tpq=480
ev=[] if prog<0 else [(0,bytes([0xC0,prog]))]
for i,k in enumerate(keys):
    ev.append((i*6*tpq,bytes([0x90|ch,k,90]))); ev.append((i*6*tpq+int(float(sys.argv[4])*2*tpq),bytes([0x80|ch,k,0])))
open(name+'.mid','wb').write(b'MThd'+struct.pack('>IHHH',6,1,2,tpq)+track([(0,b'\xff\x51\x03'+(500000).to_bytes(3,'big'))])+track(ev))
