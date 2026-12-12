"""Velocity curves per instrument, iterated for all instruments at once. The notes' starts and ends stay; each
instrument has a velocity curve (knots every KN s, linear between), and a note plays at the curve's value at its
start. A round: every part rendered alone at its curve (in parallel; its timbre, divisi and room as played), the
parts' pictures fitted jointly to the recording with a gain curve per part (same knots, hat functions), cost
one-sided in energy plus ALPHA x in dB; the gain curves go into the velocity curves through the literal
calibration rows, damped by STEP; again until the curves settle."""
import numpy as np, pickle, os, sys, torch, multiprocessing as mp
from scipy.io import wavfile
import stems, onefit, lev, of_apply, zcmp, chain, balance2
KN=float(os.environ.get('KN','1.0')); STEP=float(os.environ.get('STEP','0.6')); ALPHA=float(os.environ.get('ALPHA','1')); RS=float(os.environ.get('RS','0.3'))
LAM=onefit.LAM; TOL=onefit.TOL
balance2.W='/home/jyrki/claude-tmp/claude-1000/s/366356311852/scratchpad/all/curves/'; os.makedirs(balance2.W,exist_ok=True)
NKN=int(np.ceil(23/KN))+1; KT=np.arange(NKN)*KN
def hat(t): return np.clip(1-np.abs(t[None,:]-KT[:,None])/KN,0,None)          # knots x times
def initcurves(notes,names,flat=None):
    C={}
    for i in names:
        N=[n for n in notes if n['inst']==i]; t=np.array([n['t'] for n in N]); v=np.array([n['vel'] for n in N])
        if flat: C[i]=np.full(NKN,float(flat)); continue
        w=np.exp(-0.5*((KT[:,None]-t[None,:])/1.0)**2)+1e-9; C[i]=(w*v[None,:]).sum(1)/w.sum(1)   # smoothed over ~1 s
    return C
def play(notes,C):
    out=[]
    for n in notes:
        v=float(np.interp(n['t'],KT,C[n['inst']])); out.append(dict(n,vel=float(np.clip(v,5,127))))
    return out
def fit(X,PP,names):
    T=X.shape[1]; H=torch.tensor(hat(np.arange(T)*stems.DT))
    Xs=torch.tensor(onefit.smooth(X)); Xm=torch.tensor(onefit.masked(onefit.smooth(X)))*10**(TOL/10); w=torch.tensor(onefit.frameweight(onefit.smooth(X)))
    fl=float(Xs.max(0).values.quantile(0.95))*1e-6; Xd=10*torch.log10(Xs+fl); Xmd=10*torch.log10(Xm+fl); wdb=torch.relu(Xd-10*np.log10(fl))/60; wdb=wdb/wdb.sum()
    P=torch.tensor(np.stack([onefit.smooth(p) for p in PP]))
    g=torch.zeros(len(names),NKN,dtype=torch.float64,requires_grad=True); g0=torch.zeros(1,dtype=torch.float64,requires_grad=True)
    def parts(g,g0): return P*torch.exp(g0+g@H)[:,None,:]
    def losses(M):
        e=((torch.relu(Xs-M)+LAM*torch.relu(M-Xm)).sum(0)*w).sum(); Md=10*torch.log10(M+fl)
        d=(wdb*(torch.relu(Xd-Md)**2+LAM*torch.relu(Md-Xmd)**2)).sum(); return e,d
    with torch.no_grad():
        best=None
        for a in np.arange(-40,40,0.5):
            e,d=losses(parts(g,g0+a*np.log(10)/10).sum(0)); 
            if best is None or e<best[0]: best=(float(e),a,float(d))
        g0+=best[1]*np.log(10)/10; e0,d0=best[0],best[2]
    opt=torch.optim.Adam([g,g0],lr=0.03)
    for it in range(1200):
        e,d=losses(parts(g,g0).sum(0)); l=e/e0+ALPHA*d/d0+RS*((g[:,1:]-g[:,:-1])**2).sum()/len(names)
        opt.zero_grad(); l.backward(); opt.step()
    return 10*g.detach().numpy()/np.log(10), float(e/e0), float(d/d0)
def update(notes,names,C,G):
    """Each knot's gain change into the curve's velocity through the instrument's calibration row at its median key.
    The chain sets the overall level: the energy-weighted mean change is taken out first."""
    keys={i:int(np.median([n['key'] for n in notes if n['inst']==i])) for i in names}
    act={i:hat(np.array([n['t'] for n in notes if n['inst']==i])).sum(1) for i in names}    # notes near each knot
    lv={i:np.array([of_apply.curlevel(i,keys[i],v) for v in C[i]]) for i in names}
    W=np.array([act[i]*10**(lv[i]/10) for i in names]); off=(W*G).sum()/W.sum(); D=G-off
    new={}
    for k,i in enumerate(names):
        row=lev.calrow(i,keys[i]); tgt=np.clip(lv[i]+STEP*D[k],row.min(),row.max())
        new[i]=np.array([lev.vel(i,keys[i],x) for x in tgt]); new[i]=np.where(act[i]>0.05,new[i],C[i])   # knots without notes kept
    return new,off
if __name__=='__main__':
    notes=pickle.load(open(sys.argv[1],'rb')); tag=sys.argv[2]; rounds=int(sys.argv[3]); flat=float(sys.argv[4]) if len(sys.argv)>4 else None
    X=stems.picture(stems.load(stems.REC)); names=balance2.parts(notes); rec=zcmp.load(stems.REC); C=initcurves(notes,names,flat)
    for it in range(rounds+1):
        nt=play(notes,C); pickle.dump(nt,open('cand/%s_r%d.pkl'%(tag,it),'wb')); pickle.dump(C,open('curves/%s_r%d.curves.pkl'%(tag,it),'wb'))
        with mp.get_context('fork').Pool(len(names)) as p: R=dict(zip(names,[y for _,y in p.map(balance2.partjob,[([n for n in nt if n['inst']==i],'%s_%d_%s'%(tag,it,i)) for i in names])]))
        L=len(rec); ys=[np.concatenate([R[i],np.zeros(max(0,L-len(R[i])))])[:L] for i in names]; PP=[stems.picture(y)[:,:X.shape[1]] for y in ys]
        y,_=chain.apply(rec,sum(ys)); z=zcmp.dist(rec,y)
        if it==rounds: print('round %d: parts summed Zimtohrli %.5f (one take)'%(it,z),flush=True); break
        G,el,dl=fit(X,PP,names); C2,off=update(notes,names,C,G)
        ch=np.mean([np.abs(C2[i]-C[i]).mean() for i in names])
        print('round %d: parts summed Zimtohrli %.5f (one take); loss e %.3f dB %.3f; mean |velocity change| %.1f'%(it,z,el,dl,ch),flush=True)
        for i in names: print('   %-10s %s'%(i,' '.join('%3d'%v for v in C2[i])),flush=True)
        C=C2
