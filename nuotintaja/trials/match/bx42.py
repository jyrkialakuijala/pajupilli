import os; os.environ.setdefault('STUNE','459')
import pickle,evx,ev,stems,lev,numpy as np
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
def quieter(L,d,t1=16,t2=19):
    out=[]
    for n in L:
        s=d*float(np.clip((t2-n['t'])/(t2-t1),0,1))
        r=lev.calrow(n['inst'],n['key']); vs=lev.VELS[:len(r)]; cur=float(np.interp(n['vel'],vs,r))
        out.append(dict(n,vel=float(np.clip(lev.vel(n['inst'],n['key'],cur-s),1,127))) if s>0 else dict(n))
    return out
b=f(os.environ.get('BASE','fl16_hn1'))
C=dict(base=(b,K),q2=(quieter(b,2),K),q4=(quieter(b,4),K),q6=(quieter(b,6),K))
if __name__=='__main__':
    for k in ('q2','q4','q6'): pickle.dump(C[k][0],open('cand/fl16_%s.pkl'%k,'wb'))
    S=evx.score(C); ev.show(S,'base')
