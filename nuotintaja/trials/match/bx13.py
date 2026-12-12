import pickle,of_apply,evx,ev,stems
notes=pickle.load(open('of_add1.pkl','rb')); K=dict(room='church',env=stems.LIT,tune=459.0); C={}
C['E459r05_g1']=(pickle.load(open('cand/UE459r05_g1.pkl','rb')),K)
for t,gs in [('E459r02',(1.0,)),('E459r0',(0.5,1.0)),('MIX459r05',(1.0,)),('E459r05L3',(1.0,)),('E459r05',(1.5,))]:
    res=pickle.load(open('w_%s.pkl'%t,'rb'))
    for g in gs:
        L=of_apply.apply(notes,res,GAIN=g,usedecay=False,DROP=-99); pickle.dump(L,open('cand/U%s_g%g.pkl'%(t,g),'wb')); C['%s_g%g'%(t,g)]=(L,K)
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'E459r05_g1')
