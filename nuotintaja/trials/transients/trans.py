import numpy as np
from scipy.io import wavfile
from scipy.signal import stft, butter, sosfiltfilt
ins=[l.split() for l in open('list.txt')]
e=40*2**(np.arange(0,4*106+1)/48.0); P={}; F={}
for n,p,ks,d in ins:
    fs,x=wavfile.read(n+'.wav'); x=x.astype(np.float64); x=x.mean(1) if x.ndim>1 else x
    f,t,X=stft(x,fs,nperseg=1024,noverlap=1024-240); M=np.abs(X)
    B=np.array([M[(f>=e[i])&(f<e[i+1])].sum(0) if ((f>=e[i])&(f<e[i+1])).any() else np.zeros(M.shape[1]) for i in range(len(e)-1)])
    for i,k in enumerate(ks.split(',')):
        a=int(i*3.0*fs); seg=x[a:a+int(2.5*fs)]
        if abs(seg).max()<=0: continue
        hp=sosfiltfilt(butter(4,2000,'hp',fs=fs,output='sos'),seg)
        eh=np.sqrt(np.convolve(hp**2,np.ones(96)/96,'same')); pk=eh.max(); ip=int(np.argmax(eh>=0.9*pk)); i1=int(np.argmax(eh>=0.1*pk))
        rise=(ip-i1)/fs*1000
        env=np.sqrt(np.convolve(seg**2,np.ones(1920)/1920,'same')); p2=env.max(); j=int(np.argmax(env)); lo=np.flatnonzero(env[j:]<0.1*p2); fall=(lo[0]/fs*1000) if len(lo) else 2500
        share=10*np.log10((hp**2).sum()/(seg**2).sum()+1e-12); F.setdefault(n+'#',[]).append(share)
        on=(a+i1)//240; P[(n,int(k))]=B[:,on:on+60]            # 0.3 s from the start
        F.setdefault(n,[]).append((rise,fall))
def cos(a,b):
    m=min(a.shape[1],b.shape[1]); a=a[:,:m].ravel(); b=b[:,:m].ravel(); return a@b/np.sqrt((a@a)*(b@b)+1e-30)
unp={n for n,p,ks,d in ins if p=='-1'}; rows=[]
for n,p,ks,d in ins:
    best=[]
    for k in [int(k) for k in ks.split(',')]:
        if (n,k) not in P: continue
        o=[(cos(P[(n,k)],P[q]),q[0]) for q in P if q[0]!=n and (q[1]==k or n in unp)]
        if o: best.append(max(o))
    r,fl=np.median(F[n],0)
    rows.append((r,n,np.mean(F[n+'#']),np.mean([b[0] for b in best]) if best else float('nan'),max(best)[1] if best else '-',fl))
print('%-15s %10s %9s %10s %9s %-14s'%('instrument','rise >2kHz','>2k share','to -20 dB','likeness','nearest'))
for r in sorted(rows): print('%-15s %7.1f ms %6.1f dB %7.0f ms %9.2f %-14s'%(r[1],r[0],r[2],r[5],r[3],r[4]))
