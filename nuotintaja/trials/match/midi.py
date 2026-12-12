import struct
tpq=480
def vl(n):
    b=[n&127]; n>>=7
    while n: b.insert(0,(n&127)|128); n>>=7
    return bytes(b)
def track(ev):
    ev=sorted(ev,key=lambda e:(e[0],0 if (e[1][0]&0xF0)==0x80 else 1)); out=b''; t=0
    for tt,d in ev: out+=vl(tt-t)+d; t=tt
    return b'MTrk'+struct.pack('>I',len(out)+4)+out+b'\x00\xff\x2f\x00'
def smf(name,tracks,bpm=120):
    T0=track([(0,b'\xff\x51\x03'+int(60e6/bpm).to_bytes(3,'big'))])
    open(name,'wb').write(b'MThd'+struct.pack('>IHHH',6,1,len(tracks)+1,tpq)+T0+b''.join(tracks))
def part(ch,prog,notes):
    """notes: (start s, length s, key, velocity) at 120 bpm"""
    ev=[] if prog is None else [(0,bytes([0xC0|ch,prog]))]
    for s,d,k,v in notes: ev+=[(int(s*2*tpq),bytes([0x90|ch,k,v])),(int((s+d)*2*tpq),bytes([0x80|ch,k,0]))]
    return track(ev)
