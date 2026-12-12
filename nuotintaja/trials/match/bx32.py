import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
STR={'violin','viola','cello','contrabass'}
def wl(L,g): return [dict(n,dur=n['dur']*g) if n['inst'] not in STR else dict(n) for n in L]
b=f('band2_range'); c3=f('bassfix_c3')
C=dict(base=(b,K),c3=(c3,K),w12=(wl(b,1.2),K),c3w12=(wl(c3,1.2),K),c3w14=(wl(c3,1.4),K))
if __name__=='__main__':
    for k in ('c3w12','c3w14'): pickle.dump(C[k][0],open('cand/%s.pkl'%k,'wb'))
    S=evx.score(C); ev.show(S,'base')
