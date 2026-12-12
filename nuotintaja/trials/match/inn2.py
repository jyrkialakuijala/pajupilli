"""Context-aware innovation matching. Templates are kept as phasors (per audio channel and bank channel, 1 ms).
At a start in the recording each bank channel's predictor is fitted on the 150 ms before it and frozen; the
recording's footprint and each candidate note are passed through that same prediction-error filter, so a note
is compared with what it would add to what the ongoing sound does not predict."""
import numpy as np, sys, pickle, os
from multiprocessing import Pool
import inn
from inn import FS,STEP,POOL,DT,KEYS,PRE,ORD,W,HIST
TN=128
def zbank(x,a4=440.0,pool=None):
    jobs=[(x[:,c],f,B) for c in range(x.shape[1]) for f,B in inn.chans(a4)]
    r=pool.map(inn._chan,jobs,chunksize=8) if pool else list(map(inn._chan,jobs))
    return np.array(r).reshape(x.shape[1],inn.NCH,-1)
def build(tpl,out):
    lib=[]; h=int(HIST*FS)
    with Pool(30) as pool:
        for line in open(tpl+'/files.txt'):
            f,name,ks=line.split(); x=inn.load(f+'.wav'); m=x.mean(1)
            if x.shape[1]==1: x=np.repeat(x,2,1)
            for i,k in enumerate(ks.split(',')):
                a=int(max(i*3.0-0.15,0)*FS); seg=m[a:a+int(1.2*FS)]
                if len(seg)<FS//2 or np.abs(seg).max()<=0: continue
                e=np.sqrt(np.convolve(seg**2,np.ones(96)/96,'same')); on=a+int(np.argmax(e>=0.05*e.max()))
                xs=x[on-int(0.02*FS):on+int(0.46*FS)] if on>=int(0.02*FS) else np.concatenate([np.zeros((int(0.02*FS)-on,2)),x[:on+int(0.46*FS)]])
                Z=zbank(xs,440.0,pool); c0=20-PRE*POOL; Zt=Z[:,:,c0:c0+TN]; Zall=Z[:,:,:180]; PL=(np.abs(Z[:,:inn.NS,c0:c0+400])**2).sum(0).reshape(inn.NS,-1,POOL).mean(2)
                rows=(np.abs(Zt)**2).sum((0,2)); S=np.flatnonzero(rows>1e-4*rows.max())
                Pp=(np.abs(Zt)**2).sum(0).reshape(inn.NCH,-1,POOL).mean(2)
                lib.append(dict(inst=(name if name!='drums' else k),key=(int(k) if name!='drums' else -1),S=S,Z=Zall[:,S].astype(np.complex64),P=(Pp/Pp.sum()).astype(np.float32),PL=(PL/PL.sum()).astype(np.float32)))
            print(f,len(lib),flush=True)
    pickle.dump(lib,open(out,'wb'))
if __name__=='__main__': build(sys.argv[1],sys.argv[2])
