"""One inverse step on the low notes: the recording against the mean of the base's takes, per note in its band and
octave over its length; the velocity moved through the calibration row by a part of the deficit."""
import os; os.environ.setdefault('STUNE','459')
import numpy as np,pickle,stems,lev,sys,glob
def deficits(L,takes,KMAX=55):
    X=stems.picture(stems.load(stems.REC)); Ys=[stems.picture(np.convolve(stems.load(f),stems.chainfilter(),'same')) for f in takes]
    m=min([X.shape[1]]+[y.shape[1] for y in Ys]); X=X[:,:m]; Y=np.mean([y[:,:m] for y in Ys],0); g=10*np.log10(X.sum()/Y.sum()); D=[]
    for n in L:
        if n['key']>=KMAX: D.append(None); continue
        j=n['key']-24; a=int((n['t']+0.05)/stems.DT); b=max(a+3,int((n['t']+min(n['dur'],0.5))/stems.DT)); r=[j,j+12]
        D.append(10*np.log10(X[r,a:b].sum()/Y[r,a:b].sum())-g)
    return D
def step(L,D,f=0.5,up_only=False,cap=12):
    out=[]
    for n,d in zip(L,D):
        if d is None or (up_only and d<0): out.append(dict(n)); continue
        r=lev.calrow(n['inst'],n['key']); vs=lev.VELS[:len(r)]; cur=float(np.interp(n['vel'],vs,r))
        out.append(dict(n,vel=float(np.clip(lev.vel(n['inst'],n['key'],cur+f*np.clip(d,-cap,cap)),10,127))))
    return out
if __name__=='__main__':
    src=sys.argv[1]; L=pickle.load(open('cand/%s.pkl'%src,'rb')); D=deficits(L,sorted(glob.glob('sym/EX_%s_1000_[0-9].wav'%sys.argv[2])))
    for n,d in sorted(zip(L,D),key=lambda x:x[0]['t']):
        if d is not None: print('%-10s %5.2f %3d v%5.1f  %+5.1f dB'%(n['inst'],n['t'],n['key'],n['vel'],d))
    for nm,kw in (('ld_up05',dict(up_only=True)),('ld_05',{}),('ld_up10',dict(up_only=True,f=1.0))):
        pickle.dump(step(L,D,**kw),open('cand/%s_%s.pkl'%(src,nm),'wb'))
