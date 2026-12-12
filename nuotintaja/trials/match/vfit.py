"""Loss variants for the one-sided level fit (LOSS env):
E    energy, one-sided (onefit's own)
EDB  energy errors weighted per cell by the cell's dB above the floor over its energy: loud regions get more budget
DB   dB errors, asymmetric (overshoot LAM x), weighted by dB above the floor ^ LP
MIX  E + ALPHA * DB, each normalised by its value at the start
RIS  reverse Itakura-Saito d(M|Xm): scale-free, overshoot grows with the ratio, shortfall with its log; dB weights
MAX  E on max-pooled pictures (spectral maxima over +-1 semitone, 5 frames)
INV  no gradient: each note's gain moved by the dominance-weighted mean log ratio of recording to model over its cells
     (dB weights), overshoot ratios counted LAM x; a real inverse iterated to a fixed point."""
import numpy as np, torch, os, onefit, stems
LOSS=os.environ.get('LOSS','E'); LP=float(os.environ.get('LP','1')); ALPHA=float(os.environ.get('ALPHA','1')); FLOORDB=float(os.environ.get('FLOORDB','60'))
LAM=onefit.LAM; TOL=onefit.TOL
def db(x): return 10*torch.log10(x)
class VFit(onefit.Fit):
    def __init__(s,X,notes,S):
        super().__init__(X,notes,S)
        s.fl=float(torch.quantile(s.X.max(0).values,0.95))*10**(-FLOORDB/10)
        Xd=db(s.X+s.fl); s.Xd=Xd; s.Xmd=db(s.Xm*10**(TOL/10)+s.fl)
        a=torch.relu(Xd-db(torch.tensor(s.fl)))/FLOORDB                  # 0..~1: dB above the floor
        s.wdb=a**LP; s.wdb=s.wdb/s.wdb.sum()
        s.wedb=s.wdb/(s.X+s.fl); s.wedb=s.wedb/(s.wedb*s.X).sum()          # energy error x dB/energy
        if LOSS=='MAX':
            import torch.nn.functional as F
            s.pool=lambda P: F.max_pool2d(P[None,None],(3,5),stride=1,padding=(1,2))[0,0]
            s.Xp=s.pool(s.X); s.Xmp=s.pool(s.Xm)
        s.n0=None
    def eloss(s,M,X,Xm,w): return ((torch.relu(X-M)+LAM*torch.relu(M-Xm*10**(TOL/10))).sum(0)*w).sum()
    def dbloss(s,M):
        Md=db(M+s.fl); return (s.wdb*(torch.relu(s.Xd-Md)**2+LAM*torch.relu(Md-s.Xmd)**2)).sum()
    def loss(s,M,X=None):
        if LOSS=='E' or LOSS=='INV': return s.eloss(M,s.X,s.Xm,s.w)
        if LOSS=='EDB': return ((torch.relu(s.X-M)+LAM*torch.relu(M-s.Xm*10**(TOL/10)))*s.wedb).sum()*1e3
        if LOSS=='DB': return s.dbloss(M)
        if LOSS=='MIX':
            e=s.eloss(M,s.X,s.Xm,s.w); d=s.dbloss(M)
            if s.n0 is None: s.n0=(float(s.eloss(torch.zeros_like(M),s.X,s.Xm,s.w)),100.0)
            return e/s.n0[0]+ALPHA*d/s.n0[1]
        if LOSS=='RIS':
            r=(M+s.fl)/(s.Xm*10**(TOL/10)+s.fl); return (s.wdb*(LAM*r-torch.log(r)-LAM+np.log(LAM)) ).sum()*1e3   # min at r=1/LAM.. shifted
        if LOSS=='MAX': return s.eloss(s.pool(M),s.Xp,s.Xmp,s.w)
    def run(s,la0=None,iters=800,fixdecay=False,log=False):
        if LOSS!='INV': return super().run(la0,iters,fixdecay,log)
        N=len(s.notes); g0=s.scale0(); la=torch.full((N,),g0*np.log(10)/10,dtype=torch.float64)
        k=torch.full((N,),3.0,dtype=torch.float64)
        with torch.no_grad():
            for it in range(60):
                d=10**(-(k[:,None]*s.tin+k[:,None]*s.tout)/10)*s.mask*torch.exp(la)[:,None]
                C=s.A*d[:,None,:]                                              # N x NK x L each note's own cells
                M=s.model(la,k,k)+s.fl
                Mc=torch.stack([M[:,:].index_select(1,(s.col[i]-PAD0).clamp(0,s.T-1)) for i in range(N)])   # N x NK x L
                valid=((s.col-PAD0>=0)&(s.col-PAD0<s.T)).double()[:,None,:]
                Xc=torch.stack([(s.X+s.fl).index_select(1,(s.col[i]-PAD0).clamp(0,s.T-1)) for i in range(N)])
                Xmc=torch.stack([(s.Xm*10**(TOL/10)+s.fl).index_select(1,(s.col[i]-PAD0).clamp(0,s.T-1)) for i in range(N)])
                Wc=torch.stack([s.wdb.index_select(1,(s.col[i]-PAD0).clamp(0,s.T-1)) for i in range(N)])
                dom=C/Mc*valid*Wc                                               # share x dB weight
                up=torch.log(Xc/Mc); over=torch.relu(torch.log(Mc/Xmc))
                step=((torch.relu(up)-LAM*over-torch.relu(-up).clamp(max=0)) *dom).sum((1,2))/(dom.sum((1,2))*(1+LAM)+1e-30)
                la=la+0.7*step
        s.la=la.numpy(); s.k1=k.numpy(); s.k2=k.numpy(); s.M=s.model(la,k,k).numpy(); s.l=float(s.loss(torch.tensor(s.M))); return s
PAD0=onefit.PAD
PCOMB=float(os.environ.get('PCOMB','1'))
_base_model=onefit.Fit.model
def _pmodel(s,la,k1,k2):
    """Notes combined by a power sum (sum m^p)^(1/p): p=1 adds energies, p large keeps only the loudest; random
    phases make one cell's mean dB that of the louder wave, smoothing moves it back toward the energy sum."""
    if PCOMB==1: return _base_model(s,la,k1,k2)
    d=10**(-(k1[:,None]*s.tin+k2[:,None]*s.tout)/10)*s.mask*torch.exp(la)[:,None]
    C=((s.A*d[:,None,:])+1e-30)**PCOMB; C=C.permute(1,0,2).reshape(stems.NK,-1)
    M=torch.zeros(stems.NK,s.T+PAD0+s.L,dtype=torch.float64).index_add_(1,s.col.reshape(-1),C)
    return M[:,PAD0:PAD0+s.T]**(1/PCOMB)
VFit.model=_pmodel
_raw_loss=VFit.loss
def _scaled_loss(s,M,X=None):
    l=_raw_loss(s,M,X)
    return l*s.lscale if getattr(s,'lscale',None) else l
VFit.loss=_scaled_loss
_raw_run=VFit.run
def _run(s,la0=None,iters=800,fixdecay=False,log=False):
    """Every loss scaled to the energy loss's size at the starting gains, so REG pulls equally hard in all."""
    if LOSS not in ('E','INV') and getattr(s,'lscale',None) is None:
        s.lscale=None; g0=s.scale0(); z=torch.zeros(len(s.notes),dtype=torch.float64)+g0*np.log(10)/10
        with torch.no_grad():
            M=s.model(z,z*0+3,z*0+3); le=float(s.eloss(M,s.X,s.Xm,s.w)); lr=float(_raw_loss(s,M))
        s.lscale=le/max(lr,1e-30); print('   %s scale %.3g'%(LOSS,s.lscale),flush=True)
    return _raw_run(s,la0,iters,fixdecay,log)
VFit.run=_run
