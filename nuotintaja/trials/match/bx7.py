import pickle,numpy as np,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); B=pickle.load(open('cand/foldG.pkl','rb'))
S_={'violin','viola','cello','contrabass'}
def mv(L,grp,d): return [dict(n,vel=float(np.clip(n['vel']+d,1,127))) if (grp=='all' or (n['inst'] in S_)==(grp=='strings')) else n for n in L]
C=dict(base459=(B,K),**{'%s%+d'%(g,d):(mv(B,g,d),K) for g in ('strings','winds','all') for d in (8,-8)})
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base459')
