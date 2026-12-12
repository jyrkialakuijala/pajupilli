import struct
def vl(n):
    b=[n&127]; n>>=7
    while n: b.insert(0,(n&127)|128); n>>=7
    return bytes(b)
def track(ev):
    ev.sort(key=lambda e:e[0]); out=b''; t=0
    for tt,d in ev: out+=vl(tt-t)+d; t=tt
    return b'MTrk'+struct.pack('>I',len(out)+4)+out+b'\x00\xff\x2f\x00'
tpq=480; T0=track([(0,b'\xff\x51\x03'+(500000).to_bytes(3,'big'))])
def smf(name,tracks): open(name,'wb').write(b'MThd'+struct.pack('>IHHH',6,1,len(tracks)+1,tpq)+T0+b''.join(tracks))
def notes(ch,prog,ks,dur=0.15,gap=3.0,vel=90):
    ev=[] if prog is None else [(0,bytes([0xC0|ch,prog]))]
    for i,k in enumerate(ks):
        a=int(i*gap*2*tpq); ev+=[(a,bytes([0x90|ch,k,vel])),(a+int(dur*2*tpq),bytes([0x80|ch,k,0]))]
    return track(ev)
K={}
def put(r,a,b):
    for p in r: K[p]=(a,b)
put(range(0,8),48,67); K[8]=(72,79); K[9]=(79,84); K[10]=(72,79); K[11]=(60,67); K[12]=(55,67); K[13]=(72,79); K[14]=(60,67); K[15]=(60,67)
put(range(16,24),48,67); put(range(24,32),48,64); put(range(32,40),36,43)
K[40]=(67,76); K[41]=(55,67); K[42]=(43,55); K[43]=(33,40); K[44]=(55,67); K[45]=(48,62); K[46]=(48,67); K[47]=(43,48)
put(range(48,55),55,67); K[55]=(48,60); K[56]=(62,72); K[57]=(46,55); K[58]=(34,41); K[59]=(62,72); K[60]=(48,58); put(range(61,64),55,65)
K[64]=(65,72); K[65]=(58,67); K[66]=(50,60); K[67]=(41,50); K[68]=(65,74); K[69]=(57,65); K[70]=(43,53); K[71]=(55,67)
K[72]=(79,86); K[73]=(67,76); K[74]=(72,79); K[75]=(67,74); K[76]=(60,67); K[77]=(62,69); K[78]=(79,84); K[79]=(72,79)
put(range(80,88),60,72); put(range(88,104),55,67); put(range(104,107),55,62); K[107]=(55,67); K[108]=(60,72); K[109]=(58,65); K[110]=(67,74); K[111]=(65,72)
K[112]=(79,84); K[113]=(60,67); K[114]=(60,67); K[115]=(60,67); K[116]=(48,55); K[117]=(48,55); K[118]=(48,55); put(range(119,128),60,67)
L=[]
for p in range(128):
    smf('p%03d.mid'%p,[notes(0,p,K[p])]); L.append('p%03d %d %d'%(p,K[p][0],K[p][1]))
dk=list(range(27,88))
for i in range(0,len(dk),8):
    ks=dk[i:i+8]; smf('d%02d.mid'%(i//8),[notes(9,None,ks)]); L.append('d%02d '%(i//8)+' '.join(map(str,ks)))
open('files.txt','w').write('\n'.join(L)+'\n')
# the mud: a held tutti chord, 9 s
bg=[(1,48,[48,55,64,72]),(2,60,[52,55]),(3,73,[79]),(4,68,[76]),(5,71,[60]),(6,70,[36]),(7,43,[36]),(8,42,[48]),(10,41,[60]),(11,40,[67,76])]
smf('bg.mid',[track([(0,bytes([0xC0|c,p]))]+[e for k in ks for e in ((0,bytes([0x90|c,k,80])),(18*tpq,bytes([0x80|c,k,0])))]) for c,p,ks in bg])
