import pickle,evx,ev,stems,bx41
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
b=f('fl16_hn1'); dv=bx41.dup(b,'violin','violin2',90); pickle.dump(dv,open('cand/fl16_dv90.pkl','wb'))
C=dict(published=(f('band2_range'),K),fl16_hn1=(b,K),fl16_dv90=(dv,K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'published')
