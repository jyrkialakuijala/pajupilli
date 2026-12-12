import pickle,numpy as np,evx,ev,stems
B=pickle.load(open('of_best1.pkl','rb'))
K=dict(room='church',env=stems.LIT)
def ov(a,b): return a['t']<b['t']+b['dur'] and b['t']<a['t']+a['dur']
def split(L,double=False):
    V=[n for n in L if n['inst']=='violin']; out=[n for n in L if n['inst']!='violin']
    for n in V:
        others=[m for m in V if m is not n and ov(n,m)]
        if any(m['key']>n['key'] for m in others): out.append(dict(n,inst='violin2'))
        else:
            out.append(dict(n,inst='violin1'))
            if double and not others: out.append(dict(n,inst='violin2'))
    return out
def dropq(L,v): return [n for n in L if n['vel']>=v]
def d5(L,vel):
    add=[(3.45,1.1),(5.95,0.45),(9.95,0.45),(12.95,0.7),(19.45,0.45),(20.45,0.5),(21.45,0.5)]
    return L+[dict(t=t,dur=d,key=74,inst='violin',vel=vel) for t,d in add]
C=dict(base=(B,K),split=(split(B),K),split_double=(split(B,True),K),dropq20=(dropq(B,20),K),dropq30=(dropq(B,30),K),d5_50=(d5(B,50),K),d5_80=(d5(B,80),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
