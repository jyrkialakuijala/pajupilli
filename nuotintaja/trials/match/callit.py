"""The calibration rows again, as the fit sees notes: one literal note (no director, no volume lines, its velocity
kept), 1 s long, through the chain, as its picture's energy."""
import numpy as np,pickle,multiprocessing as mp,stems,cal,lev
R=dict(cal.R); R.update(lev.OLDR); R.pop('trumpet',None); R.pop('timpani',None)
KEYS={i:list(range(lo+2,hi-1,6)) for i,(lo,hi) in R.items()}
def job(a):
    i,k,v=a; return a,float(stems.render(i,k,1.0,v).sum())
if __name__=='__main__':
    J=[(i,k,v) for i in KEYS for k in KEYS[i] for v in cal.VELS]; print(len(J),'notes',flush=True)
    with mp.get_context('fork').Pool(30) as p: C=dict(p.map(job,J,chunksize=2))
    pickle.dump(dict(cal=C,keys=KEYS),open('cal/levels_lit.pkl','wb'))
    for i in KEYS:
        k=KEYS[i][len(KEYS[i])//2]; r=np.array([10*np.log10(C[(i,k,v)]) for v in cal.VELS]); print('%-10s %3d '%(i,k)+' '.join('%6.1f'%x for x in r-r[-1]),flush=True)
