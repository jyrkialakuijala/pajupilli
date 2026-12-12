"""Balancing every instrument against the recording with the one-sided cost: each part rendered alone (its own
context kept: voices, joins, seats), all through the recording's fixed chain curve, as smoothed semitone pictures.
Per part a gain over time (a gain per SEG s segment, pulled to the part's own), fitted so that explained energy
counts 1 and energy over the (masked) recording LAM. The gains go into the notes' velocities through the
calibration rows, the parts are rendered again, and so on until the gains settle."""
import numpy as np, pickle, os, sys, subprocess, torch, multiprocessing as mp
from scipy.io import wavfile
from scipy.signal import resample_poly, fftconvolve
import stems, onefit, toxml2, lev, of_apply, zcmp, chain
W='/home/jyrki/claude-tmp/claude-1000/s/366356311852/scratchpad/all/bal2/'; os.makedirs(W,exist_ok=True)
STR=('violin','viola','cello','contrabass'); LAMS=float(os.environ.get('LAMS','1.5')); LAMW=float(os.environ.get('LAMW','8'))
SEG=float(os.environ.get('SEG','2.0')); RS=float(os.environ.get('RS','0.5')); ROOM='church'
def render(notes,name):
    toxml2.write(notes,W+name+'.musicxml',tscale=stems.TUNE/440)
    subprocess.run(['./pajupilli','-play',W+name+'.musicxml','-room',ROOM,'-o',W+name+'_t.wav'],env=dict(os.environ,**stems.LIT),capture_output=True,cwd='/home/jyrki/pajupilli')
    fs,x=wavfile.read(W+name+'_t.wav'); x=x.astype(np.float64)/(32768 if x.dtype==np.int16 else 1); x=x.mean(1) if x.ndim>1 else x
    y=fftconvolve(resample_poly(x,880,int(round(stems.TUNE*2))),stems.chainfilter(),'same'); os.remove(W+name+'_t.wav')
    n=int(22*stems.FS)+48000*0; y=np.concatenate([y,np.zeros(max(0,len(y)))]); return y
def partjob(a):
    notes,name=a; return name,render(notes,name)
def parts(notes): return sorted({n['inst'] for n in notes})
def fitgains(X,PP,names,log=print):
    T=X.shape[1]; nseg=int(np.ceil(T*stems.DT/SEG)); seg=np.minimum((np.arange(T)*stems.DT/SEG).astype(int),nseg-1)
    Xs=torch.tensor(onefit.smooth(X)); Xm=torch.tensor(onefit.masked(onefit.smooth(X))); w=torch.tensor(onefit.frameweight(onefit.smooth(X)))
    P=torch.tensor(np.stack([onefit.smooth(p) for p in PP]))                       # parts x keys x frames
    S=torch.tensor(np.eye(nseg)[seg].T)                                              # segments x frames
    gp=torch.zeros(len(names),dtype=torch.float64,requires_grad=True); gs=torch.zeros(len(names),nseg,dtype=torch.float64,requires_grad=True)
    with torch.no_grad():                                                            # a common start: the best single gain
        best=None
        for g in np.arange(-40,40,0.5):
            M=(P*10**(g/10)).sum(0); l=float(((torch.relu(Xs-M)+onefit.LAM*torch.relu(M-Xm*10**(onefit.TOL/10))).sum(0)*w).sum())
            if best is None or l<best[0]: best=(l,g)
        gp+=best[1]*np.log(10)/10
    lam=torch.tensor([LAMS if n in STR else LAMW for n in names],dtype=torch.float64)
    opt=torch.optim.Adam([gp,gs],lr=0.03)
    for it in range(1500):
        G=torch.exp(gp[:,None]+gs)@S                                                 # parts x frames
        C=P*G[:,None,:]; M=C.sum(0); over=torch.relu(M-Xm*10**(onefit.TOL/10)); lamc=(C*lam[:,None,None]).sum(0)/(M+1e-12)
        l=((torch.relu(Xs-M)+lamc*over).sum(0)*w).sum()+RS*(gs**2).sum()
        opt.zero_grad(); l.backward(); opt.step()
    base=float((Xs.sum(0)*w).sum()); ex=1-float(l)/base
    return 10*gp.detach().numpy()/np.log(10),10*gs.detach().numpy()/np.log(10),seg,ex
def apply(notes,names,gp,gs,step=1.0):
    """The chain sets the whole level, so one offset is free: it is chosen so that the wanted changes fit the
    instruments' ranges best (a note wanted over its ff takes the others down with it), weighted by the notes'
    energy after the change."""
    d=[]; lo=[]; hi=[]; e=[]
    for n in notes:
        p=names.index(n['inst']); s=min(int(n['t']/SEG),gs.shape[1]-1); d.append(step*(gp[p]+gs[p,s]))
        r=lev.calrow(n['inst'],n['key']); c=of_apply.curlevel(n['inst'],n['key'],n['vel']); lo.append(r.min()-c); hi.append(r.max()-c); e.append(c)
    d,lo,hi,e=map(np.array,(d,lo,hi,e)); best=None
    for off in np.arange(-40,40,0.25):
        want=d-off; got=np.clip(want,lo,hi); wgt=10**((e+got)/10); cost=(wgt*(want-got)**2).sum()/wgt.sum()
        if best is None or cost<best[0]: best=(cost,off)
    off=best[1]; out=[]
    for n,x in zip(notes,d-off):
        m=dict(n); m['vel']=float(np.clip(lev.vel(n['inst'],n['key'],of_apply.curlevel(n['inst'],n['key'],n['vel'])+x),5,127)); out.append(m)
    print('   offset %.1f dB; notes wanted beyond their range: %d over, %d under'%(off,int(((d-off)>hi+0.5).sum()),int(((d-off)<lo-0.5).sum())),flush=True)
    return out
def energy_shares(PP,names):
    e=np.array([p.sum() for p in PP]); return {n:round(float(10*np.log10(x/e.sum())),1) for n,x in zip(names,e)}
if __name__=='__main__':
    notes=pickle.load(open(sys.argv[1],'rb')); tag=sys.argv[2]; rounds=int(sys.argv[3]) if len(sys.argv)>3 else 4
    X=stems.picture(stems.load(stems.REC)); names=parts(notes); rec=zcmp.load(stems.REC)
    for it in range(rounds+1):
        with mp.get_context('fork').Pool(len(names)) as p: R=dict(zip(names,[y for _,y in p.map(partjob,[([n for n in notes if n['inst']==i],'%s_%d_%s'%(tag,it,i)) for i in names])]))
        L=len(rec); ys=[np.concatenate([R[i],np.zeros(max(0,L-len(R[i])))])[:L] for i in names]; PP=[stems.picture(y)[:,:X.shape[1]] for y in ys]
        full=sum(ys); y,_=chain.apply(rec,full); z=zcmp.dist(rec,y)
        wavfile.write(W+'%s_%d_mix.wav'%(tag,it),48000,np.stack([y,y],1).astype(np.float32))
        print('round %d: Zimtohrli %.5f (parts summed); part energy shares dB: %s'%(it,z,energy_shares(PP,names)),flush=True)
        pickle.dump(notes,open(W+'%s_%d.notes.pkl'%(tag,it),'wb'))
        if it==rounds: break
        gp,gs,seg,ex=fitgains(X,PP,names)
        print('   explained %.3f; part gains dB (median removed): %s'%(ex,{n:round(float(g-np.median(gp)),1) for n,g in zip(names,gp)}),flush=True)
        notes=apply(notes,names,gp,gs)
