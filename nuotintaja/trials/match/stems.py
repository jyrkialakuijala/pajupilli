"""One note alone, rendered by pajupilli as the full score would play it (section strings, the room, A=455 by
resampling), through the recording's chain (the fixed tone curve from the full render), as a picture: semitone
bands' power in 20 ms frames. The note starts at LEAD s in its stem."""
import numpy as np, os, subprocess, hashlib, pickle
from scipy.io import wavfile
from scipy.signal import resample_poly, stft, firwin2, fftconvolve
import toxml2, chain
FS=48000; HOP=960; DT=HOP/FS; LEAD=0.5; TUNE=455.0
KEYS=np.arange(24,121); NK=len(KEYS)
DIR='/home/jyrki/claude-tmp/claude-1000/s/366356311852/scratchpad/all/stems/'; os.makedirs(DIR,exist_ok=True)
REC='/home/jyrki/pajupilli/listen/1209-nuotintaja-mozart40_22s-recording.wav'
def fc(k): return TUNE*2**((k-69)/12)
_W=None
def _weights():
    """Each semitone band a triangle over the bins between its neighbours' centres, from an STFT whose window is long
    enough to part semitones in that octave (8192 under 260 Hz, 4096 under 1 kHz, 2048 above)."""
    global _W
    if _W is None:
        _W=[]
        for n in (8192,4096,2048):
            f=np.arange(n//2+1)*FS/n; W=np.zeros((NK,len(f)))
            for j,k in enumerate(KEYS):
                lo,c,hi=fc(k-1),fc(k),fc(k+1); W[j]=np.clip(np.minimum((f-lo)/(c-lo),(hi-f)/(hi-c)),0,None)
            _W.append((n,W))
    return _W
def picture(x):
    out=np.zeros((NK,len(x)//HOP+1))
    for (n,W),(lo,hi) in zip(_weights(),((0,260),(260,1000),(1000,1e9))):
        _,_,Z=stft(x,FS,nperseg=n,noverlap=n-HOP,boundary='even',padded=True); P=np.abs(Z)**2*n
        sel=(fc(KEYS)>=lo)&(fc(KEYS)<hi); m=min(P.shape[1],out.shape[1]); out[sel,:m]=(W[sel]@P)[:,:m]
    return out
def load(p):
    fs,x=wavfile.read(p); x=x.astype(np.float64)/(32768 if x.dtype==np.int16 else 1); x=x.mean(1) if x.ndim>1 else x
    return resample_poly(x,160,147) if fs==44100 else x
_H=None
LIT=dict(PJ_RUBATO='0',PJ_SOLO_STRINGS='section',PJ_DIRECTOR='0',PJ_LINES='0',PJ_PLAY_VELMEDIAN='127')   # a lone loud note keeps its velocity
def chainfilter():
    """The chain's tone curve, once, from the best full render (F_church_section) against the recording."""
    global _H
    if _H is None:
        a=load(REC); b=load('sym/F_church_section.wav'); b=np.concatenate([b,np.zeros(max(0,len(a)-len(b)))])[:len(a)]
        g=10*np.log10(chain.bands(a)/chain.bands(b)); g-=np.median(g); g=np.clip(g,-40,40); c=np.sqrt(chain.EDGES[:-1]*chain.EDGES[1:])
        fr=np.concatenate([[0],c,[24000]]); gg=np.concatenate([[g[0]],g,[g[-1]]]); _H=firwin2(4095,fr/24000,10**(gg/20))
    return _H
def render(inst,key,dur,vel,room='church',tail=3.0):
    """The note's stem as a picture (NK x frames), cached."""
    tag=('M_' if int(round(vel))>96 else 'L_')+'%s_%d_%.2f_%d_%s'%(inst,key,dur,int(round(vel)),room); f=DIR+tag+'.npy'   # over 96 the old stems were scaled down
    if os.path.exists(f): return np.load(f)
    tune=TUNE/440; n=[dict(t=LEAD,dur=dur,key=key,inst=inst,vel=vel),dict(t=LEAD+dur+tail,dur=0.05,key=key,inst=inst,vel=1)]
    toxml2.write(n[:1],DIR+tag+'_%d.musicxml'%os.getpid(),tscale=tune)
    subprocess.run(['./pajupilli','-play',DIR+tag+'_%d.musicxml'%os.getpid(),'-room',room,'-o',DIR+tag+'_%d.wav'%os.getpid()],env=dict(os.environ,**LIT),capture_output=True,cwd='/home/jyrki/pajupilli')
    fs,x=wavfile.read(DIR+tag+'_%d.wav'%os.getpid()); x=x.astype(np.float64)/(32768 if x.dtype==np.int16 else 1); x=x.mean(1) if x.ndim>1 else x
    y=resample_poly(x,880,int(round(TUNE*2))); y=fftconvolve(y,chainfilter(),'same')
    need=int((LEAD+dur+tail)*FS); y=np.concatenate([y,np.zeros(max(0,need-len(y)))])[:need]
    P=picture(y).astype(np.float32); np.save(f+'.%d.npy'%os.getpid(),P); os.replace(f+'.%d.npy'%os.getpid(),f); os.remove(DIR+tag+'_%d.musicxml'%os.getpid()); os.remove(DIR+tag+'_%d.wav'%os.getpid()); return P
