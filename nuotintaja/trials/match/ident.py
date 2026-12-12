"""Naming test: every instrument's notes (velocity 100, not the library's 80), each alone in the hall, named
against the whole library. Per note: the instrument named first, the right one's place among the instruments."""
import numpy as np, sys, pickle, multiprocessing as mp, collections
import inn, inn2, confq
from inn import FS,POOL,PRE,DT
L=None
def one(line):
    f,name,ks=line.split(); x=inn.load(f+'.wav'); x=np.repeat(x,2,1) if x.shape[1]==1 else x; m=x.mean(1); out=[]
    Z=inn2.zbank(x,440.0); gp=(np.abs(Z)**2).mean((0,2)); FP=35; FPn=FP*POOL; byik=BY
    PS=(np.abs(Z[:,:inn.NS])**2).sum(0); PS=PS[:,:PS.shape[1]//POOL*POOL].reshape(inn.NS,-1,POOL).mean(2); dof=3.0*np.ones((inn.NCH,1))
    for i,k in enumerate(ks.split(',')):
        a=int(max(i*3.0-0.15,0)*FS); seg=m[a:a+int(1.2*FS)]
        if len(seg)<FS//2 or np.abs(seg).max()<=0: continue
        e=np.sqrt(np.convolve(seg**2,np.ones(96)/96,'same')); on=a+int(np.argmax(e>=0.05*e.max())); a0=on//48//POOL-PRE-1; n0=a0*POOL
        if n0<inn.W+inn.ORD+8 or n0+FPn>Z.shape[2]: continue
        av,V,c0=confq.context(Z,n0,gp,FPn); fl=(1e-4*V.max()+c0+1e-9*gp)[:,None]
        s=dict(a=av,V=V,fl=fl,C=np.maximum(1.5*c0,1e-9*gp)[:,None]*np.ones(FP),lvA=np.log(V+fl)); confq.evaluate(s,L,FP,dof,0.6*np.log(10),60)
        r=sorted(((b,n,L[j]['key'],d) for n,(b,j,g,T,d) in s['best'].items()),reverse=True)
        if not r: out.append((name if name!='drums' else k,-1 if name=='drums' else int(k),None,None,99,0,0)); continue
        inst=name if name!='drums' else k; key=-1 if name=='drums' else int(k); b0,n0_,k0,d0=r[0]
        if k0>=0: k0=confq.refine2(PS,a0-int(round(d0/4)),BY[(n0_,k0)],BY,100)[1]
        place=next((q for q,(b,n,kk,d) in enumerate(r) if n==inst),99); own=next((b for b,n,kk,d in r if n==inst),0.0)
        out.append((inst,key,n0_,k0,place,b0,own))
    return out
if __name__=='__main__':
    L=pickle.load(open(sys.argv[1],'rb'))
    for t in L: t['Zp']=np.concatenate([np.zeros(t['Z'].shape[:2]+(confq.PADN,),np.complex64),t['Z']],-1)
    BY={(t['inst'],t['key']):t for t in L}; lines=[l for l in open(sys.argv[2]) if l.strip()]
    with mp.get_context('fork').Pool(28) as p: res=[r for rr in p.imap_unordered(one,lines,chunksize=1) for r in rr]
    pickle.dump(res,open(sys.argv[3],'wb')); print(len(res),'notes;',sum(r[0]==r[2] for r in res),'named right')
