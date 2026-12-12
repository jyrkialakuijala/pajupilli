"""Every note's level and decay fitted one-sidedly: the notes' rendered pictures summed may explain the recording's
energy, but no instrument can take energy away, so overshooting the recording costs LAM times what an unexplained
joule costs (over a tolerance TOL dB, as the pictures are not exact). Per note: a gain, a decay while it is held
(dB/s) and a decay after its end (dB/s; pajupilli's ring may be longer than the recording's). Then what is left over
(the recording's positive residual) is searched for sounds still missing: harmonic rows that last, tried with the
instruments that can play them, each kept when it explains more than it costs; the whole is refitted."""
import numpy as np, torch, pickle, sys, os, multiprocessing as mp
import stems, lev
torch.set_num_threads(int(os.environ.get("OMP_NUM_THREADS","8")))
PAD=40           # frames before 0 (stems start LEAD s before their note)
REG=float(os.environ.get('REG','0'))
LAM=float(os.environ.get('LAM','6')); TOL=float(os.environ.get('TOL','2')); ROOM=os.environ.get('ROOM','church')
def recpic():
    X=stems.picture(stems.load(stems.REC)); return X
MF=float(os.environ.get('MF','4')); MT=float(os.environ.get('MT','1.5'))
def masked(X,df=4,dtf=6,dtb=1):
    """What the recording can hide: each cell's power spread to its neighbours, MF dB down a semitone, MT dB down
    a 20 ms frame later (forward masking), the larger kept. An overshoot under this is not heard as an excess."""
    Y=X.copy(); NK,T=X.shape
    for d in range(-df,df+1):
        for e in range(-dtb,dtf+1):
            if d==0 and e==0: continue
            g=10**(-(MF*abs(d)+MT*max(e,0)+3*MT*max(-e,0))/10); Z=np.zeros_like(X)
            Z[max(d,0):NK+min(d,0),max(e,0):T+min(e,0)]=X[max(-d,0):NK-max(d,0),max(-e,0):T-max(e,0)]; Y=np.maximum(Y,Z*g)
    return Y
def frameweight(X,sm=25):
    e=X.sum(0); k=np.ones(sm)/sm; es=np.convolve(e,k,'same'); return 1/(es+1e-3*np.percentile(es,95))
def stemjob(n): return stems.render(n['inst'],n['key'],round(n['dur'],2),n['vel'],ROOM)
def getstems(notes,pool):
    return pool.map(stemjob,notes)
ST=int(os.environ.get('ST','1')); SF=int(os.environ.get('SF','0'))
def smooth(P):
    """Seats, vibrato and beats make single cells wander by several dB between two renders of one note: both sides
    are compared smoothed over ST frames and +-SF semitones."""
    from scipy.ndimage import uniform_filter
    return uniform_filter(P,size=(2*SF+1,ST),mode='constant') if ST>1 or SF>0 else P
class Fit:
    def __init__(s,X,notes,S):
        X=smooth(X); S=[smooth(p) for p in S]
        s.T=X.shape[1]; s.X=torch.tensor(X,dtype=torch.float64); s.Xm=torch.tensor(masked(X)) if MF<99 else s.X; s.w=torch.tensor(frameweight(X),dtype=torch.float64)
        s.notes=notes; N=len(notes); L=max(p.shape[1] for p in S); s.L=L
        A=np.zeros((N,stems.NK,L)); s.mask=np.zeros((N,L))
        for i,p in enumerate(S): A[i,:,:p.shape[1]]=p; s.mask[i,:p.shape[1]]=1
        s.A=torch.tensor(A); s.mask=torch.tensor(s.mask)
        s.off=np.array([int(round((n['t']-stems.LEAD)/stems.DT)) for n in notes])
        s.col=torch.tensor(s.off[:,None]+PAD+np.arange(L)[None,:]).clamp(0,s.T+PAD+L-1)
        tl=np.arange(L)*stems.DT-stems.LEAD                                     # time from the note's start
        dur=np.array([n['dur'] for n in notes]); s.tin=torch.tensor(np.clip(tl[None,:],0,dur[:,None])); s.tout=torch.tensor(np.clip(tl[None,:]-dur[:,None],0,None))
    def model(s,la,k1,k2):
        d=10**(-(k1[:,None]*s.tin+k2[:,None]*s.tout)/10)*s.mask*torch.exp(la)[:,None]          # N x L
        C=(s.A*d[:,None,:]).permute(1,0,2).reshape(stems.NK,-1)
        M=torch.zeros(stems.NK,s.T+PAD+s.L,dtype=torch.float64).index_add_(1,s.col.reshape(-1),C)
        return M[:,PAD:PAD+s.T]
    def loss(s,M,X=None):
        X=s.X if X is None else X; pos=torch.relu(X-M); neg=torch.relu(M-s.Xm*10**(TOL/10))
        return ((pos+LAM*neg).sum(0)*s.w).sum()
    def scale0(s):
        z=torch.zeros(len(s.notes),dtype=torch.float64); best=None
        with torch.no_grad():
            for g in np.arange(-60,40,1.0):
                l=float(s.loss(s.model(z+g*np.log(10)/10,z+3,z+3)))
                if best is None or l<best[0]: best=(l,g)
        return best[1]
    def run(s,la0=None,iters=800,fixdecay=False,log=False):
        N=len(s.notes); g0=s.scale0() if la0 is None else 0; la=torch.tensor(la0 if la0 is not None else np.full(N,g0*np.log(10)/10),requires_grad=True)
        b1=torch.full((N,),-3.0,dtype=torch.float64,requires_grad=True); b2=torch.full((N,),-3.0,dtype=torch.float64,requires_grad=True)
        opt=torch.optim.Adam([la,b1,b2] if not fixdecay else [la],lr=0.05)
        for it in range(iters):
            k1=torch.nn.functional.softplus(b1)*10; k2=torch.nn.functional.softplus(b2)*10      # dB/s, >= 0
            M=s.model(la,k1,k2); l=s.loss(M)+REG*((la-la.mean())**2).sum(); opt.zero_grad(); l.backward(); opt.step()
            if log and it%100==0: print('   iter %d loss %.2f'%(it,float(l)),flush=True)
        with torch.no_grad():
            k1=torch.nn.functional.softplus(b1)*10; k2=torch.nn.functional.softplus(b2)*10; M=s.model(la,k1,k2)
        s.la,s.k1,s.k2,s.M=la.detach().numpy(),k1.numpy(),k2.numpy(),M.numpy(); s.l=float(s.loss(M)); return s
def base(X): return float(((torch.tensor(X).sum(0))*torch.tensor(frameweight(X))).sum())
def explained(fit,X): return 1-fit.l/base(X)
def overshoot(fit,X):
    """The share of the model's energy that lies over the recording (frame-weighted)."""
    w=frameweight(X); return float((np.maximum(fit.M-X,0).sum(0)*w).sum()/((fit.M.sum(0)*w).sum()))
