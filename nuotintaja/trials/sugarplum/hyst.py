"""Hysteresis: what is surely the celesta (a strict pass) teaches its profile (where it sits between the
channels, how it rings); a loose pass then accepts weaker strikes only where they fit that profile."""
import numpy as np, sys
from scipy.io import wavfile
from scipy.signal import lfilter
fs,x2=wavfile.read('spf.wav'); x2=x2.astype(np.float64)/32768; a4=float(np.load('spf.npz')['a4'])
T0,T1=9.0,18.5; x2=x2[int(T0*fs):int(T1*fs)]; keys=np.arange(70,101); STEP=96; n=len(x2)//STEP*STEP; t=np.arange(n)
def bank(x):
    Z=[]
    for k in keys:
        f=a4*2**((k-69)/12); B=f*(2**(1/12)-2**(-1/12))/2*1.2; lk=2*np.pi*B/(1.02*fs)
        z=x[:n]*np.exp(-2j*np.pi*f/fs*t)
        for _ in range(3): z=lfilter([lk],[1,lk-1],z)
        Z.append(z[STEP//2::STEP])
    return np.array(Z)
ZL,ZR=bank(x2[:,0]),bank(x2[:,1]); Z=(ZL+ZR)/2; dt=STEP/fs; A=np.abs(Z)
pred=Z[:,1:-1]*np.exp(1j*np.angle(Z[:,1:-1]*np.conj(Z[:,:-2]))); D=np.zeros_like(A); D[:,2:]=np.abs(Z[:,2:]-pred)
w=4; S=np.apply_along_axis(lambda r: np.convolve(r**2,np.ones(w),'same'),1,D); top=(A**2).max(); pre=int(0.12/dt)
def cands(RATIO):
    ev=[]
    for i in range(len(keys)):
        s=S[i]; tt=pre+4
        while tt<len(s)-50:
            base=np.median(s[tt-pre-4:tt-4])+1e-12*top; r=10*np.log10(s[tt]/base)
            if r>RATIO and s[tt]==s[tt-3:tt+4].max():
                j=tt+int(np.argmax(A[i,tt:tt+25])); lev=10*np.log10(A[i,j]**2/top+1e-12)
                ring=10*np.log10((A[i,j+20:j+45]**2).mean()/top+1e-12)
                pan=10*np.log10(((np.abs(ZL[i,j:j+15])**2).mean()+1e-15)/((np.abs(ZR[i,j:j+15])**2).mean()+1e-15))
                peak=all(A[i,j]>=A[min(max(i+d,0),len(keys)-1),j] for d in (-1,1))
                if lev>-40 and ring>-30 and ring>lev-12 and peak: ev.append(dict(t=T0+tt*dt,k=int(keys[i]),r=r,lev=lev,ring=ring,pan=pan)); tt+=int(0.07/dt); continue
            tt+=1
    return ev
def dedupe(ev,gap):
    ev=sorted(ev,key=lambda e:e['t']); out=[]; last={}
    for e in ev:
        if e['k'] in last and e['t']-last[e['k']]<gap: continue
        last[e['k']]=e['t']; out.append(e)
    return out
et=[9.62,9.90,10.07,10.79,11.35,11.93,12.51,12.77,13.05,13.65,13.93,14.22,14.79,15.07,15.37,15.93,16.21,16.49,16.74,17.04]
ek=[90,87,90,89,86,87,85,85,85,84,84,84,83,83,83,82,87,83,87,82]
def score(ev,name):
    hit=sum(any(e['k']==k and abs(e['t']-tt)<0.07 for e in ev) for tt,k in zip(et,ek))
    mel=[e for e in ev if e['k']>=80 and e['t']<17.2]; extra=sum(not any(e['k']==k and abs(e['t']-tt)<0.07 for tt,k in zip(et,ek)) for e in mel)
    print('%-44s melody notes found %2d of 20; other notes reported in the melody\'s register %2d; all notes %d'%(name,hit,extra,len(ev)))
strict=dedupe(cands(12),0.15); loose=dedupe(cands(3),0.15)
score(strict,'strict alone (12 dB)'); score(loose,'loose alone (3 dB)')
pm=np.median([e['pan'] for e in strict]); ps=1.48*np.median([abs(e['pan']-pm) for e in strict])
rg=np.median([e['ring']-e['lev'] for e in strict]); klo,khi=min(e['k'] for e in strict),max(e['k'] for e in strict)
print('profile from %d sure notes: left over right %+.1f dB (spread %.1f), rings %.1f dB under its peak, keys %d..%d'%(len(strict),pm,ps,rg,klo,khi))
for width in (1.5,2.5):
    fit=[e for e in loose if e['r']>=12 or (abs(e['pan']-pm)<width*ps+1.0 and e['ring']-e['lev']>rg-5 and klo-2<=e['k']<=khi+2)]
    score(fit,'loose where it fits the profile (%.1f spreads)'%width)
import pickle; pickle.dump(fit,open('hyst.pkl','wb'))
# hysteresis in time: the sure strikes set a pulse; weaker strikes are taken only on it
ts=np.array(sorted({round(e['t'],3) for e in strict})); best=(0,0,0)
for per in np.arange(0.20,0.40,0.0005):
    c=np.exp(2j*np.pi*ts/per).mean()
    if abs(c)>best[0]: best=(abs(c),per,np.angle(c)/(2*np.pi)*per)
_,per,ph=best
def off(tt): d=(tt-ph)%per; return min(d,per-d)
print('pulse from the sure strikes: %.1f ms a step (sharpness %.2f)'%(per*1000,best[0]))
for tol in (0.03,0.045):
    g=[e for e in loose if e['r']>=12 or off(e['t'])<tol]
    score(g,'loose on the pulse (within %.0f ms)'%(tol*1000))
    g2=[e for e in g if e['r']>=12 or e['r']>=6]
    score(g2,'  and at least 6 dB')
