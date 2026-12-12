import pickle,struct,sys,numpy as np
o=pickle.load(open('cel.pkl','rb')); T0=9.0; HOLD=float(sys.argv[1]); notes=[]; last={}
for t,ks in o:
    for e in ks:
        k=e[1]
        if k in last and t-last[k]<0.15: continue
        last[k]=t; notes.append([t-T0+0.5,k,int(np.clip(100+2.5*(e[2]+5),40,110))])
def vl(n):
    b=[n&127]; n>>=7
    while n: b.insert(0,(n&127)|128); n>>=7
    return bytes(b)
def track(ev):
    ev.sort(key=lambda e:(e[0],e[1][0]&0xF0)); out=b''; t=0
    for tt,d in ev: out+=vl(tt-t)+d; t=tt
    return b'MTrk'+struct.pack('>I',len(out)+4)+out+b'\x00\xff\x2f\x00'
tpq=480; ev=[(0,bytes([0xC0,8]))]
for i,(t,k,v) in enumerate(notes):
    nxt=min([n[0] for n in notes[i+1:] if n[1]==k]+[99]); end=min(t+HOLD,nxt-0.01)
    ev+=[(int(t*2*tpq),bytes([0x90,k,v])),(int(end*2*tpq),bytes([0x80,k,0]))]
open(sys.argv[2],'wb').write(b'MThd'+struct.pack('>IHHH',6,1,2,tpq)+track([(0,b'\xff\x51\x03'+(500000).to_bytes(3,'big'))])+track(ev))
