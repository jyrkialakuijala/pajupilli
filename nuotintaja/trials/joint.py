"""Notes and room solved together. Heard power spectrogram (rotator channels, 10 ms) =
  room kernel per band (1 at 0, a few free early taps, an exponential tail)  *  sum of notes' templates x activations.
Usage: joint.py SPEC.npz KEY(D0|W) room(0|1)"""
import sys, numpy as np, torch
torch.manual_seed(0); torch.set_num_threads(16)
z=np.load(sys.argv[1]); fr=z['fr']; V=z[sys.argv[2]].astype(np.float64); room=int(sys.argv[3])
V=V[:,:V.shape[1]//2*2].reshape(len(fr),-1,2).mean(2); V=V/V.max(); F,T=V.shape; dt=0.01; fs=48000
keys=np.arange(21,109); f0=fr[np.argmin(abs(fr-440))]*2**((keys-69)/12); N=len(keys); H=16
lk=2*np.pi*fr*(2**(1/36)-2**(-1/36))/(1.02*fs)
# each partial's picture in the channels (three one-poles)
R=np.zeros((N,H,F),np.float32)
for n in range(N):
    for h in range(H):
        fp=f0[n]*(h+1)
        if fp<fr[-1]*1.02: R[n,h]=1/(1+(2*np.pi*(fp-fr)/fs/lk)**2)**3
R=torch.tensor(R); Vt=torch.tensor(V,dtype=torch.float32)
sp=torch.nn.functional.softplus
u=torch.nn.Parameter(torch.tensor(-0.7*np.arange(H),dtype=torch.float32)); NE=14
env=torch.nn.Parameter(torch.zeros(NE)); dev=torch.nn.Parameter(torch.zeros(N,H))
pf=np.log2(np.clip(f0[:,None]*(np.arange(H)+1)[None],fr[0],fr[-1])/fr[0])/np.log2(fr[-1]/fr[0])*(NE-1)
pi_=torch.tensor(np.clip(np.floor(pf),0,NE-2),dtype=torch.long); pw=torch.tensor(pf,dtype=torch.float32)-pi_
def gw(): return u[None]+env[pi_]*(1-pw)+env[pi_+1]*pw+dev
a=torch.nn.Parameter(torch.full((N,T),-6.0))                                                     # activations
NB=10; Kt=250; E=12
band=torch.tensor(np.clip((np.log2(fr/fr[0])/np.log2(fr[-1]/fr[0])*(NB-1)),0,NB-1),dtype=torch.float32)
bi=band.floor().long().clamp(max=NB-2); bw=(band-bi)[:,None]
early=torch.nn.Parameter(torch.full((NB,E),-5.0)); TL=float(sys.argv[5]) if len(sys.argv)>5 else -4.0
tl=torch.nn.Parameter(torch.full((NB,),TL)); tr=torch.nn.Parameter(torch.full((NB,),np.log(33.0)))
noise=torch.nn.Parameter(torch.tensor(-12.0))
kk=torch.arange(Kt,dtype=torch.float32)
def kernel():
    rate=torch.exp(tr)[:,None]                                  # dB/s
    tail=sp(tl)[:,None]*10**(-rate*kk[None]*dt/10); tail=tail*(kk[None]>=1)
    k=tail.clone(); k[:,1:E+1]=k[:,1:E+1]+sp(early); k[:,0]=1.0
    return k[bi]*(1-bw)+k[bi+1]*bw                              # F,Kt
def model():
    A=sp(a); Tm=torch.einsum('nh,nhf->nf',torch.exp(gw()),R)       # N,F
    S=Tm.T@A                                                    # F,T
    if room:
        k=kernel(); Sp=torch.nn.functional.pad(S[None],(Kt-1,0))
        S=torch.nn.functional.conv1d(Sp,k.flip(1)[:,None,:],groups=F)[0]
    return S+torch.exp(noise),A,Tm
ps=[u,env,dev,a,noise]+([early,tl,tr] if room else [])
SPW=float(sys.argv[4]) if len(sys.argv)>4 else 3e-4
opt=torch.optim.Adam(ps,lr=0.05); p=0.3
for it in range(1500):
    opt.zero_grad(); S,A,Tm=model()
    loss=((S+1e-9)**p-(Vt+1e-9)**p).pow(2).mean()+SPW*(A*Tm.sum(1)[:,None]+1e-9).pow(0.5).mean()+0.01*dev.pow(2).mean()
    loss.backward(); opt.step()
with torch.no_grad():
    S,A,Tm=model(); act=(A*Tm.sum(1)[:,None]).numpy(); fit=((S+1e-9)**p-(Vt+1e-9)**p).pow(2).mean().item()
    if room:
        k=kernel().numpy(); 
        for f in (110,440,1760,7040):
            i=np.argmin(abs(fr-f)); b=int(round(band[i].item()))
            print('  %5d Hz: RT60 %.2f s, reverberation/direct %+.1f dB, early %+.1f dB'%(f,60/np.exp(tr[b].item()),10*np.log10(k[i,E+1:].sum()+1e-12),10*np.log10(k[i,1:E+1].sum()+1e-12)))
# the truth (mk.py), 0.5 s a beat
fl=[(0,.5,72),(1,.5,76),(2,.25,79),(2.5,1,84),(4,.5,77),(4.5,.5,74),(5,1.5,72)]
pn=[(0,.3,48),(0,.3,55),(0,.3,64),(1,.3,53),(1,.3,57),(1,.3,65),(2,1.5,43),(2,1.5,59),(2,1.5,62),(4,.3,48),(4.5,.3,52),(5,1.5,48),(5,1.5,55),(5,1.5,64)]
wb=[0,1,2,2.5,4,4.5,5,6.5]; wt=[0.01,0.50,1.01,1.30,2.08,2.37,2.67,3.50]
truth=[(np.interp(s,wb,wt),np.interp(s+d,wb,wt),k) for s,d,k in fl+pn]
def notes(th):
    out=[]; on=act>th*act.max()
    for n in range(N):
        r=on[n]; j=0
        while j<T:
            if r[j]:
                e=j
                while e<T and (r[e] or (e+3<T and r[e:e+4].any())): e+=1
                if e-j>=4: out.append((j*dt,e*dt,keys[n]))
                j=e
            else: j+=1
    return out
best=None
for th in 10**(-np.arange(8,40,2)/10.0):
    est=notes(th)
    for lag in np.arange(-0.04,0.06,0.01):
        used=set(); hit=0; derr=[]
        for s,e,k in truth:
            for i,(s2,e2,k2) in enumerate(est):
                if i not in used and k2==k and abs(s2-lag-s)<0.07: used.add(i); hit+=1; derr.append((e2-s2)-(e-s)); break
        pr=hit/max(len(est),1); rc=hit/len(truth); f1=2*pr*rc/max(pr+rc,1e-9)
        # frames
        roll=np.zeros((N,T),bool); er=np.zeros((N,T),bool)
        for s,e,k in truth: roll[k-21,int((s+lag)/dt):int((e+lag)/dt)]=1
        for s,e,k in est: er[k-21,int(s/dt):int(e/dt)]=1
        tp=(roll&er).sum(); ff=2*tp/max(roll.sum()+er.sum(),1)
        sc=f1+ff
        if best is None or sc>best[0]: best=(sc,th,lag,f1,pr,rc,ff,np.median(np.abs(derr)) if derr else 9,len(est))
if len(sys.argv)>6: print(sorted((round(float(s_),2),round(float(e_-s_),2),int(k_)) for s_,e_,k_ in notes(best[1])))
print('%s %s room=%d: fit %.5f | threshold %.0f dB lag %.2f s | notes F1 %.2f (precision %.2f recall %.2f, %d found of 21) | frames F1 %.2f | length error median %.0f ms'%(sys.argv[1],sys.argv[2],room,fit,10*np.log10(best[1]),best[2],best[3],best[4],best[5],best[8],best[6],best[7]*1000))
