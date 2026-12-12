import pickle,evx,ev,stems,os
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
def dup(L,src,dst,v,t0=16,lo=0):
    add=[dict(n,inst=dst,vel=v,added=True) for n in L if n['inst']==src and n['vel']>=126 and n['t']>=t0 and n['key']>=lo]
    print(src,dst,v,len(add)); return [dict(n) for n in L]+add
b=f(os.environ.get('BASE','fl16_hn1'))
C=dict(base=(b,K),dv127=(dup(b,'violin','violin2',127),K),dv90=(dup(b,'violin','violin2',90),K),dob127=(dup(b,'flute','oboe',127,lo=58),K),dob90=(dup(b,'flute','oboe',90,lo=58),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
