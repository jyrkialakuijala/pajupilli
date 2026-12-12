import os; os.environ.setdefault('STUNE','459')
import pickle,evx,ev,stems,numpy as np
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
STR={'violin','viola','cello','contrabass'}
X=stems.picture(stems.load(stems.REC))
def split(L,thr=3,t0=0,mind=0.4):
    out=[]; c=0
    for x in L:
        if x['inst'] not in STR or x['dur']<mind or x['t']<t0: out.append(dict(x)); continue
        j=x['key']-24; e=10*np.log10(X[j]+X[min(j+12,96)]+1e-9); a=int(x['t']/stems.DT); b=int((x['t']+x['dur'])/stems.DT)
        r=np.array([e[i+1]-e[i-2] for i in range(a+4,b-1)])
        pk=[(a+4+i)*stems.DT for i in range(1,len(r)-1) if r[i]>=thr and r[i]>=r[i-1] and r[i]>=r[i+1]]
        cuts=[x['t']]
        for p in pk:
            if p-cuts[-1]>=0.1 and x['t']+x['dur']-p>=0.1: cuts.append(p)
        ends=cuts[1:]+[x['t']+x['dur']]; c+=len(cuts)-1
        for s,e2 in zip(cuts,ends): out.append(dict(x,t=s,dur=e2-s-0.02 if e2<x['t']+x['dur'] else e2-s))
    print('split',thr,t0,c); return out
b=f(os.environ.get('BASE','c3w16'))
C=dict(base=(b,K),sp3=(split(b,3),K),sp5=(split(b,5),K),sp3f=(split(b,3,16),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
