import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
C=dict(base=(f('arc2'),K),warp1=(f('warp1'),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
