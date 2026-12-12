"""harm2's fit kept (the key-by-frame energies), the notes made from it in several ways; each way rendered (strings by
register, the church, the chain) and judged by Zimtohrli."""
import numpy as np, pickle, os, sys, collections, multiprocessing as mp
import harm2, inn, imatch2, lev, basics2
def fitstage(wav,libf,a4,fixed,FR=50,KMAX=6):
    harm2.FR=FR; harm2.KMAX=KMAX; L=pickle.load(open(libf,'rb'))
    harm2.ATOM=harm2.atoms(L); Z=imatch2.zpic(wav,a4); P=(np.abs(Z[:,:inn.NS])**2).sum(0); T=P.shape[1]//FR; P=P[:,:T*FR].reshape(inn.NS,T,FR).mean(2); harm2.Y=np.sqrt(P)
    tot=P.sum(0); frames=[t for t in range(T) if tot[t]>1e-3*np.percentile(tot,95)]
    e,G,cols,D,eq=harm2.fit_eq(list(fixed),frames,3); keys=sorted({k for i,k in cols}); S=np.zeros((len(keys),T))
    for c,(i,k) in enumerate(cols):
        en=(G[c]*np.linalg.norm(D[:,c]))**2
        for j,t in enumerate(frames): S[keys.index(k),t]+=en[j]
    return dict(S=S,keys=keys,T=T,FR=FR)
def notes(F,ON=0.06,OFF=0.03,MINLEN=3,RISE=None,ABS=None):
    S,keys,T,FR=F['S'],F['keys'],F['T'],F['FR']; tot=S.sum(0); rel=S/(tot+1e-30); out=[]; ref=np.percentile(tot,95)
    def close(j,k,on,t):
        if t-on>=MINLEN: out.append(dict(t=on*FR/1000,dur=(t-on)*FR/1000,key=k,inst='violin',level=float(S[j,on:t].mean())))
    for j,k in enumerate(keys):
        on=None; lo=None
        for t in range(T+1):
            a=rel[j,t] if t<T else 0
            if ABS is not None and t<T and S[j,t]<ABS*ref: a=0
            if on is None and a>ON: on=t; lo=S[j,t]
            elif on is not None and a<OFF: close(j,k,on,t); on=None
            elif on is not None and RISE is not None:
                if S[j,t]<lo: lo=S[j,t]
                elif S[j,t]>lo*10**(RISE/10) and t-on>=MINLEN: close(j,k,on,t); on=t; lo=S[j,t]
    return out
def judge(nt,name,room='church',sh=8):
    mid=np.median([lev.calrow(n['inst'],n['key'])[3] for n in nt])-np.median([10*np.log10(n['level']+1e-30) for n in nt])
    return lev.assign(basics2.strings(nt),mid+sh),name,dict(room=room)
if __name__=='__main__':
    c='sym/k550.fit_strings.pkl'
    if not os.path.exists(c): pickle.dump(fitstage('sym/k550.wav','zall.pkl',455.0,('violin','viola','cello','contrabass')),open(c,'wb'))
    F=pickle.load(open(c,'rb')); V=dict(base={},on04=dict(ON=0.04,OFF=0.02),on10=dict(ON=0.10,OFF=0.05),on15=dict(ON=0.15,OFF=0.08),min2=dict(MINLEN=2),min5=dict(MINLEN=5),
        rise3=dict(RISE=3),rise6=dict(RISE=6),abs=dict(ABS=0.003),on10rise3=dict(ON=0.10,OFF=0.05,RISE=3))
    jobs=[]
    for nm,kw in V.items():
        nt=notes(F,**kw); print(nm,len(nt),'notes',flush=True); jobs.append(judge(nt,'n_'+nm))
    o=pickle.load(open('sym/k550.harm2.pkl','rb')); jobs.append(judge(o,'n_orchestrafit_notes'))
    with mp.Pool(12) as p:
        for r in p.imap_unordered(lev.job,jobs): print('%-22s Zimtohrli %.5f'%r[:2],flush=True)
