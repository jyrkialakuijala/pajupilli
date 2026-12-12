import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
def sc(L,g): return [dict(n,dur=n['dur']*g.get(n['inst'],1.0)) for n in L]
c3=f('bassfix_c3'); W=dict(bassoon=1.6,oboe=1.6)
C=dict(fl16_hn1=(sc(c3,dict(W,flute=1.6)),K),fl19_hn1=(sc(c3,dict(W,flute=1.9)),K),fl22_hn1=(sc(c3,dict(W,flute=2.2)),K),fl19_hn08=(sc(c3,dict(W,flute=1.9,horn=0.8)),K),fl19_bo1=(sc(c3,dict(flute=1.9)),K))
if __name__=='__main__':
    for k in C: pickle.dump(C[k][0],open('cand/%s.pkl'%k,'wb'))
    S=evx.score(C); ev.show(S,'fl16_hn1')
