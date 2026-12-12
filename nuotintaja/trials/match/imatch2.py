import numpy as np, sys, pickle, os
from multiprocessing import Pool
import inn, inn2, imatch
from inn import POOL,PRE,ORD,W,DT
def zpic(wav,a4=440.0):
    c=wav.replace('.wav','.z.npy')
    if os.path.exists(c): return np.load(c)
    x=inn.load(wav); x=np.repeat(x,2,1) if x.shape[1]==1 else x
    with Pool(16) as pool: Z=inn2.zbank(x,a4,pool).astype(np.complex64)
    np.save(c,Z); return Z
def context(Z,n0,gp,FPn):
    """The frozen predictors at frame n0, the recording's innovation over the footprint, and the ongoing sound's own."""
    Zw=Z[:,:,n0-W-4-ORD:n0-4].astype(np.complex128); y=Zw[:,:,ORD:]; X=[Zw[:,:,ORD-k:ORD-k+W] for k in range(1,ORD+1)]
    R=np.empty(Z.shape[:2]+(ORD,ORD),complex); r=np.empty(Z.shape[:2]+(ORD,),complex)
    for i in range(ORD):
        r[...,i]=(np.conj(X[i])*y).sum(-1)
        for k in range(ORD): R[...,i,k]=(np.conj(X[i])*X[k]).sum(-1)
    tr=np.real(np.einsum('cfii->cf',R))/ORD; R=R+(1e-4*tr+1e-4*gp[None]*W+1e-20)[...,None,None]*np.eye(ORD)
    a=np.linalg.solve(R,r[...,None])[...,0]
    c0=(np.abs(y-sum(a[...,k,None]*X[k] for k in range(ORD)))**2).mean(-1).sum(0)
    seg=Z[:,:,n0-ORD:n0+FPn].astype(np.complex128); e=seg[:,:,ORD:]-sum(a[...,k,None]*seg[:,:,ORD-1-k:ORD-1-k+FPn] for k in range(ORD))
    V=(np.abs(e)**2).sum(0).reshape(Z.shape[1],-1,POOL).mean(2)
    return a,V,c0
def tfilter(t,a,FPn,d=0):
    c=12+d; z=t['Z'][:,:,c:c+FPn].astype(np.complex128); zp=np.concatenate([t['Z'][:,:,c-ORD:c].astype(np.complex128),z],-1); aS=a[:,t['S']]
    e=z-sum(aS[...,k,None]*zp[:,:,ORD-1-k:ORD-1-k+FPn] for k in range(ORD))
    return (np.abs(e)**2).sum(0).reshape(len(t['S']),-1,POOL).mean(2)
def merged(I,need,gap=15):
    st,d=imatch.starts(I,need=need); out=[]
    for i in st:
        if out and i-out[-1]<gap:
            if d[i]>d[out[-1]]*2.0: out[-1]=i
        else: out.append(i)
    return out
def refine(PS,a0,t,byik,RL,span=4):
    """The key, from 400 ms of the semitone channels' power: the same instrument's neighbours compared."""
    if a0+RL>PS.shape[1] or a0<8: return t['key']
    V=PS[:,a0:a0+RL]; C=np.median(PS[:,a0-8:a0-1],1)[:,None]+1e-4*V.max(); lv=np.log(V+C); e0=((lv-np.log(2*C))**2).sum(); best=(-1e30,t['key'])
    for k in range(t['key']-span,t['key']+span+1):
        u=byik.get((t['inst'],k))
        if u is None: continue
        T=u['PL'][:,:RL]; ex=np.maximum(V-C,0); g0=(ex*T).sum()/((T**2).sum()+1e-30)
        for gg in (-1,-0.5,0,0.5,1):
            b=e0-((lv-np.log(2*C+g0*2**gg*T))**2).sum()
            if b>best[0]: best=(b,k)
    return best[1]
def run(Z,L,FP=20,NEW=25.0,OLD=10.0,MEM=4.0,SIG_DB=6.0,DOF=0.5,need=6.0,I=None,CMUL=1.5,TOP=30,REL=0.3,dbg=None,only=None,FLR=1e-4):
    SH=(-8,-4,0,4,8)
    FPn=FP*POOL; gp=(np.abs(Z)**2).mean((0,2)); SIG=SIG_DB*np.log(10)/10; G=np.arange(-3,3.01,0.5); found=[]
    dof=(DOF*np.clip(np.array([B for f,B in inn.chans(440.0)])*FP*DT,1,FP))[:,None]
    st=merged(I,need); byik={(t['inst'],t['key']):t for t in L}; PS=(np.abs(Z[:,:inn.NS])**2).sum(0); PS=PS[:,:PS.shape[1]//POOL*POOL].reshape(inn.NS,-1,POOL).mean(2); RL=100
    for t0 in st:
        a0=t0-PRE-1; n0=a0*POOL; first=None
        if only is not None and abs(t0*DT-only)>0.03: continue
        if n0<W+ORD+8 or n0+FPn>Z.shape[2]: continue
        a,V,c0=context(Z,n0,gp,FPn); fl=(FLR*V.max()+c0+1e-9*gp)[:,None]; C=np.maximum(CMUL*c0,1e-9*gp)[:,None]*np.ones(FP); lvA=np.log(V+fl)
        for it in range(8 if dbg is None else 1):
            ex=np.maximum(V-C,0); best=None; pre=[]
            for i,t in enumerate(L):
                S=t['S']; Tq=tfilter(t,a,FPn,0); g0=(ex[S]*Tq).sum()/((Tq**2).sum()+1e-30)
                if g0<=0: continue
                m=C[S]+g0*Tq; lv=lvA[S]; pre.append((float((dof[S]/FP*((lv-np.log(C[S]+fl[S]))**2-(lv-np.log(m+fl[S]))**2)).sum()),i))
            pre.sort(reverse=True)
            for s,i in pre[:int(TOP)]:
                t=L[i]; S=t['S']; Cs=C[S]; lv=lvA[S]; e0=(lv-np.log(Cs+fl[S]))**2
                for d in SH:
                    Tq=tfilter(t,a,FPn,d); g0=(ex[S]*Tq).sum()/((Tq**2).sum()+1e-30)
                    if g0<=0: continue
                    for gg in G:
                        m=Cs+g0*2**gg*Tq; bits=(dof[S]/FP*(e0-(lv-np.log(m+fl[S]))**2)).sum()/(2*SIG*SIG*np.log(2))
                        if best is None or bits>best[0]: best=(bits,i,g0*2**gg,Tq)
                        if dbg is not None: dbg[i]=max(dbg.get(i,-1e9),bits)
            if best is None: break
            bits,i,g,Tq=best; t=L[i]; tm=(a0+PRE)*DT
            if bits<(OLD if any(f['inst']==t['inst'] and tm-f['t']<MEM for f in found) else NEW): break
            if first is None: first=bits
            elif bits<REL*first: break
            C[t['S']]+=g*Tq; key=refine(PS,a0,t,byik,RL) if t['key']>=0 else -1
            found.append(dict(t=tm,inst=t['inst'],key=key,key0=t['key'],bits=bits,g=g))
    return found
if __name__=='__main__':
    wav,libf,FP=sys.argv[1],sys.argv[2],int(sys.argv[3]); kw={k:float(v) for k,v in (a.split('=') for a in sys.argv[4:])}
    Z=zpic(wav); I,P=imatch.picture(wav); L=pickle.load(open(libf,'rb')); f=run(Z,L,FP,I=I,**kw)
    pickle.dump(f,open(wav.replace('.wav','.found.pkl'),'wb')); print(len(f),'notes assumed',end='; ')
