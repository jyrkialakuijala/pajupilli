import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
C=dict(base=(f('band2_range'),K),bass45=(f('bassadd45'),K),bass70=(f('bassadd70'),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
