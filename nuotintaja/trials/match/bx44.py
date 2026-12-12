import os; os.environ.setdefault('STUNE','459')
import pickle,evx,ev,stems,lev,numpy as np
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
def db(L,inst,d):
    out=[]
    for n in L:
        if n['inst']!=inst: out.append(dict(n)); continue
        r=lev.calrow(n['inst'],n['key']); vs=lev.VELS[:len(r)]; cur=float(np.interp(n['vel'],vs,r))
        out.append(dict(n,vel=float(np.clip(lev.vel(n['inst'],n['key'],cur+d),1,127))))
    return out
b=f(os.environ.get('BASE','fl16_hn1'))
C=dict(base=(b,K),flm3=(db(b,'flute',-3),K),flp3=(db(b,'flute',3),K),hnm3=(db(b,'horn',-3),K),hnp3=(db(b,'horn',3),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
