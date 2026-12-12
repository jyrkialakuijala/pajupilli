"""ev.py with render settings per candidate: (notes, kw for lev.render_score, env)."""
import numpy as np,pickle,multiprocessing as mp,lev,stems,os,ev
def job(a):
    name,s,nt,kw=a; import toxml2; kw=dict(kw); toxml2.SLUR=kw.pop('slur','')
    mv=kw.pop('maxv',None)
    if mv: toxml2.write.__defaults__=(48,mv,1.0)
    return name,s,lev.render_score(nt,'EX_%s_%d_%d'%(name,ev.SEED0,s),**kw)[0]
def score(C,procs=12):
    J=[(name,s,t,kw) for name,(nt,kw) in C.items() for s,t in enumerate(ev.takes(nt))]; R={}
    with mp.get_context('fork').Pool(procs) as p:
        for name,s,z in p.imap_unordered(job,J): R.setdefault(name,{})[s]=z
    return {n:(np.mean(list(v.values())),np.std(list(v.values()))/np.sqrt(len(v)),v) for n,v in R.items()}
