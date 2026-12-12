"""Sounds still missing: the recording's positive residual over the fitted notes (smoothed as the fit sees it) is read
for harmonic rows that last; each row is tried with every instrument that can play it (strings by register and the
winds of a Classical orchestra), rendered alone, its best gain found against the residual with the one-sided loss;
the best instrument is kept when it lowers the loss by more than COST. Then all notes are refitted together."""
import numpy as np, pickle, os, sys, multiprocessing as mp
import onefit, stems
COMB=[0,12,19,24,28,31,34,36]; CW=[1,.8,.6,.5,.4,.35,.3,.3]
RANGE=dict(violin=(55,100),viola=(48,88),cello=(36,76),contrabass=(28,60),flute=(60,96),oboe=(58,91),clarinet=(50,91),bassoon=(34,72),horn=(41,77))
COST=float(os.environ.get('COST','0.3')); NBLOB=int(os.environ.get('NBLOB','60'))
def strings_inst(k): return 'violin' if k>=55 else 'viola' if k>=48 else 'cello' if k>=36 else 'contrabass'
def blobs(R,w,minlen=8,per=3):
    """Harmonic rows in the residual: per frame up to PER keys by comb salience, the comb taken out after each pick;
    runs of one key lasting MINLEN frames make a row, ranked by their frame-weighted salience."""
    NK,T=R.shape; pick=np.zeros((NK,T))
    for t in range(T):
        r=R[:,t].copy()
        for _ in range(per):
            sal=np.zeros(NK)
            for o,c in zip(COMB,CW): sal[:NK-o]+=c*r[o:]
            sal*= (r>0.05*r.max()+1e-12)                       # its fundamental there
            k=int(np.argmax(sal))
            if sal[k]<=0: break
            pick[k,t]=sal[k]*w[t]
            for o in COMB:
                if k+o<NK: r[k+o]=0
    out=[]
    for k in range(NK):
        on=None
        for t in range(T+1):
            ok=t<T and pick[k,t]>0
            if ok and on is None: on=t
            if (not ok) and on is not None:
                if t-on>=minlen: out.append((pick[k,on:t].sum(),k+24,on,t))
                on=None
    out.sort(reverse=True); return out[:NBLOB]
def candjob(a):
    inst,key,on,off=a; dur=round(max(0.1,(off-on)*stems.DT-0.06),2)                # the smoothing widened the row
    return inst,key,on*stems.DT+0.06,dur,stems.render(inst,key,dur,64,onefit.ROOM)
def gainloss(fit,M,P,t0):
    """The best loss when P (a stem's picture, smoothed) is added at t0 s with one gain, and that gain."""
    X,Xm,w=fit.X.numpy(),fit.Xm.numpy(),fit.w.numpy(); T=X.shape[1]
    off=int(round((t0-stems.LEAD)/stems.DT)); a=max(off,0); b=min(off+P.shape[1],T)
    if b<=a: return 0,0
    Q=P[:,a-off:b-off]; x,xm,m=X[:,a:b],Xm[:,a:b],M[:,a:b]; ww=w[a:b]; tol=10**(onefit.TOL/10)
    def L(g): mm=m+g*Q; return ((np.maximum(x-mm,0)+onefit.LAM*np.maximum(mm-xm*tol,0)).sum(0)*ww).sum()
    l0=L(0); best=(l0,0)
    for g in 10**np.arange(-4,4.01,0.25)*(x.sum()/max(Q.sum(),1e-12)):
        l=L(g); best=min(best,(l,g))
    return l0-best[0],best[1]
def addround(X,notes,S,pool,log=print):
    f=onefit.Fit(X,notes,S).run(iters=900); M=f.M; R=np.maximum(f.X.numpy()-M,0)
    bl=blobs(R,f.w.numpy()); log('   residual rows: %d; explained before %.3f'%(len(bl),onefit.explained(f,onefit.smooth(X))))
    jobs=[]
    for sal,k,on,off in bl:
        for i,(lo,hi) in RANGE.items():
            if lo<=k<=hi and (i in ('flute','oboe','clarinet','bassoon','horn') or i==strings_inst(k)): jobs.append((i,k,on,off))
    C=pool.map(candjob,jobs); best={}
    for (i,k,on,off),(ii,kk,t0,dur,P) in zip(jobs,C):
        gain,g=gainloss(f,M,onefit.smooth(P),t0)
        if (k,on) not in best or gain>best[(k,on)][0]: best[(k,on)]=(gain,i,t0,dur,g,P)
    added=[]
    for (k,on),(gain,i,t0,dur,g,P) in sorted(best.items(),key=lambda z:-z[1][0]):
        if gain<COST: continue
        added.append((dict(t=t0,dur=dur,key=k,inst=i,vel=64.0,share=1.0,level=0.0,added=True),P)); log('   + %-10s key %d at %.2f s for %.2f s: loss -%.2f'%(i,k,t0,dur,gain))
    return f,added
if __name__=='__main__':
    nf,out=sys.argv[1],sys.argv[2]; rounds=int(sys.argv[3]) if len(sys.argv)>3 else 2
    notes=pickle.load(open(nf,'rb')); X=stems.picture(stems.load(stems.REC))
    with mp.get_context('fork').Pool(30) as p:
        S=onefit.getstems(notes,p)
        for it in range(rounds):
            f,added=addround(X,notes,S,p); print('round %d: %d added'%(it,len(added)),flush=True)
            notes=notes+[a for a,_ in added]; S=S+[P for _,P in added]
        f=onefit.Fit(X,notes,S).run(iters=900); print('final explained %.3f overshoot %.3f, %d notes'%(onefit.explained(f,onefit.smooth(X)),onefit.overshoot(f,onefit.smooth(X)),len(notes)))
    pickle.dump(notes,open(out,'wb'))
