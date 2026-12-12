import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); f=lambda n: pickle.load(open('cand/%s.pkl'%n,'rb'))
STR={'violin','viola','cello','contrabass'}
def merge(L,gap,which):
    L=sorted([dict(n) for n in L],key=lambda n:n['t']); out=[]; c=0
    for n in L:
        ok=(n['inst'] in STR)==(which=='str') or which=='all'
        prev=[p for p in out if p['inst']==n['inst'] and p['key']==n['key'] and 0<=n['t']-(p['t']+p['dur'])<=gap] if ok else []
        if prev: p=prev[-1]; p['dur']=n['t']+n['dur']-p['t']; p['vel']=max(p['vel'],n['vel']); c+=1
        else: out.append(n)
    print(which,gap,'joined',c); return out
b=f('c3w14')
C=dict(c3w14=(b,K),ms08=(merge(b,0.08,'str'),K),ms15=(merge(b,0.15,'str'),K),ms30=(merge(b,0.3,'str'),K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'c3w14')
