import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT); B=pickle.load(open('of_best1.pkl','rb'))
C=dict(base=(B,K),tune459=(B,dict(K,tune=459.0)),tune459dir=(B,dict(K,tune=459.0,env={})),basedir=(B,dict(K,env={})))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
