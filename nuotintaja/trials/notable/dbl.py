import sys,numpy as np
from scipy.io import wavfile
from scipy.signal import lfilter
def partials(p,f0,t0,H=16):
    fs,x=wavfile.read(p); x=x.astype(np.float64); L=x[:,0] if x.ndim>1 else x; R=x[:,1] if x.ndim>1 else x
    a=int((t0+0.8)*fs); b=int((t0+2.8)*fs); t=np.arange(b-a)/fs; out=[]
    # refine f0 on the strongest low partials
    best=(0,f0)
    for c in np.arange(-40,41,2):
        f=f0*2**(c/1200); e=sum(abs(np.mean((L+R)[a:b]*np.exp(-2j*np.pi*f*h*t)))**2 for h in (2,3,4,5,6))
        if e>best[0]: best=(e,f)
    f0=best[1]; lk=2*np.pi*6/fs
    for h in range(1,H+1):
        z=[]
        for ch in (L,R):
            y=ch[a:b]*np.exp(-2j*np.pi*f0*h*t)
            for _ in range(3): y=lfilter([lk],[1,lk-1],y)
            z.append(y[int(0.3*fs)::480])
        env=np.sqrt(abs(z[0])**2+abs(z[1])**2); lev=20*np.log10(env.mean()+1e-12)
        mod=20*np.log10(np.percentile(env,90)/(np.percentile(env,10)+1e-12))
        pan=20*np.log10((abs(z[0]).mean()+1e-12)/(abs(z[1]).mean()+1e-12))
        out.append((lev,mod,pan))
    return np.array(out)
room=sys.argv[1]
for i,(k,name) in enumerate(((33,'A1'),(36,'C2'),(40,'E2'))):
    f0=440*2**((k-69)/12); t0=i*5.0
    print('bass',name,room)
    for n in ('d_bass','d_both'):
        P=partials('%s_%s.wav'%(n,room),f0,t0); od=P[0::2]; ev=P[1::2]
        w=lambda A,c: np.average(A[:6,c],weights=10**(A[:6,0]/20)) if c else 10*np.log10((10**(A[:6,0]/10)).mean())
        print('  %-7s levels even-odd %+5.1f dB | wobble (90-10 %%) odd %4.1f dB even %4.1f dB | left-right odd %+5.1f dB even %+5.1f dB'%(n[2:],w(ev,0)-w(od,0),w(od,1),w(ev,1),w(od,2),w(ev,2)))
