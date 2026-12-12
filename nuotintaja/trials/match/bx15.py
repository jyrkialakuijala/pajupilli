import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
C=dict(it2=(f('it2_g0.5'),K),it2arc=(f('it2arc'),K),arc2=(f('arc2'),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'it2')
