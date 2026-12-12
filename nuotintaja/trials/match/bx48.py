import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); b=pickle.load(open('cand/fl16_hn1.pkl','rb'))
C=dict(base=(b,K),v6=(b,dict(K,maxv=6)))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
