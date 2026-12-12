"""Celesta register (C5..E7): each channel's phasor predicted from its last two steps; a strike is where the
prediction fails (a new sinusoid of its own phase arrives), whether the channel was silent or still ringing."""
import numpy as np, sys, pickle
from scipy.io import wavfile
from scipy.signal import lfilter
fs,x=wavfile.read('spf.wav'); x=x.astype(np.float64).mean(1)/32768; a4=float(np.load('spf.npz')['a4'])
T0,T1=float(sys.argv[1]),float(sys.argv[2]); x=x[int(T0*fs):int(T1*fs)]
keys=np.arange(70,101); STEP=96; n=len(x)//STEP*STEP; t=np.arange(n); Z=[]
for k in keys:
    f=a4*2**((k-69)/12); B=f*(2**(1/12)-2**(-1/12))/2*1.2; lk=2*np.pi*B/(1.02*fs)
    z=x[:n]*np.exp(-2j*np.pi*f/fs*t)
    for _ in range(3): z=lfilter([lk],[1,lk-1],z)
    Z.append(z[STEP//2::STEP])
Z=np.array(Z); dt=STEP/fs; A=np.abs(Z)
pred=Z[:,1:-1]*np.exp(1j*np.angle(Z[:,1:-1]*np.conj(Z[:,:-2]))); D=np.zeros_like(A); D[:,2:]=np.abs(Z[:,2:]-pred)
w=4; S=np.apply_along_axis(lambda r: np.convolve(r**2,np.ones(w),'same'),1,D)       # innovation energy over 8 ms
top=(A**2).max(); pre=int(0.12/dt); ev=[]
RING=float(sys.argv[6]) if len(sys.argv)>6 else -32.0; RATIO=float(sys.argv[3]) if len(sys.argv)>3 else 12.0; FLOOR=float(sys.argv[4]) if len(sys.argv)>4 else -40
for i in range(len(keys)):
    s=S[i]; tt=pre+4
    while tt<len(s)-40:
        base=np.median(s[tt-pre-4:tt-4])+1e-12*top
        if 10*np.log10(s[tt]/base)>RATIO and s[tt]==s[tt-3:tt+4].max():
            lev=10*np.log10((A[i,tt:tt+25]**2).max()/top+1e-12)
            # the innovation must be large against what already rings (not the flutter of a held tone)
            rel=10*np.log10(s[tt]/((A[i,tt-6:tt-2]**2).mean()*w+1e-12*top))
            if lev>FLOOR and rel>-12:
                j=tt+int(np.argmax(A[i,tt:tt+25])); ev.append([T0+tt*dt,int(keys[i]),lev,rel,i,j]); tt+=int(0.07/dt); continue
        tt+=1
def rings(e):
    i,j=e[4],e[5]; later=(A[i,j+20:j+45]**2).mean(); return 10*np.log10(later/top+1e-12)
ev=[e+[rings(e)] for e in ev if all(A[e[4],e[5]]>=A[min(max(e[4]+d,0),len(keys)-1),e[5]] for d in (-1,1))]
ev=[e for e in ev if e[6]>RING and e[6]>e[2]-12]
ev.sort(); groups=[]
for e in ev:
    if groups and e[0]-groups[-1][0][0]<0.05: groups[-1].append(e)
    else: groups.append([e])
out=[]
for g in groups:
    ks={e[1]:e for e in g}
    keep=[e for k,e in ks.items() if not any((k-d) in ks and ks[k-d][2]>e[2]-3 for d in (12,19,24,28,31))]
    if keep: out.append((g[0][0],sorted(keep,key=lambda e:-e[1])))
pickle.dump(out,open('cel.pkl','wb'))
NAMES='C C# D D# E F F# G G# A A# B'.split(); nm=lambda k:'%s%d'%(NAMES[k%12],k//12-1)
# the tune as known (sounding, the recording a semitone under E minor): top notes
exp=[90,87,90,89,86,87,85,85,85,84,84,84,83,83,83,82,87,83,87,82]
tops=[(t,max(ks,key=lambda e:e[1])[1]) for t,ks in out]
# longest common subsequence
m,n2=len(exp),len(tops); Lc=[[0]*(n2+1) for _ in range(m+1)]
for i in range(m):
    for j in range(n2): Lc[i+1][j+1]=Lc[i][j]+1 if exp[i]==tops[j][1] else max(Lc[i][j+1],Lc[i+1][j])
print('events %d; of the tune\'s 20 notes matched in order: %d'%(len(out),Lc[m][n2]))
if len(sys.argv)>5 and sys.argv[5]=='show':
    for t,ks in out: print('%6.2f '%t+' '.join('%s(%.0f,%.0f)'%(nm(e[1]),e[2],e[3]) for e in ks))
