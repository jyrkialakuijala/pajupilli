"""Joint fit at each start, confidence queue over the piece.
At a start all candidate notes are fitted together (non-negative least squares on the innovation picture, errors
relative to the level); a note's worth is the bits lost when it alone is taken out of that fit. The queue then
assumes the surest note anywhere in the piece first; an assumed instrument is cheaper near it in time, both ways."""
import numpy as np, sys, pickle
from scipy.optimize import nnls
import inn, imatch, imatch2, confq
from inn import POOL,PRE,DT
from confq import tfilter,refine2,SH,PADN
from imatch2 import context,merged
def evaluate(s,L,FP,dof,SIG,TOP):
    a,V,C,fl,lvA=s['a'],s['V'],s['C'],s['fl'],s['lvA']; FPn=FP*POOL; ex=np.maximum(V-C,0); pre=[]; k2=2*SIG*SIG*np.log(2)
    for i,t in enumerate(L):
        S=t['S']; Tq=tfilter(t,a,FPn,0); g0=(ex[S]*Tq).sum()/((Tq**2).sum()+1e-30)
        if g0<=0: continue
        lv=lvA[S]; pre.append((float((dof[S]/FP*((lv-np.log(C[S]+fl[S]))**2-(lv-np.log(C[S]+g0*Tq+fl[S]))**2)).sum()),i))
    pre.sort(reverse=True); keep=[i for b,i in pre[:TOP]]; seen={L[i]['inst'] for i in keep}
    for b,i in pre[TOP:]:
        if L[i]['inst'] not in seen: seen.add(L[i]['inst']); keep.append(i)
    cols=[]
    for i in keep:                                                       # each candidate at its best place in the footprint
        t=L[i]; S=t['S']; Cs=C[S]; lv=lvA[S]; e0=(lv-np.log(Cs+fl[S]))**2; best=None
        for d in SH:
            Tq=tfilter(t,a,FPn,d); g0=(ex[S]*Tq).sum()/((Tq**2).sum()+1e-30)
            if g0<=0: continue
            b=float((dof[S]/FP*(e0-(lv-np.log(Cs+g0*Tq+fl[S]))**2)).sum())
            if best is None or b>best[0]: best=(b,d,Tq)
        if best is not None and best[0]>0:
            F=np.zeros(V.shape); F[S]=best[2]; cols.append((i,best[1],F))
    s['notes']=[]
    if not cols: return
    w=np.sqrt(dof/FP)/(V+C+fl); A=np.stack([(F*w).ravel() for i,d,F in cols],1); sc=np.linalg.norm(A,axis=0)+1e-30
    g,_=nnls(A/sc,((V-C)*w).ravel(),maxiter=20*len(cols)); g=g/sc
    act=[k for k in range(len(cols)) if g[k]>0]; M=C+sum(g[k]*cols[k][2] for k in act); eM=(lvA-np.log(M+fl))**2
    # the same pitch split between instruments, or between neighbouring keys of one: the strongest carries the group
    groups=[]
    for k in sorted(act,key=lambda k:-g[k]*cols[k][2].sum()):
        t=L[cols[k][0]]
        for G in groups:
            u=L[cols[G[0]][0]]
            if t['key']>=0 and u['key']>=0 and abs(t['key']-u['key'])<=(2 if t['inst']==u['inst'] else 0): G.append(k); break
        else: groups.append([k])
    for G in groups:
        part=sum(g[k]*cols[k][2] for k in G); bits=float((dof/FP*((lvA-np.log(np.maximum(M-part,C)+fl))**2-eM)).sum()/k2)
        k=G[0]; s['notes'].append(dict(bits=bits,i=cols[k][0],d=cols[k][1],alts=[cols[j][0] for j in G[1:]],part=part))
HARM=np.round(12*np.log2(np.arange(1,9))).astype(int)
def unidentified(s,M,FP,dof,SIG,UNK,maxn=3):
    """What no assumed note explains at this start, kept as notes without a name: a pitch in numbers (the key as
    a fraction, Hz) where the semitone channels show a harmonic row, the spectrum over all 134 channels and the
    envelope over the footprint, for a later match."""
    V,fl,lvA=s['V'],s['fl'],s['lvA']; k2=2*SIG*SIG*np.log(2); out=[]; R=np.maximum(V-M,0); first=True
    for n in range(maxn):
        r=R[:inn.NS].sum(1)
        if r.sum()<=0: break
        q=np.sqrt(r); sc=np.array([sum(q[k+h]/(j+1)**0.5 for j,h in enumerate(HARM) if k+h<inn.NS) for k in range(inn.NS)]); k=int(np.argmax(sc))
        mask=np.zeros(inn.NCH,bool)
        for h in HARM:
            for o in (-1,0,1):
                if 0<=k+h+o<inn.NS: mask[k+h+o]=True
        if first: mask[inn.NS:]=True                                   # the clicks' channels go with the first
        U=np.where(mask[:,None],R,0); u=U.sum(1); e=U.sum(0)/max(U.sum(),1e-30); U1=np.outer(u,e)
        bits=float((dof/FP*((lvA-np.log(M+fl))**2-(lvA-np.log(M+U1+fl))**2)).sum()/k2)
        if bits<=UNK: break
        lo,hi=max(k-1,0),min(k+1,inn.NS-1); y=np.log(r[[lo,k,hi]]+1e-30); den=y[0]-2*y[1]+y[2]; frac=float(np.clip(0.5*(y[0]-y[2])/den,-0.5,0.5)) if den<0 else 0.0
        comb=float(sum(r[k+h] for h in HARM if k+h<inn.NS)/r.sum()); tone=float(u[:inn.NS].sum()/max(u.sum(),1e-30))
        t=s['t']+(int(np.argmax(e>=0.5*e.max()))-PRE-1)*DT
        out.append(dict(t=t,inst='unidentified',key=int(inn.KEYS[k]),pitch=float(inn.KEYS[k])+frac,hz=float(s['a4']*2**((inn.KEYS[k]+frac-69)/12)),comb=comb,tone=tone,spectrum=u.astype(np.float32),envelope=e.astype(np.float32),bits=bits,conf=bits-UNK))
        M=M+U1; R=np.maximum(R-U,0); first=False
    return out
def likeness(u,L,a4key=None):
    """The later match, first form: the library notes whose spectrum over the channels is most like an unnamed note's."""
    x=np.sqrt(u); x=x/(np.linalg.norm(x)+1e-30); r=[]
    for t in L:
        y=np.zeros(inn.NCH); y[t['S']]=np.sqrt((np.abs(t['Z'][:,:,12:152])**2).sum((0,2))); r.append((float(x@y/(np.linalg.norm(y)+1e-30)),t['inst'],t['key']))
    return sorted(r,reverse=True)[:3]
_G=None
def _ev(s):
    evaluate(s,*_G); return s
def run(Z,I,L,FP=35,NEW=40.0,OLD=15.0,MEM=4.0,SIG_DB=6.0,DOF=3.0,need=1.0,CMUL=1.5,TOP=60,FLR=1e-4,UNK=40.0,a4=440.0,NPROC=1,log=None):
    for t in L:
        if 'Zp' not in t: t['Zp']=np.concatenate([np.zeros(t['Z'].shape[:2]+(PADN,),np.complex64),t['Z']],-1)
    FPn=FP*POOL; gp=(np.abs(Z)**2).mean((0,2)); SIG=SIG_DB*np.log(10)/10; byik={(t['inst'],t['key']):t for t in L}; dof=DOF*np.ones((inn.NCH,1))
    PS=(np.abs(Z[:,:inn.NS])**2).sum(0); PS=PS[:,:PS.shape[1]//POOL*POOL].reshape(inn.NS,-1,POOL).mean(2); cand=[]; sts=[]
    global _G
    for t0 in merged(I,need):
        a0=t0-PRE-1; n0=a0*POOL
        if n0<inn.W+inn.ORD+8 or n0+FPn>Z.shape[2]: continue
        a,V,c0=context(Z,n0,gp,FPn); fl=(FLR*V.max()+c0+1e-9*gp)[:,None]
        sts.append(dict(a0=a0,a4=a4,acc=[],t=(a0+PRE)*DT,a=a,V=V,fl=fl,C=np.maximum(CMUL*c0,1e-9*gp)[:,None]*np.ones(FP),lvA=np.log(V+fl)))
    _G=(L,FP,dof,SIG,TOP)
    if NPROC>1:
        import multiprocessing as mp
        with mp.get_context('fork').Pool(int(NPROC)) as p: sts=p.map(_ev,sts,chunksize=1)
    else: sts=[_ev(s) for s in sts]
    for s in sts: cand+=[(s,n) for n in s['notes']]
    if log: print('# %d starts, %d candidate notes'%(len(sts),len(cand)),file=log)
    found=[]; times={}
    def cost(inst,t): return OLD if any(abs(t-u)<MEM for u in times.get(inst,())) else NEW
    while cand:
        k=max(range(len(cand)),key=lambda k:cand[k][1]['bits']-cost(L[cand[k][1]['i']]['inst'],cand[k][0]['t'])); s,n=cand.pop(k); t=L[n['i']]; c=n['bits']-cost(t['inst'],s['t'])
        if c<=0: break
        tn=s['t']-n['d']/1000; inst,key=t['inst'],-1
        if t['key']>=0:
            opts=[t]+[L[j] for j in n['alts'] if L[j]['inst']!=t['inst'] and cost(L[j]['inst'],s['t'])<=cost(inst,s['t'])]
            r=[refine2(PS,s['a0']-int(round(n['d']/4)),u,byik,100) for u in opts]; q=int(np.argmax([x[0] for x in r])); inst,key=opts[q]['inst'],r[q][1]
        s['acc'].append(n['part'])
        found.append(dict(t=tn,inst=inst,key=key,bits=n['bits'],conf=c,order=len(found))); times.setdefault(inst,[]).append(tn)
        if log: print('%3d  %6.2f s  %-13s %4d  %6.0f bits, %6.0f over its cost'%(len(found),tn,inst,key,n['bits'],c),file=log)
    for s in sts:
        for u in unidentified(s,s['C']+sum(s['acc']) if s['acc'] else s['C'],FP,dof,SIG,UNK):
            u['like']=likeness(u['spectrum'],L); found.append(u)
            if log: print('  -  %6.2f s  unidentified  %6.2f (%7.1f Hz)  %6.0f bits; harmonic row %.2f, tone share %.2f; most like %s'%(u['t'],u['pitch'],u['hz'],u['bits'],u['comb'],u['tone'],', '.join('%s %d (%.2f)'%(i,k,c) for c,i,k in u['like'])),file=log)
    return found
if __name__=='__main__':
    wav,libf=sys.argv[1],sys.argv[2]; kw={k:float(v) for k,v in (a.split('=') for a in sys.argv[3:])}; kw={k:(int(v) if k in('FP','TOP') else v) for k,v in kw.items()}
    import os; A4=float(os.environ.get('A4','440')); Z=imatch2.zpic(wav,A4); I,P=imatch.picture(wav,A4); L=pickle.load(open(libf,'rb')); f=run(Z,I,L,a4=A4,log=open(wav.replace('.wav','.queue.txt'),'w'),**kw)
    pickle.dump(f,open(wav.replace('.wav','.found.pkl'),'wb')); print(sum(e['inst']!='unidentified' for e in f),'notes named,',sum(e['inst']=='unidentified' for e in f),'unidentified',end='; ')
