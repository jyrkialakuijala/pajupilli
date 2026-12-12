"""At each start found, rendered notes are fitted greedily; a note is assumed when the bits it saves (the
Itakura-Saito likelihood of the footprint with and without it) exceed its cost; an instrument found in the
last seconds costs less."""
import numpy as np, sys, pickle
from multiprocessing import Pool
import lib
import os
L=pickle.load(open(os.environ.get('NLIB','lib.pkl'),'rb'))
for t in L:
    rows=t['T'].sum(1); t['S']=np.flatnonzero(rows>2e-3*rows.max()); t['Ts']=t['T'][t['S']].astype(np.float64); t['n2']=float((t['Ts']**2).sum())
NEW,OLD,MEM=float(sys.argv[3]) if len(sys.argv)>3 else 40.0, float(sys.argv[4]) if len(sys.argv)>4 else 15.0, 4.0
def starts(P,ne):
    Lg=np.log(P+1e-4*np.median(P,1,keepdims=True)+1e-12); d=np.zeros(P.shape[1]); d[3:]=(ne[:,None]*np.maximum(Lg[:,3:]-Lg[:,:-3]-0.7,0)).sum(0)
    th=np.median(d)+float(os.environ.get('NTH','2.0'))*(np.percentile(d,90)-np.median(d)); pk=[i for i in range(3,len(d)-3) if d[i]>th and d[i]==d[i-3:i+4].max()]
    return pk
def run(P,a4):
    ne=lib.neff(a4); floor=np.percentile(P,10,axis=1)+1e-6*P.max(); fl=floor[:,None]; SIG=6.0*np.log(10)/10; G=np.arange(-3,3.01,0.5); FP=int(sys.argv[5]) if len(sys.argv)>5 else 42; DOF=3.0; found=[]; R=np.zeros_like(P,dtype=np.float64)     # what found notes already explain
    for t0 in starts(P,ne):
        a=t0-lib.PRE-1
        if a<6 or a+lib.TL>P.shape[1]: continue
        V=P[:,a:a+lib.TL].astype(np.float64)
        C=np.maximum(np.maximum(P[:,a-5:a-1].mean(1),floor)[:,None]*np.ones(lib.TL), R[:,a:a+lib.TL]+floor[:,None])
        for it in range(8):
            ex=np.maximum(V-C,0)
            sc=[(float((ex[t['S'],:FP]*t['Ts'][:,:FP]).sum())/np.sqrt((t['Ts'][:,:FP]**2).sum()+1e-30),i) for i,t in enumerate(L)]; sc.sort(reverse=True); best=None
            for s,i in sc[:40]:
                t=L[i]; S=t['S']; g0=(ex[S,:FP]*t['Ts'][:,:FP]).sum()/((t['Ts'][:,:FP]**2).sum()+1e-30)
                if g0<=0: continue
                Vs,Cs,w=V[S,:FP],C[S,:FP],DOF/FP; lv=np.log(Vs+fl[S]); e0=(lv-np.log(Cs+fl[S]))**2; Tq=t['Ts'][:,:FP]
                for gg in G:
                    g=g0*2**gg; m=Cs+g*Tq; bits=(w*(e0-(lv-np.log(m+fl[S]))**2)).sum()/(2*SIG*SIG*np.log(2))
                    if best is None or bits>best[0]: best=(bits,i,g)
            if best is None: break
            bits,i,g=best; t=L[i]; tm=(a+lib.PRE)*lib.DT
            cost=OLD if any(f['inst']==t['inst'] and tm-f['t']<MEM for f in found) else NEW
            if bits<cost: break
            C=C+g*t['T']; R[:,a:a+lib.TL]+=g*t['T']
            found.append(dict(t=tm,inst=t['inst'],key=t['key'],bits=bits,g=g))
    return found
if __name__=='__main__':
    x=lib.load(sys.argv[1]); a4=float(sys.argv[2])
    with Pool(16) as pool: P=lib.bank(x,a4,pool)
    f=run(P,a4); pickle.dump(f,open(sys.argv[1].replace('.wav','.found.pkl'),'wb')); print(len(f),'notes assumed')
