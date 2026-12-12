import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
C={n:(f(n),K) for n in ('band2_range','onfix','onfix_half','onfix_strong')}
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'band2_range')
