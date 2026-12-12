import pickle,evx,ev,stems
B=pickle.load(open('cand/arc2_noclar.pkl','rb')); L=dict(stems.LIT)
C=dict(base=(B,dict(room='church',env=L,tune=459.0)),few=(B,dict(room='church',env=dict(L,PJ_SOLO_STRINGS='few'),tune=459.0)),one=(B,dict(room='church',env=dict(L,PJ_SOLO_STRINGS='one'),tune=459.0)))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
