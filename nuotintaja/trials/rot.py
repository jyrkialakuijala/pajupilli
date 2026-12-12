"""A Zimtohrli-like spectrogram for music: rotating phasors on the tuned semitone grid (K a semitone), each
followed by three leaky integrators whose leak follows the channel's bandwidth (as Zimtohrli's Rotators),
power averaged to 5 ms steps. Then the room's tail taken off per channel (as sd.py), compared with the dry."""
import sys, numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter
sys.path.insert(0,'.')
import sd
STEP=240
def rotspec(x, fs, a4=440.0, K=1, lo=21, hi=120, bw=1.0):
    keys=np.arange(lo*K,hi*K+1)/K; fr=a4*2**((keys-69)/12); n=len(x)//STEP*STEP
    t=np.arange(n); out=np.zeros((len(fr),n//STEP),np.float32)
    for i,f in enumerate(fr):
        B=bw*f*(2**(1/(12*K))-2**(-1/(12*K)))/2*2          # two-sided -3 dB width: its neighbours' spacing
        lk=min(2*np.pi*B/(1.02*fs),0.5); w=1-lk
        z=x[:n]*np.exp(-2j*np.pi*f/fs*t)
        for _ in range(3): z=lfilter([lk],[1,-w],z)
        out[i]=(np.abs(z)**2).reshape(-1,STEP).mean(1)
    return fr,out
def detail(W, rate, dt):
    lam=10**(-rate*dt/10); D=np.zeros_like(W); A=np.zeros(len(W))
    for b in range(len(W)):
        w=W[b].astype(np.float64); best=0; tot=w.sum()
        if tot<=0: continue
        for a in np.geomspace(1e-4,1,50):
            R=0.0; neg=0.0
            for v in w:
                d=v-R
                if d<0: neg-=d; d=0
                R=lam[b]*(R+a*d)
            if neg/tot<0.01: best=a
        R=0.0
        for j,v in enumerate(w):
            d=max(v-R,0); D[b,j]=d; R=lam[b]*(R+best*d)
        A[b]=best
    return D,A
def lsd(a,b):
    n=min(a.shape[1],b.shape[1]); a=a[:,:n]; b=b[:,:n]*(a[:,:n].sum()/b[:,:n].sum()); fl=1e-6*a.max()
    on=a.sum(0)>1e-4*a.sum(0).max()
    return np.sqrt(np.mean((10*np.log10((a+fl)/(b+fl)))**2)), 10*np.log10(b[:,~on].sum(0).mean()/a[:,on].sum(0).mean()+1e-12)
def load(p):
    fs,x=wavfile.read(p); return fs,x.astype(np.float64).mean(1)
if __name__=='__main__':
    room=sys.argv[1]; K=int(sys.argv[2]) if len(sys.argv)>2 else 1
    fs,dry=load('t_dry.wav'); _,wet=load('t_%s.wav'%room); _,stf=load('t_%s_sd.wav'%room)
    off,_,_,_=sd.tuning(wet,fs); a4=440*2**(off/1200)
    fr,D0=rotspec(dry,fs,a4,K); _,W=rotspec(wet,fs,a4,K); _,S=rotspec(stf,fs,a4,K)
    dt=STEP/fs; rate=sd.decay(W.astype(np.float64),dt)
    D,A=detail(W,rate,dt)
    print(room,'K=%d  A=%.1f Hz  %d channels'%(K,a4,len(fr)))
    for nm,v in (('wet',W),('STFT method, seen by the rotators',S),('rotator method',D)):
        print('  %-36s LSD %5.2f dB   in dry silence %6.1f dB'%((nm,)+lsd(D0,v)))
    i=[np.argmin(abs(fr-f)) for f in (110,220,440,880,1760,3520,7040)]
    print('  RT60 read at 110..7040 Hz by octaves:',' '.join('%.2f'%(60/rate[k]) for k in i))
    np.savez('rot_%s.npz'%room,fr=fr,D0=D0,W=W,D=D,S=S,rate=rate)
