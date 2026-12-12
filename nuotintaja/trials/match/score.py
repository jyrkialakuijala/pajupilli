import pickle, sys, numpy as np, collections
DRN={49:'crash',57:'crash2',81:'triangle',80:'triangle-mute',38:'snare',35:'bassdrum',76:'woodblock-hi',77:'woodblock-lo',85:'castanets',75:'claves',54:'tambourine'}
ob=pickle.load(open('piece/truth.pkl','rb')); truth=[]
for n,(ch,prog,notes) in ob.items():
    for s,d,k,v in notes: truth.append((s,DRN[k] if n=='drums' else n,-1 if n=='drums' else k))
f=pickle.load(open(sys.argv[1],'rb')); tol=0.08
lags={}
for ins in {i for s,i,k in truth}:
    best=None
    for lg in np.arange(-0.06,0.20,0.01):
        h=sum(any(e['inst']==i and e['key']==k and abs(e['t']-lg-s)<0.05 for e in f) for s,i,k in truth if i==ins)
        if best is None or h>best[0]: best=(h,lg)
    lags[ins]=best[1]
used=set(); lag=0; per=collections.defaultdict(lambda:[0,0,0,0])
for s,i,k in truth:
    lag=lags[i]; per[i][0]+=1; m=[j for j,e in enumerate(f) if j not in used and e['inst']==i and e['key']==k and abs(e['t']-lag-s)<tol]
    if m: used.add(m[0]); per[i][1]+=1
    elif any(abs(e['t']-lag-s)<tol and e['key']==k and k>=0 for e in f): per[i][3]+=1      # the note, another instrument
for j,e in enumerate(f):
    if j not in used: per[e['inst']][2]+=1
print('%-14s %6s %6s %12s %6s'%('instrument','notes','found','as another','false'))
T=[0,0,0,0]
for i,v in sorted(per.items()):
    print('%-14s %6d %6d %12d %6d'%(i,*v[:2],v[3],v[2])); T=[a+b for a,b in zip(T,[v[0],v[1],v[3],v[2]])]
print('%-14s %6d %6d %12d %6d'%('all',*T))
