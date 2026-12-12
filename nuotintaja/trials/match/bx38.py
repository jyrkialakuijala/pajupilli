import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
def sc(L,g):
    return [dict(n,dur=n['dur']*g.get(n['inst'],1.0)) for n in L]
c3=f('bassfix_c3'); W=dict(flute=1.6,horn=1.6,bassoon=1.6,oboe=1.6)
C=dict(c3w16=(sc(c3,W),K),fl1_hn16=(sc(c3,dict(W,flute=1.0)),K),fl22_hn16=(sc(c3,dict(W,flute=2.2)),K),fl16_hn1=(sc(c3,dict(W,horn=1.0)),K),fl16_hn22=(sc(c3,dict(W,horn=2.2)),K))
if __name__=='__main__':
    for k in C: pickle.dump(C[k][0],open('cand/%s.pkl'%k,'wb'))
    S=evx.score(C); ev.show(S,'c3w16')
