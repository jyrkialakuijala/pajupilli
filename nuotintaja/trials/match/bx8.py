import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0)
C=dict(best459=(pickle.load(open('of_best1.pkl','rb')),K),fold459=(pickle.load(open('cand/foldG.pkl','rb')),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'best459')
