import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT); B=pickle.load(open('of_best1.pkl','rb'))
C=dict(base=(B,K),**{n:(pickle.load(open('cand/%s.pkl'%n,'rb')),K) for n in ('noghost','foldG','foldG_noghost')})
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
