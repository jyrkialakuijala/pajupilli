"""The bank's phasors, what they fail to predict (the innovation), and its picture.
Channels: semitones 24..120 on a tuned grid, complex, 1 ms steps. Each channel is predicted from its last three
steps by coefficients fitted on the 150 ms that ended 30 ms ago (refitted every 10 ms): what goes on as it
was (the harmony) is predicted, what arrives is not. The picture is the innovation's power in 4 ms steps."""
import numpy as np, sys, pickle, os
from scipy.io import wavfile
from scipy.signal import lfilter, resample_poly
from multiprocessing import Pool
FS=48000; STEP=48; POOL=4; DT=STEP*POOL/FS; KEYS=np.arange(24,121); TL=40; PRE=2; ORD=3; W=150; GAP=30; UPD=10; HIST=0.248
def freqs(a4): return a4*2**((KEYS-69)/12)
def wide():
    """Channels one ERB wide and one ERB apart, 60 Hz .. 15 kHz (Glasberg and Moore): the clicks' bank."""
    e=np.arange(21.4*np.log10(4.37e-3*60+1),21.4*np.log10(4.37e-3*15000+1),1.0); f=(10**(e/21.4)-1)/4.37e-3
    return f,24.7*(4.37e-3*f+1)
def chans(a4):
    f=freqs(a4); fw,bw=wide(); return list(zip(f,f*(2**(1/12)-2**(-1/12))/2*1.2))+list(zip(fw,bw))
NS=len(KEYS); NCH=NS+len(wide()[0])
def load(p,t0=0,t1=None):
    fs,x=wavfile.read(p); isint=x.dtype!=np.float32; x=x.astype(np.float64); x=x/32768 if isint else x
    x=x[int(t0*fs):(int(t1*fs) if t1 else None)]
    if x.ndim==1: x=x[:,None]
    if fs==44100: x=resample_poly(x,160,147,axis=0)
    return x
def _chan(a):
    x,f,B=a; n=len(x)//STEP*STEP; lk=min(2*np.pi*B/(1.02*FS),0.5)
    z=x[:n]*np.exp(-2j*np.pi*f/FS*np.arange(n))
    for _ in range(3): z=lfilter([lk],[1,lk-1],z)
    return z[STEP//2::STEP].astype(np.complex128)
def innov(z):
    """z: frames (one channel). Returns the prediction error."""
    T=len(z); e=z.copy()
    if T<W+GAP+ORD+2: return e
    zs=[np.concatenate([np.zeros(k,complex),z[:T-k]]) for k in range(ORD+1)]          # zs[k][s]=z[s-k]
    cs={(i,k):np.concatenate([[0],np.cumsum(np.conj(zs[i])*zs[k])]) for i in range(1,ORD+1) for k in range(0,ORD+1)}
    pts=np.arange(W+GAP+ORD,T,UPD); hi=pts-GAP; lo=hi-W
    R=np.empty((len(pts),ORD,ORD),complex); r=np.empty((len(pts),ORD),complex)
    for i in range(1,ORD+1):
        r[:,i-1]=cs[(i,0)][hi]-cs[(i,0)][lo]
        for k in range(1,ORD+1): R[:,i-1,k-1]=cs[(i,k)][hi]-cs[(i,k)][lo]
    tr=np.real(np.einsum('nii->n',R))/ORD
    R=R+(1e-4*tr+1e-18)[:,None,None]*np.eye(ORD)
    a=np.linalg.solve(R,r[:,:,None])[:,:,0]                                          # len(pts) x ORD
    idx=np.clip((np.arange(T)-(W+GAP+ORD))//UPD,0,len(pts)-1); A=a[idx]; A[:W+GAP+ORD]=0
    pred=sum(A[:,k-1]*zs[k] for k in range(1,ORD+1)); return z-pred
def _both(a):
    z=_chan(a); e=innov(z); n=len(z)//POOL*POOL
    return ((np.abs(e[:n])**2).reshape(-1,POOL).mean(1).astype(np.float32),(np.abs(z[:n])**2).reshape(-1,POOL).mean(1).astype(np.float32))
def pictures(x,a4=440.0,pool=None):
    """x: samples x channels. The innovation's power and the plain power, summed over the channels: 97 x frames (4 ms)."""
    jobs=[(x[:,c],f,B) for c in range(x.shape[1]) for f,B in chans(a4)]
    r=pool.map(_both,jobs,chunksize=8) if pool else list(map(_both,jobs))
    I=np.array([q[0] for q in r]).reshape(x.shape[1],NCH,-1).sum(0); P=np.array([q[1] for q in r]).reshape(x.shape[1],NCH,-1).sum(0)
    return I,P
def build(tpl,out):
    lib=[]; h=int(HIST*FS)
    with Pool(16) as pool:
        for line in open(tpl+'/files.txt'):
            f,name,ks=line.split(); x=load(f+'.wav'); m=x.mean(1)
            for i,k in enumerate(ks.split(',')):
                a=int(max(i*3.0-0.15,0)*FS); seg=m[a:a+int(1.2*FS)]
                if len(seg)<FS//2 or np.abs(seg).max()<=0: continue
                e=np.sqrt(np.convolve(seg**2,np.ones(96)/96,'same')); on=a+int(np.argmax(e>=0.05*e.max()))
                s=on-h; xs=x[max(s,0):on+int(0.3*FS)]
                if s<0: xs=np.concatenate([np.zeros((-s,x.shape[1])),xs])
                I,P=pictures(xs,440.0,pool); c=int(HIST/DT)-PRE
                T=I[:,c:c+TL]; Tp=P[:,c:c+TL]
                lib.append(dict(inst=(name if name!='drums' else k),key=(int(k) if name!='drums' else -1),T=(T/T.sum()).astype(np.float32),level=float(T.sum()),P=(Tp/Tp.sum()).astype(np.float32)))
            print(f,len(lib),flush=True)
    pickle.dump(lib,open(out,'wb'))
if __name__=='__main__': build(sys.argv[1],sys.argv[2])
