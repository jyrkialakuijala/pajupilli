"""A confidence queue: every start keeps its best note per instrument; the surest note anywhere in the piece is
assumed first, its start is fitted again with that note explained, and its instrument becomes cheaper for the
starts near it in time, before and after. It ends when no note saves more bits than it costs."""
import numpy as np, sys, pickle, heapq
import inn, imatch, imatch2
from inn import POOL,PRE,DT
from imatch2 import context,refine,merged
from inn import ORD
def tfilter(t,a,FPn,d=0):
    """The note through the start's frozen predictors, begun d ms early (negative: late) in the footprint."""
    c=PADN+12+d; z=t['Zp'][:,:,c:c+FPn]; zp=t['Zp'][:,:,c-ORD:c+FPn]; aS=a[:,t['S']]
    e=z-sum(aS[...,k,None]*zp[:,:,ORD-1-k:ORD-1-k+FPn] for k in range(ORD))
    return (np.abs(e)**2).sum(0).reshape(len(t['S']),-1,POOL).mean(2)
SH=(8,4,0,-4,-8,-16,-24,-32,-40,-50,-60,-70,-80); PADN=100; G=np.arange(-3,3.01,0.5)
def refine2(PS,a0,t,byik,RL,span=4):
    if a0+RL>PS.shape[1] or a0<8: return (-1e30,t['key'])
    V=PS[:,a0:a0+RL]; C=np.median(PS[:,a0-8:a0-1],1)[:,None]+1e-4*V.max(); lv=np.log(V+C); e0=((lv-np.log(2*C))**2).sum(); best=(-1e30,t['key']); ex=np.maximum(V-C,0)
    for k in range(t['key']-span,t['key']+span+1):
        u=byik.get((t['inst'],k))
        if u is None: continue
        T=u['PL'][:,:RL]; g0=(ex*T).sum()/((T**2).sum()+1e-30)
        for gg in (-1,-0.5,0,0.5,1):
            b=e0-((lv-np.log(2*C+g0*2**gg*T))**2).sum()
            if b>best[0]: best=(b,k)
    return best
def evaluate(s,L,FP,dof,SIG,TOP):
    """The best note of each instrument at this start, given what is explained there already."""
    a,V,C,fl,lvA=s['a'],s['V'],s['C'],s['fl'],s['lvA']; FPn=FP*POOL; ex=np.maximum(V-C,0); pre=[]
    for i,t in enumerate(L):
        S=t['S']; Tq=tfilter(t,a,FPn,0); g0=(ex[S]*Tq).sum()/((Tq**2).sum()+1e-30)
        if g0<=0: continue
        lv=lvA[S]; pre.append((float((dof[S]/FP*((lv-np.log(C[S]+fl[S]))**2-(lv-np.log(C[S]+g0*Tq+fl[S]))**2)).sum()),i))
    pre.sort(reverse=True); keep=[i for b,i in pre[:TOP]]; seen={L[i]['inst'] for i in keep}
    for b,i in pre[TOP:]:
        if L[i]['inst'] not in seen: seen.add(L[i]['inst']); keep.append(i)
    best={}
    for i in keep:
        t=L[i]; S=t['S']; Cs=C[S]; lv=lvA[S]; e0=(lv-np.log(Cs+fl[S]))**2
        for d in SH:
            Tq=tfilter(t,a,FPn,d); g0=(ex[S]*Tq).sum()/((Tq**2).sum()+1e-30)
            if g0<=0: continue
            for gg in G:
                bits=float((dof[S]/FP*(e0-(lv-np.log(Cs+g0*2**gg*Tq+fl[S]))**2)).sum()/(2*SIG*SIG*np.log(2)))
                if t['inst'] not in best or bits>best[t['inst']][0]: best[t['inst']]=(bits,i,g0*2**gg,Tq,d)
    s['best']=best
def run(Z,I,L,FP=35,NEW=25.0,OLD=10.0,MEM=4.0,SIG_DB=6.0,DOF=3.0,BW=0,need=1.0,CMUL=1.5,TOP=30,FLR=1e-4,MAXN=6,REL=0.15,TIE=0.7,log=None):
    for t in L:
        if 'Zp' not in t: t['Zp']=np.concatenate([np.zeros(t['Z'].shape[:2]+(PADN,),np.complex128),t['Z'].astype(np.complex128)],-1)
    FPn=FP*POOL; gp=(np.abs(Z)**2).mean((0,2)); SIG=SIG_DB*np.log(10)/10; byik={(t['inst'],t['key']):t for t in L}
    B=np.array([b for f,b in inn.chans(440.0)]); dof=(DOF*(np.clip(B*FP*DT,1,FP) if BW else np.ones(len(B))))[:,None]
    PS=(np.abs(Z[:,:inn.NS])**2).sum(0); PS=PS[:,:PS.shape[1]//POOL*POOL].reshape(inn.NS,-1,POOL).mean(2); st=[]
    for t0 in merged(I,need):
        a0=t0-PRE-1; n0=a0*POOL
        if n0<inn.W+inn.ORD+8 or n0+FPn>Z.shape[2]: continue
        a,V,c0=context(Z,n0,gp,FPn); fl=(FLR*V.max()+c0+1e-9*gp)[:,None]
        s=dict(a0=a0,t=(a0+PRE)*DT,a=a,V=V,fl=fl,C=np.maximum(CMUL*c0,1e-9*gp)[:,None]*np.ones(FP),lvA=np.log(V+fl),n=0); evaluate(s,L,FP,dof,SIG,TOP); st.append(s)
    found=[]; times={}
    def cost(inst,t): return OLD if any(abs(t-u)<MEM for u in times.get(inst,())) else NEW
    while True:
        top=None
        for s in st:
            if s['n']>=MAXN: continue
            for inst,(bits,i,g,Tq,d) in s['best'].items():
                c=bits-cost(inst,s['t'])
                if s['n'] and bits<REL*s['first']: continue
                if any(n==inst and abs(k-L[i]['key'])<=2 for n,k in s.get('got',())): continue
                if top is None or c>top[0]: top=(c,s,inst)
        if top is None or top[0]<=0: break
        c,s,inst=top; bits,i,g,Tq,d=s['best'][inst]; t=L[i]; tn=s['t']-d/1000; s['C'][t['S']]+=g*Tq; s['n']+=1; s.setdefault('first',bits); s.setdefault('got',[]).append((inst,t['key']))
        key=-1
        if t['key']>=0:
            # the instrument and the key, from 400 ms: those whose short fit nearly tied on the same pitch are compared
            cand=[t]+[L[j] for n2,(b2,j,g2,T2,d2) in s['best'].items() if n2!=inst and b2>=TIE*bits and abs(L[j]['key']-t['key'])<=1 and L[j]['key']>=0 and cost(n2,s['t'])<=cost(inst,s['t'])]
            r=[refine2(PS,s['a0']-int(round(d/4)),u,byik,100) for u in cand]; r[0]=(r[0][0]*1.0+abs(r[0][0])*0.02,r[0][1]); k=int(np.argmax([q[0] for q in r])); inst=cand[k]['inst']; key=r[k][1]
        found.append(dict(t=tn,inst=inst,key=key,key0=t['key'],bits=bits,conf=c,order=len(found))); times.setdefault(inst,[]).append(tn)
        if log: print('%3d  %6.2f s  %-13s %4d  %6.0f bits, %6.0f over its cost'%(len(found),tn,inst,key,bits,c),file=log)
        evaluate(s,L,FP,dof,SIG,TOP)
    return found
if __name__=='__main__':
    wav,libf=sys.argv[1],sys.argv[2]; kw={k:float(v) for k,v in (a.split('=') for a in sys.argv[3:])}; kw={k:(int(v) if k in('FP','TOP','MAXN','BW') else v) for k,v in kw.items()}
    Z=imatch2.zpic(wav); I,P=imatch.picture(wav); L=pickle.load(open(libf,'rb')); f=run(Z,I,L,log=open(wav.replace('.wav','.queue.txt'),'w'),**kw)
    pickle.dump(f,open(wav.replace('.wav','.found.pkl'),'wb')); print(len(f),'notes assumed',end='; ')
