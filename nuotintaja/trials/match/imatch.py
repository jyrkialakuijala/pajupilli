"""Rendered notes matched to the innovation picture; a note is assumed when the bits it saves exceed its cost."""
import numpy as np, sys, pickle, os
from multiprocessing import Pool
import inn
def prep(L,FP):
    for t in L:
        rows=t['T'][:,:FP].sum(1); t['S']=np.flatnonzero(rows>3e-3*rows.max()); t['Ts']=t['T'][t['S'],:FP].astype(np.float64); t['n2']=float((t['Ts']**2).sum())+1e-30
    return L
def starts(I,th=1.5,need=6.0):
    med=np.empty_like(I,dtype=np.float64)
    for t in range(I.shape[1]): med[:,t]=np.median(I[:,max(t-30,0):max(t-3,1)],1)
    Lr=np.log((I+1e-30)/(med+1e-7*I.max())); d=np.maximum(Lr-th,0).sum(0)
    return [i for i in range(35,len(d)-3) if d[i]>need and d[i]==d[i-3:i+4].max()],d
def run(I,L,FP=20,NEW=25.0,OLD=10.0,MEM=4.0,SIG_DB=6.0,DOF=3.0,need=6.0):
    floor=1e-7*I.max()+np.percentile(I,5,axis=1); fl=floor[:,None]; SIG=SIG_DB*np.log(10)/10; G=np.arange(-3,3.01,0.5); found=[]; R=np.zeros_like(I,dtype=np.float64)
    st,_=starts(I,need=need)
    for t0 in st:
        a=t0-inn.PRE-1
        if a<8 or a+FP>I.shape[1]: continue
        V=I[:,a:a+FP].astype(np.float64); C=np.maximum(np.maximum(np.median(I[:,a-8:a-1],1),floor)[:,None]*np.ones(FP),R[:,a:a+FP]+fl)
        lvAll=np.log(V+fl)
        for it in range(8):
            ex=np.maximum(V-C,0); sc=sorted(((float((ex[t['S']]*t['Ts']).sum())/np.sqrt(t['n2']),i) for i,t in enumerate(L)),reverse=True); best=None
            for s,i in sc[:50]:
                t=L[i]; S=t['S']; g0=(ex[S]*t['Ts']).sum()/t['n2']
                if g0<=0: continue
                Cs=C[S]; lv=lvAll[S]; e0=(lv-np.log(Cs+fl[S]))**2
                for gg in G:
                    m=Cs+g0*2**gg*t['Ts']; bits=(DOF/FP*(e0-(lv-np.log(m+fl[S]))**2)).sum()/(2*SIG*SIG*np.log(2))
                    if best is None or bits>best[0]: best=(bits,i,g0*2**gg)
            if best is None: break
            bits,i,g=best; t=L[i]; tm=(a+inn.PRE)*inn.DT
            if bits<(OLD if any(f['inst']==t['inst'] and tm-f['t']<MEM for f in found) else NEW): break
            C=C+g*t['T'][:,:FP]; R[:,a:a+FP]+=g*t['T'][:,:FP]; found.append(dict(t=tm,inst=t['inst'],key=t['key'],bits=bits,g=g))
    return found
def picture(wav,a4=440.0):
    c=wav.replace('.wav','.inn.npz')
    if os.path.exists(c): z=np.load(c); return z['I'],z['P']
    x=inn.load(wav)
    x=np.repeat(x,2,1) if x.shape[1]==1 else x
    with Pool(16) as pool: I,P=inn.pictures(x,a4,pool)
    np.savez(c,I=I,P=P); return I,P
if __name__=='__main__':
    wav,libf,FP=sys.argv[1],sys.argv[2],int(sys.argv[3]); kw={k:float(v) for k,v in (a.split('=') for a in sys.argv[4:])}
    I,P=picture(wav); L=prep(pickle.load(open(libf,'rb')),FP); f=run(I,L,FP,**kw)
    pickle.dump(f,open(wav.replace('.wav','.found.pkl'),'wb')); print(len(f),'notes assumed',end='; ')
