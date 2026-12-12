import numpy as np, pickle
from scipy.io import wavfile
FS=48000; HOP=48
def load(p):
    fs,x=wavfile.read(p); x=x.astype(np.float64); return x.mean(1) if x.ndim>1 else x
def stft(x,N):
    xp=np.concatenate([np.zeros(N),x]); n=(len(xp)-N)//HOP+1          # frame i ends at sample i*HOP of x
    idx=np.arange(N)[None]+HOP*np.arange(n)[:,None]; return np.fft.rfft(xp[idx]*np.hanning(N),axis=1)
edges=40*2**(np.arange(0,27)/3.0)                                  # third octaves 40 Hz .. 16 kHz
def pool(N):
    f=np.fft.rfftfreq(N,1/FS); use=[b for b in range(26) if (edges[b]<500)==(N>1000)]
    return [(f>=edges[b])&(f<edges[b+1]) for b in use]
SETS=[(512,5,pool(512)),(4096,40,pool(4096))]                      # window, lag (ms), bands
def bands(Xs): return [np.stack([(np.abs(X[:,m])**2).sum(1) for m in ms],1) for X,(N,lag,ms) in zip(Xs,SETS)]
def stat(Ps):
    s=0
    for P,(N,lag,ms),fl,sg in zip(Ps,SETS,FLOOR,SIG):
        L=10*np.log10(P+fl); d=np.zeros_like(L); d[lag:]=L[lag:]-L[:-lag]
        z=np.maximum(d/sg-3,0); s=s+(z*z).sum(1)
    return np.sqrt(s)
bg=load('bg.wav'); bg=bg[int(2.0*FS):int(7.5*FS)]; brms=np.sqrt((bg**2).mean())
BG=[stft(bg,N) for N,_,_ in SETS]; Pb=bands(BG)
FLOOR=[1e-3*np.median(P,0) for P in Pb]; SIG=[np.ones(P.shape[1]) for P in Pb]
SIG=[ (lambda L,lag: (L[lag:]-L[:-lag]).std(0)+1e-9)(10*np.log10(P+fl),lag) for P,fl,(N,lag,ms) in zip(Pb,FLOOR,SETS)]
Sbg=stat(Pb); thr=1.2*Sbg[200:].max()
places=[int((0.4+0.55*i)*FS)//HOP*HOP for i in range(8)]
LEVELS=list(range(24,-64,-4))
def one(seg,on):
    e=np.sqrt(np.convolve(seg**2,np.ones(2400)/2400,'same')).max()
    if e<=0: return None
    NS=[stft(seg,N) for N,_,_ in SETS]; nf=NS[0].shape[0]; f0=on//HOP; res={}
    for lev in LEVELS:
        g=brms*10**(lev/20)/e; hits=0; dl=[]
        for p in places:
            a=(p-on)//HOP
            S=stat(bands([B[a:a+nf]+g*X for B,X in zip(BG,NS)]))
            w=S[f0-10:f0+100]; c=np.flatnonzero(w>thr)
            if len(c): hits+=1; dl.append(float(c[0]-10))
        res[lev]=(hits,dl)
    low=None
    for lev in LEVELS:
        if res[lev][0]>=7: low=lev
        else: break
    dl=res[min(low+8,24)][1] if low is not None else res[24][1]
    return low,(np.median(dl) if dl else np.nan),((np.percentile(dl,84)-np.percentile(dl,16))/2 if len(dl)>=4 else np.nan)
out=[]; pre=int(0.2*FS)//HOP*HOP
click=np.zeros(int(1.2*FS)); click[pre]=1.0; cb=one(click,pre)
for line in open('files.txt'):
    f,*ks=line.split(); x=load(f+'.wav')
    for i,k in enumerate(ks):
        a=int(i*3.0*FS); s=x[a:a+int(2.8*FS)]
        if len(s)<FS or np.abs(s).max()<=0: out.append((f,int(k),None)); continue
        e=np.sqrt(np.convolve(s**2,np.ones(96)/96,'same')); on=int(np.argmax(e>=0.05*e.max()))
        seg=np.concatenate([np.zeros(max(pre-on,0)),s[max(on-pre,0):on+int(1.0*FS)]])
        out.append((f,int(k),one(seg,pre),0.0))
pickle.dump((out,cb[1]),open('rank.pkl','wb')); print('click',cb,'threshold %.2f, background median %.2f'%(thr,np.median(Sbg)))
