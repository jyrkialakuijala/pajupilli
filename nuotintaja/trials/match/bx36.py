import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
STR={'violin','viola','cello','contrabass'}
def wl(L,g): return [dict(n,dur=n['dur']*g) if n['inst'] not in STR else dict(n) for n in L]
def hold(L,cap,mn=1.0):
    out=[dict(n) for n in L]
    for n in out:
        if n['inst'] in STR: continue
        nxt=[m['t'] for m in out if m['inst']==n['inst'] and m['t']>n['t']+0.05]
        e=min(nxt) if nxt else n['t']+cap; n['dur']=max(n['dur']*mn,min(e-n['t'],cap))
    return out
c3=f('bassfix_c3')
C=dict(c3w16=(wl(c3,1.6),K),c3w20=(wl(c3,2.0),K),c3w25=(wl(c3,2.5),K),hold1=(hold(c3,1.0),K),hold2=(hold(c3,2.0),K))
if __name__=='__main__':
    for k in C: pickle.dump(C[k][0],open('cand/%s.pkl'%k,'wb'))
    S=evx.score(C); ev.show(S,'c3w16')
