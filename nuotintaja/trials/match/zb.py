"""Balancing by Zimtohrli itself: every instrument in every span of the piece moved up or down in velocity; the moves
that lower Zimtohrli are combined, checked, and the round repeats with smaller steps."""
import pickle,multiprocessing as mp,lev,stems,numpy as np,sys
SEG=[0,4,8,12,16,19,23]
def seg(t): return int(np.searchsorted(SEG,t,side='right')-1)
def moved(L,g,d):
    L=[dict(n) for n in L]
    for n in L:
        if (n['inst'],seg(n['t']))==g: n['vel']=float(np.clip(n['vel']+d,8,127))
    return L
def job(a):
    k,nt=a; return k,lev.render_score(nt,'ZB_'+str(abs(hash(k))),room='church',env=stems.LIT)[0]
if __name__=='__main__':
    cur=pickle.load(open(sys.argv[1],'rb')); tag=sys.argv[2]; steps=[int(s) for s in sys.argv[3].split(',')]
    P=mp.get_context('fork').Pool(10)
    z0=dict(P.map(job,[('cur',cur)]))['cur']; print('start',round(z0,5),flush=True)
    for d in steps:
        G=sorted({(n['inst'],seg(n['t'])) for n in cur})
        J=[((g,s),moved(cur,g,s)) for g in G for s in (d,-d)]
        R=dict(P.map(job,J))
        gain={}
        for (g,s),z in R.items():
            if z<z0 and (g not in gain or z<gain[g][1]): gain[g]=(s,z)
        for g,(s,z) in sorted(gain.items(),key=lambda x:x[1][1]): print('  ',g,s,round(z0-z,5),flush=True)
        # combine the best moves, taking as many as keep helping
        order=sorted(gain.items(),key=lambda x:x[1][1]); cands=[]
        for m in (len(order),len(order)//2,len(order)//4,max(1,len(order)//8),1):
            L=cur
            for g,(s,z) in order[:m]: L=moved(L,g,s)
            cands.append((m,L))
        if not order: print('step',d,'no move helps',flush=True); continue
        RC=P.map(job,[(m,L) for m,L in cands]); best=min(RC,key=lambda r:r[1])
        print('step',d,'combined',[(m,round(z,5)) for m,z in RC],flush=True)
        if best[1]<z0:
            cur=dict(cands)[best[0]]; z0=best[1]; pickle.dump(cur,open('zb_%s.pkl'%tag,'wb'))
        print('step',d,'now',round(z0,5),flush=True)
