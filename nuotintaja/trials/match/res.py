import numpy as np,pickle,os,multiprocessing as mp,harm3,lev
FIX=('violin','viola','cello','contrabass')
def fitv(a):
    FR,K=a; c='sym/k550.fit_fr%d_k%d.pkl'%(FR,K)
    if not os.path.exists(c): pickle.dump(harm3.fitstage('sym/k550.wav','zall.pkl',455.0,FIX,FR,K),open(c,'wb'))
    return c
if __name__=='__main__':
    V=[(50,4),(50,8),(50,12),(25,6),(25,10),(100,6),(100,10)]
    with mp.get_context('fork').Pool(7) as p: cs=p.map(fitv,V)
    jobs=[]
    for (FR,K),c in zip(V,cs):
        F=pickle.load(open(c,'rb')); ml=max(2,int(round(150/FR)))
        for nm,kw in (('',{}),('_abs',dict(ABS=0.003))):
            nt=harm3.notes(F,MINLEN=ml,**kw); jobs.append(harm3.judge(nt,'r_fr%d_k%d%s'%(FR,K,nm))); print(FR,K,nm,len(nt),'notes',flush=True)
    with mp.Pool(14) as p:
        for r in p.imap_unordered(lev.job,jobs): print('%-18s Zimtohrli %.5f'%r[:2],flush=True)
