import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT); B=pickle.load(open('of_best1.pkl','rb'))
C=dict(base=(B,K),**{'tune%d'%t:(B,dict(K,tune=float(t))) for t in (457,459,461,463,465,467)})
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
