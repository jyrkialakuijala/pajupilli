import pickle,evx,ev,stems,os
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
b=f(os.environ.get('BASE','fl16_hn1'))
OVER=[('contrabass',7.95,32),('cello',18.80,39),('cello',7.10,44),('violin',18.80,62),('cello',12.70,38),('violin',18.60,73),('horn',6.10,57),('violin',5.80,67),('violin',10.30,66)]
def drop(L,which): return [dict(n) for n in L if not any(n['inst']==i and abs(n['t']-t)<0.01 and n['key']==k for i,t,k in which)]
C=dict(base=(b,K),drop3=(drop(b,OVER[:3]),K),drop6=(drop(b,OVER[:6]),K),drop9=(drop(b,OVER),K))
if __name__=='__main__':
    print({k:len(v[0]) for k,v in C.items()})
    S=evx.score(C); ev.show(S,'base')
