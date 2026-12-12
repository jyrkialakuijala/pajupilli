import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); B=pickle.load(open('cand/arc2.pkl','rb'))
C=dict(base=(B,K),**{'no_'+i:([n for n in B if n['inst']!=i],K) for i in ('horn','flute','clarinet','oboe','bassoon')})
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
