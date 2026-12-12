import numpy as np, sys, pickle
z=np.load('spf.npz'); P=z['P'].sum(0).astype(np.float64); keys=z['keys']; dt=float(z['step'])
# 6 ms smoothing
k=3; P=np.apply_along_axis(lambda r: np.convolve(r,np.ones(k)/k,'same'),1,P)
L=10*np.log10(P+1e-12); top=L.max(); nK,nT=L.shape
NAMES='C C# D D# E F F# G G# A A# B'.split(); nm=lambda k:'%s%d'%(NAMES[k%12],k//12-1)
RISE=float(sys.argv[1]) if len(sys.argv)>1 else 10; HOLD=6.0; FLOOR=-42.0
pre=int(0.10/dt); gap=int(0.008/dt); post=int(0.06/dt); ev=[]
for i in range(nK):
    l=L[i]; t=pre+gap
    while t<nT-post:
        base=np.median(l[t-pre-gap:t-gap])
        if l[t]-base>RISE:
            seg=l[t:t+post]; pk=seg.max()
            if pk-top>FLOOR and seg.mean()-base>HOLD:
                j=t+int(np.argmax(seg)); fall=pk-l[min(j+int(0.15/dt),nT-1)]
                ev.append([t*dt,int(keys[i]),pk-top,fall,pk-base,i,j]); t+=int(0.09/dt); continue
        t+=1
# a note must be a peak across the neighbouring channels at its own peak time
ev=[e for e in ev if all(L[e[5],e[6]]>=L[min(max(e[5]+d,0),nK-1),e[6]] for d in (-2,-1,1,2))]
ev.sort(); groups=[]
for e in ev:
    if groups and e[0]-groups[-1][0][0]<0.05: groups[-1].append(e)
    else: groups.append([e])
out=[]
for g in groups:
    ks={e[1]:e for e in g}
    keep=[e for k,e in ks.items() if not any((k-d) in ks and ks[k-d][2]>e[2]-3 for d in (12,19,24,28,31))]
    out.append((g[0][0],sorted(keep,key=lambda e:-e[1])))
pickle.dump(out,open('events2.pkl','wb'))
print(len(ev),'starts,',len(out),'events')
