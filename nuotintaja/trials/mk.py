import struct,sys
def vl(n):
    b=[n&127]; n>>=7
    while n: b.insert(0,(n&127)|128); n>>=7
    return bytes(b)
def track(ev):
    ev.sort(key=lambda e:e[0]); out=b''; t=0
    for tt,d in ev: out+=vl(tt-t)+d; t=tt
    out+=b'\x00\xff\x2f\x00'
    return b'MTrk'+struct.pack('>I',len(out))+out
tpq=480
t0=[(0,b'\xff\x51\x03'+(500000).to_bytes(3,'big'))]
def part(ch,prog,notes):
    ev=[(0,bytes([0xC0|ch,prog]))]
    for s,d,k,v in notes:
        ev.append((int(s*tpq),bytes([0x90|ch,k,v]))); ev.append((int((s+d)*tpq),bytes([0x80|ch,k,0])))
    return track(ev)
# flute melody, piano chords (staccato and held), 8 beats = 4 s, then silence
fl=[(0,.5,72,90),(1,.5,76,90),(2,.25,79,100),(2.5,1,84,100),(4,.5,77,80),(4.5,.5,74,80),(5,1.5,72,80)]
pn=[(0,.3,48,90),(0,.3,55,80),(0,.3,64,80),(1,.3,53,90),(1,.3,57,80),(1,.3,65,80),(2,1.5,43,95),(2,1.5,59,80),(2,1.5,62,80),(4,.3,48,90),(4.5,.3,52,80),(5,1.5,48,90),(5,1.5,55,80),(5,1.5,64,80)]
open(sys.argv[1],'wb').write(b'MThd'+struct.pack('>IHHH',6,1,3,tpq)+track(t0)+part(0,73,fl)+part(1,0,pn))
