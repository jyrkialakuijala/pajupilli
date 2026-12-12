"""The bank (semitone channels 24..120 on a tuned grid, power every 4 ms) and the library of rendered notes."""
import numpy as np, sys, pickle, os
from scipy.io import wavfile
from scipy.signal import lfilter, resample_poly
from multiprocessing import Pool
FS=48000; STEP=192; DT=STEP/FS; KEYS=np.arange(24,121); TL=150; PRE=2
def freqs(a4): return a4*2**((KEYS-69)/12)
def neff(a4=440.0): return freqs(a4)*(2**(1/12)-2**(-1/12))/2*1.2*DT          # independent samples a cell
def load(p,t0=0,t1=None):
    fs,x=wavfile.read(p); x=x.astype(np.float64); x=x/32768 if x.dtype!=np.float32 and np.abs(x).max()>4 else x
    x=x[int(t0*fs):(int(t1*fs) if t1 else None)]
    if x.ndim==1: x=x[:,None]
    if fs==44100: x=resample_poly(x,160,147,axis=0)
    return x
def _chan(a):
    x,f=a; n=len(x)//STEP*STEP; B=f*(2**(1/12)-2**(-1/12))/2*1.2; lk=2*np.pi*B/(1.02*FS)
    z=x[:n]*np.exp(-2j*np.pi*f/FS*np.arange(n))
    for _ in range(3): z=lfilter([lk],[1,lk-1],z)
    return (np.abs(z)**2).reshape(-1,STEP).mean(1).astype(np.float32)
def bank(x,a4=440.0,pool=None):
    """x: samples x channels. Power summed over the channels: 97 x frames."""
    jobs=[(x[:,c],f) for c in range(x.shape[1]) for f in freqs(a4)]
    r=(pool.map(_chan,jobs,chunksize=8) if pool else list(map(_chan,jobs)))
    P=np.array(r).reshape(x.shape[1],len(KEYS),-1).sum(0); return P
def build():
    lib=[]
    with Pool(16) as pool:
        for line in open(TPL+'/files.txt'):
            f,name,ks=line.split(); x=load(f+'.wav'); m=x.mean(1)
            for i,k in enumerate(ks.split(',')):
                a=int(max(i*3.0-0.15,0)*FS); seg=m[a:a+int(1.2*FS)]
                if len(seg)<FS//2 or np.abs(seg).max()<=0: continue
                e=np.sqrt(np.convolve(seg**2,np.ones(96)/96,'same')); on=a+int(np.argmax(e>=0.05*e.max()))
                s=on-PRE*STEP
                if s<0: s=0
                P=bank(x[s:s+(TL+2)*STEP],440.0,pool)[:,:TL]
                tot=P.sum()
                lib.append(dict(inst=(name if name!='drums' else k),key=(int(k) if name!='drums' else -1),T=(P/tot).astype(np.float32),level=float(tot)))
            print(f,len(lib),flush=True)
    pickle.dump(lib,open(OUT,'wb'))
if __name__=='__main__':
    TPL,OUT=sys.argv[1],sys.argv[2]; build()
