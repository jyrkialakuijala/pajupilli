import pickle,of_apply,evx,ev,stems
notes=pickle.load(open('of_add1.pkl','rb')); K=dict(room='church',env=stems.LIT,tune=459.0); C={}
for t in ['E459','DB459','MIX459','E459r05','E459L3','DBp2_459']:
    res=pickle.load(open('w_%s.pkl'%t,'rb'))
    for g in ((1.0,1.5) if t=='E459' else (1.0,)):
        L=of_apply.apply(notes,res,GAIN=g,usedecay=False,DROP=-99); pickle.dump(L,open('cand/U%s_g%g.pkl'%(t,g),'wb')); C['%s_g%g'%(t,g)]=(L,K)
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'E459_g1')
