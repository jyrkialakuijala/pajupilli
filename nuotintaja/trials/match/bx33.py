import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
N=['band2_range','bassfix_c3']+['%s_ld_%s'%(a,b) for a in ('band2_range','bassfix_c3') for b in ('up05','05','up10')]
C={n:(f(n),K) for n in N}
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'band2_range')
