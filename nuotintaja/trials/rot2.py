import sys, numpy as np
sys.path.insert(0,'.')
import rot, sd
room=sys.argv[1]; z=np.load('rot_%s.npz'%room); fr,D0,W,S=z['fr'],z['D0'],z['W'].astype(np.float64),z['S']
dt=rot.STEP/48000; nb=len(fr); K=round(1/(12*np.log2(fr[1]/fr[0])))
def slopes(l):
    n=int(round(0.25/dt)); tt=np.arange(n)*dt; tc=tt-tt.mean(); top=l.max(); s=[]
    for i in range(0,len(l)-n,4):
        seg=l[i:i+n]
        if seg[0]<top-35 or seg[-1]<top-65: continue
        k=(tc*(seg-seg.mean())).sum()/(tc*tc).sum(); r=seg-seg.mean()-k*tc
        if k<-5 and r.std()<1.0: s.append(-k)
    return s
L=10*np.log10(W+1e-30); sl=[slopes(L[b]) for b in range(nb)]
h=6*K; rate=np.zeros(nb)
for b in range(nb):
    p=sum(sl[max(0,b-h):b+h+1],[]); rate[b]=np.percentile(p,85) if len(p)>30 else np.nan
ok=~np.isnan(rate); rate[~ok]=np.interp(np.flatnonzero(~ok),np.flatnonzero(ok),rate[ok])
lam=10**(-rate*dt/10)
def run(w,l,a):
    R=0.0; neg=0.0; d_=np.empty_like(w)
    for j,v in enumerate(w):
        d=v-R
        if d<0: neg-=d; d=0
        d_[j]=d; R=l*(R+a*d)
    return d_,neg
grid=np.geomspace(1e-4,1,40); negs=np.array([[run(W[b],lam[b],a)[1] for a in grid] for b in range(nb)]); tot=W.sum(1)
A=np.zeros(nb)
for b in range(nb):
    s=slice(max(0,b-h),b+h+1); r=negs[s].sum(0)/tot[s].sum(); A[b]=grid[np.flatnonzero(r<0.01)[-1]] if (r<0.01).any() else 0
D=np.array([run(W[b],lam[b],A[b])[0] for b in range(nb)])
for nm,v in (('wet',W),('STFT method, seen by the rotators',S),('rotator method, pooled by octave',D)):
    print('  %-36s LSD %5.2f dB   in dry silence %6.1f dB'%((nm,)+rot.lsd(D0,v)))
i=[np.argmin(abs(fr-f)) for f in (110,220,440,880,1760,3520,7040)]
print('  RT60 read at 110..7040 Hz by octaves:',' '.join('%.2f'%(60/rate[k]) for k in i))
