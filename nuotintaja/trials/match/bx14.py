import pickle,evx,ev,stems,numpy as np
f=lambda n: pickle.load(open(n,'rb')); L=dict(room='church',env=stems.LIT); N=dict(room='church',env={'PJ_LINES':'0'})
C=dict(old=(f('of_best1.pkl'),L),new=(f('cand/UE459r05_g1.pkl'),dict(L,tune=459.0)),old_nolines=(f('of_best1.pkl'),N),new_nolines=(f('cand/UE459r05_g1.pkl'),dict(N,tune=459.0)),old_default=(f('of_best1.pkl'),dict(room='church',env={})))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'old')
    a=S['old_default'][2]; b=S['new_nolines'][2]; d=np.array([b[s]-a[s] for s in a]); print('new without lines vs old as played before: %+.5f +- %.5f'%(d.mean(),d.std()/np.sqrt(len(d))))
