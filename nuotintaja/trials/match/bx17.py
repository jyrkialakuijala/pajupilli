import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); B=pickle.load(open('cand/arc2.pkl','rb'))
def st(f,o=0.0,t0=2.0): return [dict(n,t=max(0.0,t0+(n['t']-t0)*f+o),dur=n['dur']*f) for n in B]
C=dict(base=(B,K),fast05=(st(0.995),K),slow05=(st(1.005),K),fast1=(st(0.99),K),slow1=(st(1.01),K),early15=(st(1.0,-0.015),K),late15=(st(1.0,0.015),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
