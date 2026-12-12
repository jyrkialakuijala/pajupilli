"""The recording's chain (microphones, the copy, its coding), first form: one smooth gain curve over third octaves,
the recording's long-term spectrum over the render's, applied to the render before Zimtohrli compares them."""
import numpy as np
from scipy.signal import welch, firwin2, fftconvolve
EDGES=np.array([25*2**(i/3) for i in range(0,31)])
def bands(x):
    f,P=welch(x,48000,nperseg=16384); return np.array([P[(f>=lo)&(f<hi)].sum()+1e-30 for lo,hi in zip(EDGES[:-1],EDGES[1:])])
def apply(a,b,limit=40.0):
    g=10*np.log10(bands(a)/bands(b)); g-=np.median(g); g=np.clip(g,-limit,limit); c=np.sqrt(EDGES[:-1]*EDGES[1:])
    fr=np.concatenate([[0],c,[24000]]); gg=np.concatenate([[g[0]],g,[g[-1]]]); h=firwin2(4095,fr/24000,10**(gg/20))
    y=fftconvolve(b,h,'same'); return y*np.sqrt((a**2).mean()/(y**2).mean()),g
