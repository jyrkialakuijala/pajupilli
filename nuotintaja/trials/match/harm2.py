"""The held harmony, second form (the owner: "greedily choose the instruments but then fit them using linear algebra
or iterative approaches"). The instruments are chosen one at a time: the one whose keys, added to those chosen,
most lower the misfit of the whole excerpt (non-negative least squares, a frame a fit); it ends when the next one
lowers it by under 2 %. Then all the chosen instruments' notes are fitted together, in turn with one tone-colour
curve over the channels for the recording (its room, microphones, the copy), three rounds."""
import numpy as np, sys, pickle, os, multiprocessing as mp, collections
from scipy.optimize import nnls
import inn, imatch2
GROUPS=None; ORCH=dict(strings=('violin','viola','cello','contrabass'),flute=('flute',),piccolo=('piccolo',),oboe=('oboe',),englishhorn=('englishhorn',),clarinet=('clarinet',),bassoon=('bassoon',),horn=('horn',),trumpet=('trumpet',),trombone=('trombone',),tuba=('tuba',),timpani=('timpani',),harp=('harp',),piano=('piano',))
KMAX=6; FR=50; SKIP=set('fretnoise breathnoise seashore birdtweet telephone helicopter applause gunshot reversecymbal'.split())
Y=None; ATOM=None
def atoms(L):
    A=collections.defaultdict(dict)
    for t in L:
        if t['key']>=0 and t['inst'] not in SKIP:
            sp=t['PL'][:,25:].sum(1); A[t['inst']][t['key']]=np.sqrt(sp/sp.sum())
    return A
def fit(insts,frames,eq=None):
    cols=[(i,k) for i in insts for k in sorted(ATOM[i])]; D=np.stack([ATOM[i][k] for i,k in cols],1)
    if eq is not None: D=D*eq[:,None]
    G=np.zeros((len(cols),len(frames))); err=0.0
    Dn=D/(np.linalg.norm(D,axis=0)+1e-30)
    for j,t in enumerate(frames):                                # at most KMAX notes a frame: chosen one by one, refitted together
        y=Y[:,t]; r=y.copy(); act=[]; g=np.zeros(0); rr=float(y@y)
        for _ in range(KMAX):
            c=Dn.T@r; c[act]=-1; k=int(np.argmax(c))
            if c[k]<=0: break
            g2,r2=nnls(D[:,act+[k]],y)
            if rr-r2*r2<1e-3*float(y@y): break
            act.append(k); g=g2; rr=r2*r2; r=y-D[:,act]@g
        G[act,j]=g; err+=rr
    return err,G,cols,D
def fit_eq(insts,frames,rounds=3):
    """The fit and the recording's tone-colour curve over the channels in turn (smooth over 13 semitones, within 12 dB)."""
    eq=np.ones(inn.NS); Yf=Y[:,frames]
    for it in range(rounds):
        e,G,cols,D=fit(insts,frames,eq); M=D@G; q=np.clip((Yf*M).sum(1)/((M*M).sum(1)+1e-30),0.5,2.0)
        eq=np.clip(eq*np.exp(np.convolve(np.log(q),np.ones(13)/13,'same')),0.25,4.0)
    e,G,cols,D=fit(insts,frames,eq); return e,G,cols,D,eq
def trial(a): chosen,c,frames=a; return fit_eq(chosen+list(GROUPS[c]),frames,2)[0],c
def run(wav,L,a4,ON=0.06,OFF=0.03,MINLEN=3,MAXI=8,GAIN=0.004,orch=True,fixed=None,log=sys.stdout):
    global Y,ATOM
    Z=imatch2.zpic(wav,a4); P=(np.abs(Z[:,:inn.NS])**2).sum(0); T=P.shape[1]//FR; P=P[:,:T*FR].reshape(inn.NS,T,FR).mean(2); Y=np.sqrt(P); ATOM=atoms(L)
    tot=P.sum(0); frames=[t for t in range(T) if tot[t]>1e-3*np.percentile(tot,95)]; sel=frames[::3]; chosen=[]; e0=float((Y[:,sel]**2).sum()); last=e0
    global GROUPS
    if fixed: chosen=list(fixed); MAXI=0
    GROUPS=ORCH if orch else {c:(c,) for c in ATOM}; names=[]
    with mp.get_context('fork').Pool(28) as pool:
        while len(names)<MAXI:
            r=sorted(pool.map(trial,[(chosen,c,sel) for c in GROUPS if c not in names],chunksize=1)); e,c=r[0]
            print('  with %-12s the misfit is %5.1f %% of the sound (next: %s)'%(c,100*e/e0,', '.join('%s %.1f'%(n,100*x/e0) for x,n in r[1:4])),file=log,flush=True)
            if names and (last-e)/e0<GAIN: break
            names.append(c); chosen+=list(GROUPS[c]); last=e
    e,G,cols,D,eq=fit_eq(chosen,frames,3); print('  all frames: misfit %.1f %%; tone curve %+.1f .. %+.1f dB'%(100*e/e0,20*np.log10(eq.min()),20*np.log10(eq.max())),file=log,flush=True)
    e,G,cols,D=fit(chosen,frames,eq); fidx={t:j for j,t in enumerate(frames)}
    keys=sorted({k for i,k in cols}); S=np.zeros((len(keys),T)); W=collections.defaultdict(dict)
    for c,(i,k) in enumerate(cols):
        en=(G[c]*np.linalg.norm(D[:,c]))**2
        for j,t in enumerate(frames):
            if en[j]>0: S[keys.index(k),t]+=en[j]; W[(k,t)][i]=en[j]
    rel=S/(S.sum(0)+1e-30); notes=[]
    for j,k in enumerate(keys):
        on=None
        for t in range(T+1):
            a=rel[j,t] if t<T else 0
            if on is None and a>ON: on=t
            elif on is not None and a<OFF:
                if t-on>=MINLEN:
                    w=collections.Counter()
                    for u in range(on,t): w.update(W.get((k,u),{}))
                    inst=max(w,key=w.get); notes.append(dict(t=on*FR/1000,dur=(t-on)*FR/1000,key=k,inst=inst,share=w[inst]/sum(w.values()),level=float(S[j,on:t].mean())))
                on=None
    return notes,chosen
if __name__=='__main__':
    wav,libf=sys.argv[1],sys.argv[2]; a4=float(os.environ.get('A4','440')); L=pickle.load(open(libf,'rb')); n,ch=run(wav,L,a4,fixed=(os.environ['FIXED'].split(',') if os.environ.get('FIXED') else None)); pickle.dump(n,open(wav.replace('.wav','.harm2.pkl'),'wb'))
    print(len(n),'notes;',collections.Counter(x['inst'] for x in n).most_common())
