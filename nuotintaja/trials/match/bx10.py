import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); D=dict(K,env={})
f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
C=dict(fold459=(f('foldG'),K),E459_g1=(f('E459_g1'),K),E459_g1_fold=(f('E459_g1_fold'),K),fold459dir=(f('foldG'),D),E459_g1_folddir=(f('E459_g1_fold'),D))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'fold459')
    import numpy as np; a=S['fold459dir'][2]; b=S['E459_g1_folddir'][2]; d=np.array([b[s]-a[s] for s in a]); print('directed: new vs old %+.5f +- %.5f'%(d.mean(),d.std()/np.sqrt(len(d))))
