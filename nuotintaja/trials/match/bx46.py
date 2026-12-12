import pickle,evx,ev,stems,os
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
STR={'violin','viola','cello','contrabass'}; LOW={'cello','contrabass'}
def sh(L,sel,d): return [dict(n,t=max(0.0,n['t']+d)) if sel(n) else dict(n) for n in L]
b=f(os.environ.get('BASE','fl16_hn1'))
C=dict(base=(b,K),wm40=(sh(b,lambda n:n['inst'] not in STR,-0.04),K),wp40=(sh(b,lambda n:n['inst'] not in STR,0.04),K),
       lm40=(sh(b,lambda n:n['inst'] in LOW,-0.04),K),lp40=(sh(b,lambda n:n['inst'] in LOW,0.04),K),
       vm30=(sh(b,lambda n:n['inst']=='violin',-0.03),K),vp30=(sh(b,lambda n:n['inst']=='violin',0.03),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
