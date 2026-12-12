"""The first 70 s of the recording through a rotator bank on its own tuned semitone grid; power every 2 ms."""
import sys, numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly, lfilter
sys.path.insert(0,'/home/jyrki/pajupilli/nuotintaja/trials')
import sd
src=sys.argv[1]; out=sys.argv[2]; T=float(sys.argv[3]) if len(sys.argv)>3 else 70
fs0,x=wavfile.read(src); x=x[:int(T*fs0)].astype(np.float64)/32768
x=resample_poly(x,160,147,axis=0) if fs0==44100 else x; fs=48000
m=x.mean(1)
off,conc,_,_=sd.tuning(m,fs); a4=440*2**(off/1200)
print('tuning: %+.1f cents on the semitone grid, concentration %.2f: A = %.1f Hz (or %.1f / %.1f a semitone away)'%(off,conc,a4,a4*2**(-1/12),a4*2**(1/12)))
keys=np.arange(36,109); fr=a4*2**((keys-69)/12); STEP=96; n=len(m)//STEP*STEP; t=np.arange(n)
P=np.zeros((2,len(keys),n//STEP),np.float32)
for c in range(2):
    for i,f in enumerate(fr):
        B=f*(2**(1/12)-2**(-1/12))/2*1.2; lk=2*np.pi*B/(1.02*fs)
        z=x[:n,c]*np.exp(-2j*np.pi*f/fs*t)
        for _ in range(3): z=lfilter([lk],[1,lk-1],z)
        P[c,i]=(np.abs(z)**2).reshape(-1,STEP).mean(1)
np.savez(out,P=P,keys=keys,a4=a4,step=STEP/fs)
wavfile.write(out.replace('.npz','.wav'),fs,(x*32767).astype(np.int16))
