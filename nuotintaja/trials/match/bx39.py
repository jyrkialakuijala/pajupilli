import pickle,evx,ev,stems,os
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
def sc(L,g): return [dict(n,dur=n['dur']*g.get(n['inst'],1.0)) for n in L]
b=f(os.environ.get('BASE','c3w16'))
C=dict(base=(b,K),vn09=(sc(b,dict(violin=0.9)),K),vn12=(sc(b,dict(violin=1.2)),K),lo13=(sc(b,dict(cello=1.3,contrabass=1.3)),K),lo08=(sc(b,dict(cello=0.8,contrabass=0.8)),K),va13=(sc(b,dict(viola=1.3)),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
