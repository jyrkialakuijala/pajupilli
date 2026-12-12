import sys, numpy as np
from scipy.io import wavfile
from scipy.signal import stft
def spec(p):
    fs,x = wavfile.read(p); x = x.mean(1) if x.ndim>1 else x
    f,t,X = stft(x, fs, nperseg=2048, noverlap=1536)
    P = np.abs(X)**2
    # 48 log bands 50 Hz..16 kHz
    e = np.geomspace(50,16000,49); B = np.array([P[(f>=e[i])&(f<e[i+1])].sum(0) for i in range(48)])
    return t, B
t,D = spec(sys.argv[1])
for p in sys.argv[2:]:
    t2,W = spec(p); n=min(D.shape[1],W.shape[1]); d=D[:,:n]; w=W[:,:n]
    # best lag (frames) and overall gain
    best=None
    for lag in range(0,12):
        a=d[:,:n-lag]; b=w[:,lag:]
        g=a.sum()/b.sum(); b=b*g
        fl=1e-6*a.max()
        on=(a.sum(0)>1e-4*a.sum(0).max())           # frames where the dry sounds
        lsd=np.sqrt(np.mean((10*np.log10((a+fl)/(b+fl)))**2))
        # reverb left where dry is silent, dB re the dry's mean sounding level
        res=10*np.log10(b[:,~on].sum(0).mean()/a[:,on].sum(0).mean()+1e-12)
        keep=10*np.log10(b[:,on].sum()/a[:,on].sum())
        if best is None or lsd<best[0]: best=(lsd,lag,res,keep)
    print('%-28s LSD %5.2f dB  lag %2d  in dry silence %6.1f dB  sounding level %+5.2f dB'%(p.split('/')[-1],*best))
