"""Whole-piece spectrogram first: tuning, each band's room decay, then the reverberation taken off the
power spectrogram (direct + exponential tail, a one-pole per band), resynthesised with the wet phase."""
import sys, numpy as np
from scipy.io import wavfile
from scipy.signal import stft, istft, find_peaks

def tuning(x, fs):
    n=16384; f,t,X=stft(x,fs,nperseg=n,noverlap=n*3//4); P=np.abs(X)
    cents=[];w=[]
    for j in range(P.shape[1]):
        p=P[:,j]; pk,_=find_peaks(p,height=p.max()*0.03)
        pk=pk[(f[pk]>150)&(f[pk]<1200)]           # low partials: little inharmonic stretch
        for k in pk:
            a,b,c=np.log(p[k-1:k+2]+1e-20); d=0.5*(a-c)/(a-2*b+c)
            fr=(k+d)*fs/n; cents.append(1200*np.log2(fr/440)); w.append(p[k])
    c=np.array(cents); w=np.array(w); ph=np.exp(2j*np.pi*c/100)
    m=(w*ph).sum()/w.sum()
    off=np.angle(m)/(2*np.pi)*100
    return off, abs(m), c, w

def decay(B, dt):
    """B: bands x frames power. The room's decay per band (dB/s): the steep end of the falls that last."""
    L=10*np.log10(B+1e-30); n=int(round(0.25/dt)); out=[]
    tt=np.arange(n)*dt; tc=tt-tt.mean()
    for b in range(L.shape[0]):
        l=L[b]; top=l.max(); s=[]
        for i in range(0,len(l)-n):
            seg=l[i:i+n]
            if seg[0]<top-35 or seg[-1]<top-65: continue
            k=(tc*(seg-seg.mean())).sum()/(tc*tc).sum(); r=seg-seg.mean()-k*tc
            if k<-5 and r.std()<1.0: s.append(-k)       # a clean straight fall
        out.append(np.percentile(s,85) if len(s)>20 else np.nan)
    out=np.array(out); ok=~np.isnan(out)
    out[~ok]=np.interp(np.flatnonzero(~ok),np.flatnonzero(ok),out[ok]) if ok.any() else 30
    return out

def dereverb(x, fs, nfft=2048, hop=256, over=1.0, verbose=True):
    f,t,X=stft(x.T,fs,nperseg=nfft,noverlap=nfft-hop)       # C,F,T
    dt=hop/fs; W=(np.abs(X)**2).sum(0)                      # F,T
    e=np.geomspace(40,20000,41); idx=np.clip(np.searchsorted(e,f)-1,0,39)
    B=np.array([W[idx==i].sum(0) for i in range(40)])
    rate=decay(B,dt)                                        # dB/s per band
    lam=10**(-rate*dt/10)                                   # power kept per frame
    # tail level per band: the largest for which the tail predicted from the dry estimate hardly
    # ever exceeds what is heard (the reverberation cannot be more than the sound)
    D=np.zeros_like(B); A=np.zeros(40)
    for b in range(40):
        w=B[b]; best=0
        for a in np.geomspace(1e-3,1,60):
            R=0.0; neg=0.0; tot=0.0
            for j in range(len(w)):
                d=w[j]-R
                if d<0: neg+= -d
                tot+=w[j]; d=max(d,0); R=lam[b]*(R+a*d)
            if neg<0.02*tot*0+1e9 and neg/tot<0.01: best=a
        A[b]=best*over
    if verbose:
        for b in range(0,40,4): print('  %6.0f Hz  RT60 %.2f s  tail/direct per frame %.4f  (reverb/direct %+.1f dB)'%(np.sqrt(e[b]*e[b+1]),60/rate[b],A[b],10*np.log10(A[b]*lam[b]/(1-lam[b])+1e-12)))
    # per STFT bin with its band's constants
    G=np.ones_like(W); R=np.zeros(W.shape[0]); l=lam[idx]; a=A[idx]
    for j in range(W.shape[1]):
        d=np.maximum(W[:,j]-R,0); G[:,j]=d/(W[:,j]+1e-30); R=l*(R+a*d)
    G=np.maximum(np.sqrt(G),0.03)
    _,z=istft(X*G[None],fs,nperseg=nfft,noverlap=nfft-hop)
    return z.T[:len(x)].astype(np.float32), rate

if __name__=='__main__':
    fs,x=wavfile.read(sys.argv[1]); x=x.astype(np.float64); x=x if x.ndim>1 else x[:,None]
    off,conc,_,_=tuning(x.mean(1),fs)
    print('tuning: %+.1f cents from A=440 on the semitone grid (A = %.1f Hz, or a semitone under: %.1f Hz); concentration %.2f'%(off,440*2**(off/1200),440*2**((off-100)/1200),conc))
    if len(sys.argv)>2:
        z,_=dereverb(x,fs,over=float(sys.argv[3]) if len(sys.argv)>3 else 1.0); wavfile.write(sys.argv[2],fs,z)
