import pickle,evx,ev,stems,bx46
K=bx46.K; b=bx46.b; LOW=bx46.LOW; sh=bx46.sh
C=dict(base=(b,K),lm40=(sh(b,lambda n:n['inst'] in LOW,-0.04),K),lm80=(sh(b,lambda n:n['inst'] in LOW,-0.08),K),lp40=(sh(b,lambda n:n['inst'] in LOW,0.04),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
