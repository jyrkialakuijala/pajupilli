import numpy as np
from scipy.io import wavfile
from scipy.signal import stft
ins=[l.split() for l in open('list.txt')]
e=40*2**(np.arange(0,4*102+1)/48.0)       # quarter-semitone bands 40 Hz .. 14 kHz
P={}; feat={}
for n,p,ks in ins:
    fs,x=wavfile.read(n+'.wav'); x=x.astype(np.float64); x=x.mean(1) if x.ndim>1 else x
    f,t,X=stft(x,fs,nperseg=4096,noverlap=4096-480); M=np.abs(X)
    B=np.array([M[(f>=e[i])&(f<e[i+1])].sum(0) if ((f>=e[i])&(f<e[i+1])).any() else np.zeros(M.shape[1]) for i in range(len(e)-1)])
    en=(M**2).sum(0)
    for i,k in enumerate(ks.split(',')):
        a=int(i*3.0*100); seg=en[a:a+250]
        if seg.max()<=0: continue
        on=a+int(np.argmax(seg>0.02*seg.max()))
        pt=B[:,on:on+120]                          # 1.2 s from the start
        P[(n,int(k))]=pt
        e2=en[on:on+120]; hi=(M[f>5000,on:on+120]**2).sum()/(M[:,on:on+120]**2).sum()
        feat.setdefault(n,[]).append((10*np.log10(e2[60:100].mean()/e2[5:45].mean()+1e-12),10*np.log10(hi+1e-12)))
def cos(a,b):
    m=min(a.shape[1],b.shape[1]); a=a[:,:m].ravel(); b=b[:,:m].ravel(); return a@b/np.sqrt((a@a)*(b@b)+1e-30)
def spec(a,b):
    a=a.mean(1); b=b.mean(1); return a@b/np.sqrt((a@a)*(b@b)+1e-30)
rows=[]
for n,p,ks in ins:
    best=[];bs=[]
    for k in [int(k) for k in ks.split(',')]:
        if (n,k) not in P: continue
        others=[(cos(P[(n,k)],P[o]),spec(P[(n,k)],P[o]),o[0]) for o in P if o[0].split('-')[0]!=n.split('-')[0] and (o[1]==k or n in ('cymbal','triangle'))]
        if others:
            c=max(others); best.append(c); bs.append(max(o[1] for o in others))
    if best:
        w=max(best); d,h=np.mean(feat[n],0)
        rows.append((np.mean([b[0] for b in best]),n,w[2],np.mean(bs),d,h,len(best)))
print('%-13s %9s %-12s %9s %10s %9s'%('instrument','likeness','nearest','spectrum','0.6-1.0 s','>5 kHz'))
for r in sorted(rows): print('%-13s %9.2f %-12s %9.2f %7.1f dB %6.1f dB  (%d keys)'%(r[1],r[0],r[2],r[3],r[4],r[5],r[6]))

SUS={'oboe','clarinet','bassoon','violin','viola','cello','strings','horn','trumpet','trombone','flute','tuba','contrabass'}
print()
for n in ('xylophone','marimba','vibraphone','celesta','glockenspiel','piano','harp','tubularbells'):
    a=[];b=[]
    for (m,k),p in P.items():
        if m!=n: continue
        o=[(cos(p,P[q]),q[0]) for q in P if q[1]==k and q[0].split('-')[0] in SUS]
        u=[(cos(p,P[q]),q[0]) for q in P if q[1]==k and q[0].split('-')[0] not in SUS and q[0]!=n]
        if o: a.append(max(o))
        if u: b.append(max(u))
    print('%-13s nearest sustained %.2f (%s)   nearest struck or plucked %.2f (%s)'%(n,np.mean([x[0] for x in a]),max(a)[1],np.mean([x[0] for x in b]),max(b)[1]))
