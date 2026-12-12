import pickle,evx,ev,stems
L=pickle.load(open('cand/UE459r05_g1.pkl','rb')); b=dict(room='church',tune=459.0)
C=dict(default=(L,dict(b,env={})),nolines=(L,dict(b,env={'PJ_LINES':'0'})),nowindself=(L,dict(b,env={'PJ_WIND_SELF':'0'})),
       neither=(L,dict(b,env={'PJ_LINES':'0','PJ_WIND_SELF':'0'})),novib=(L,dict(b,env={'PJ_LINES':'0','PJ_WIND_SELF':'0','PJ_DIRECTOR_VIBALL':'0'})),literal=(L,dict(b,env=stems.LIT)))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'default')
