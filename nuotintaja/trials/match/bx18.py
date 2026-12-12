import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); B=pickle.load(open('cand/arc2.pkl','rb'))
def st(f,t0=2.0): return [dict(n,t=max(0.0,t0+(n['t']-t0)*f),dur=n['dur']*f) for n in B]
C=dict(base=(B,K),slow03=(st(1.003),K),slow05=(st(1.005),K),slow07=(st(1.007),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
