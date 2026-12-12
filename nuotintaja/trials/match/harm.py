"""The held harmony, first form: the semitone bank's level in 50 ms frames fitted (non-negative least squares) with
the library's sustained spectra of the orchestra's instruments, every key a column; a key's strength over time is
made into notes with a start and a length (hysteresis, a least length), each given to the family that carried it."""
import numpy as np, sys, pickle, os
from scipy.optimize import nnls
import inn, imatch2
ORCH=dict(strings=['violin','viola','cello','contrabass','strings1'],wood=['flute','oboe','clarinet','bassoon'],brass=['horn','trumpet'],timp=['timpani'])
FR=50
def dictionary(L):
    cols=[]; meta=[]
    for fam,ins in ORCH.items():
        for t in L:
            if t['inst'] in ins and t['key']>=0:
                sp=t['PL'][:,25:].sum(1) if fam!='timp' else t['PL'].sum(1)          # after the start: the held sound
                cols.append(np.sqrt(sp/sp.sum())); meta.append((fam,t['inst'],t['key']))
    return np.stack(cols,1),meta
def run(wav,L,a4,ON=0.06,OFF=0.03,MINLEN=3,log=None):
    Z=imatch2.zpic(wav,a4); P=(np.abs(Z[:,:inn.NS])**2).sum(0); T=P.shape[1]//FR; P=P[:,:T*FR].reshape(inn.NS,T,FR).mean(2)
    D,meta=dictionary(L); keys=sorted({k for f,i,k in meta}); kidx={k:j for j,k in enumerate(keys)}; fams=list(ORCH)
    A=np.zeros((len(fams),len(keys),T)); INS={}
    for t in range(T):
        y=np.sqrt(P[:,t]); g,_=nnls(D,y,maxiter=2000)
        for j in np.flatnonzero(g>0):
            f,i,k=meta[j]; A[fams.index(f),kidx[k],t]+=g[j]**2; INS.setdefault((k,t),{}); INS[(k,t)][i]=INS[(k,t)].get(i,0)+g[j]**2
    S=A.sum(0); tot=S.sum(0)+1e-30; rel=S/tot; loud=tot/np.percentile(tot,95); notes=[]
    for j,k in enumerate(keys):
        on=None
        for t in range(T+1):
            a=rel[j,t] if t<T and loud[t]>1e-3 else 0
            if on is None and a>ON: on=t
            elif on is not None and a<OFF:
                if t-on>=MINLEN:
                    w={}
                    for u in range(on,t):
                        for i,v in INS.get((k,u),{}).items(): w[i]=w.get(i,0)+v
                    inst=max(w,key=w.get); tw=sum(w.values()); fam={f:sum(v for i,v in w.items() if i in ORCH[f])/tw for f in ORCH}
                    notes.append(dict(t=on*FR/1000,dur=(t-on)*FR/1000,key=k,inst=inst,share=w[inst]/tw,fam=fam,level=float(S[j,on:t].mean())))
                on=None
    return notes
if __name__=='__main__':
    wav,libf=sys.argv[1],sys.argv[2]; a4=float(os.environ.get('A4','440')); L=pickle.load(open(libf,'rb')); L=[t for t in L if any(t['inst'] in v for v in ORCH.values())]
    n=run(wav,L,a4); pickle.dump(n,open(wav.replace('.wav','.harm.pkl'),'wb'))
    import collections; print(len(n),'notes;',collections.Counter(x['inst'] for x in n).most_common())
    for x in sorted(n,key=lambda x:x['t'])[:60]: print('%6.2f s %5.2f s  key %3d  %s'%(x['t'],x['dur'],x['key'],x['inst']))
