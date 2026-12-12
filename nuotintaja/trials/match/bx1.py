import pickle,numpy as np,evx,ev,stems
B=pickle.load(open('of_best1.pkl','rb'))
def sh(L,dt): return [dict(n,t=max(0.0,n['t']+dt)) for n in L]
def ds(L,f): return [dict(n,dur=max(0.08,n['dur']*f)) for n in L]
K=dict(room='church',env=stems.LIT)
C=dict(base=(B,K),early30=(sh(B,-0.03),K),late30=(sh(B,0.03),K),tune451=(B,dict(K,tune=451.0)),tune459=(B,dict(K,tune=459.0)),
       legato125=(ds(B,1.25),K),legato150=(ds(B,1.5),K),short80=(ds(B,0.8),K),hall=(B,dict(K,room='hall')),concert=(B,dict(K,room='concert')))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
