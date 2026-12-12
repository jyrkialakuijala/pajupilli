"""The end result against the original by Zimtohrli: both mono at 48 kHz, the result moved in time to where its
level over time fits the original's best (within a second), its level set to the original's, lengths made equal."""
import sys, numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly
sys.path.insert(0,'/home/jyrki/zimtohrli/build/lib.linux-x86_64-cpython-314')
import pyohrli
Zm=pyohrli.Pyohrli()
def load(p):
    fs,x=wavfile.read(p); x=x.astype(np.float64)/(32768 if x.dtype==np.int16 else 1); x=x.mean(1) if x.ndim>1 else x
    return resample_poly(x,160,147) if fs==44100 else x
def env(x,h=480): n=len(x)//h*h; return np.sqrt((x[:n]**2).reshape(-1,h).mean(1))
def fit(a,b,maxlag=2.5):
    ea,eb=env(a),env(b); n=min(len(ea),len(eb)); best=(-2,0)
    for l in range(-int(maxlag*100),int(maxlag*100)+1):
        u=ea[max(l,0):n+min(l,0)]; v=eb[max(-l,0):n-max(l,0)]; m=min(len(u),len(v)); c=np.corrcoef(u[:m],v[:m])[0,1] if m>100 else -2
        if c>best[0]: best=(c,l)
    l=best[1]*480; b=np.concatenate([np.zeros(max(l,0)),b[max(-l,0):]]); n=len(a); b=np.concatenate([b,np.zeros(max(n-len(b),0))])[:n]
    b=b*np.sqrt((a**2).mean()/max((b**2).mean(),1e-20)); return b,best
def dist(a,b): return float(Zm.distance(np.clip(a,-1,1).astype(np.float32),np.clip(b,-1,1).astype(np.float32)))
if __name__=='__main__':
    a=load(sys.argv[1])
    for p in sys.argv[2:]:
        b,(c,l)=fit(a,load(p)); print('%.5f  (moved %+.2f s, level-over-time correlation %.2f)  %s'%(dist(a,b),l/100,c,p.split('/')[-1]))
