import numpy as np,pickle,onefit,stems,lev,of_apply,miss,multiprocessing as mp
B=pickle.load(open('of_best1.pkl','rb')); R=pickle.load(open('of_two_LAM6REG0.2.pkl','rb'))
X=onefit.smooth(R['X']); M=R['r']['M']; T=min(X.shape[1],M.shape[1])
def inst(k): return 'viola' if k<=66 else 'violin'
def mk(o):
    i=inst(o['key']); d=round(max(0.15,o['dur']),2); P=stems.render(i,o['key'],d,64); j=o['key']-stems.KEYS[0]
    a=int(round(o['t']/stems.DT)); L=int(round(d/stems.DT)); s0=int(round(stems.LEAD/stems.DT))
    res=np.clip(X[j,a:a+L]-M[j,a:a+L],0,None).sum(); st=P[j,s0:s0+L].sum()+1e-30
    sh=10*np.log10(res/st+1e-30); v=lev.vel(i,o['key'],of_apply.curlevel(i,o['key'],64)+sh)
    return dict(t=round(o['t'],2),dur=d,key=o['key'],inst=i,vel=float(np.clip(v,10,127)),added='miss')
if __name__=='__main__':
    F=[o for o in miss.find() if o['t']>=2.0]
    with mp.get_context('fork').Pool(16) as p: A=p.map(mk,F)
    for a in A: print(a['t'],a['key'],a['inst'],round(a['vel']))
    pickle.dump(B+A,open('cand/miss_all.pkl','wb'))
    pickle.dump(B+[a for a in A if a['inst']=='viola'],open('cand/miss_viola.pkl','wb'))
    pickle.dump(B+[a for a in A if a['t']<8],open('cand/miss_open.pkl','wb'))
