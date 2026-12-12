"""Zimtohrli of a score as the mean over K performances: every render of pajupilli's bowed sections is one chaotic
take (a velocity 1 off gives a new take), so each candidate is played K times with velocities jittered by +-1 on
seeds 0..K-1, the same seeds for every candidate (paired)."""
import numpy as np,pickle,multiprocessing as mp,lev,stems,sys
import os
K=int(os.environ.get('K','6')); SEED0=int(os.environ.get('SEED0','1000'))
def takes(notes,K=K):
    out=[]
    for s in range(K):
        r=np.random.default_rng(SEED0+s); L=[dict(n) for n in notes]
        for n in L: n['vel']=float(np.clip(n['vel']+r.uniform(-1,1),1,127))
        out.append(L)
    return out
def job(a):
    name,s,nt=a; return name,s,lev.render_score(nt,'EV_%s_%d_%d'%(name,SEED0,s),room='church',env=stems.LIT)[0]
def score(C,procs=12):
    J=[(name,s,t) for name,nt in C.items() for s,t in enumerate(takes(nt))]; R={}
    with mp.get_context('fork').Pool(procs) as p:
        for name,s,z in p.imap_unordered(job,J): R.setdefault(name,{})[s]=z
    return {n:(np.mean(list(v.values())),np.std(list(v.values()))/np.sqrt(len(v)),v) for n,v in R.items()}
def show(S,base=None):
    for n,(m,e,v) in sorted(S.items(),key=lambda x:x[1][0]):
        d=''
        if base and base in S: dd=np.array([v[s]-S[base][2][s] for s in v]); d='  vs %s %+.5f +- %.5f'%(base,dd.mean(),dd.std()/np.sqrt(len(dd)))
        print('%-22s %.5f +- %.5f%s'%(n,m,e,d),flush=True)
if __name__=='__main__':
    C={f.split('/')[-1].replace('.pkl',''):pickle.load(open(f,'rb')) for f in sys.argv[1:]}
    S=score(C); show(S,sys.argv[1].split('/')[-1].replace('.pkl',''))
