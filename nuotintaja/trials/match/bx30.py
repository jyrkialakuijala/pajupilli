import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); base=pickle.load(open('cand/band2_range.pkl','rb'))
def mk(steps,v1=75):
    L=[dict(n) for n in base]
    for n in L:
        if n['inst']=='cello' and n['key']==36 and abs(n['t']-12.45)<.01: n.update(t=11.95,dur=0.75,vel=v1)
        if 'b' in steps and n['inst']=='cello' and n['key']==46 and 13.3<n['t']<13.75: n['vel']=45
        if 'c' in steps and n['inst']=='cello' and n['key']==36 and 14.3<n['t']<14.7: n['vel']=min(127,n['vel']+15)
    return L
C=dict(base=(base,K),c1=(mk('a'),K),c1lo=(mk('a',50),K),c2=(mk('ab'),K),c3=(mk('abc'),K))
if __name__=='__main__':
    for k in ('c1','c2','c3'): pickle.dump(C[k][0],open('cand/bassfix_%s.pkl'%k,'wb'))
    S=evx.score(C); ev.show(S,'base')
