import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); B=pickle.load(open('cand/arc2.pkl','rb')); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
sh=lambda o:[dict(n,t=max(0.0,n['t']+o)) for n in B]
C=dict(base=(B,K),early60=(sh(-0.06),K),early120=(sh(-0.12),K),warp05=(f('warp0.5'),K),warp1=(f('warp1'),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
