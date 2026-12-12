import numpy as np,pickle,onefit,vfit,stems,sys,multiprocessing as mp
if __name__=='__main__':
    nf,full,out=sys.argv[1:4]; notes=pickle.load(open(nf,'rb'))
    with mp.get_context('fork').Pool(8) as p: S=onefit.getstems(notes,p)
    X=stems.picture(stems.load(stems.REC)); Y=stems.picture(np.convolve(stems.load(full),stems.chainfilter(),'same'))[:,:X.shape[1]]
    Y=np.concatenate([Y,np.zeros((97,X.shape[1]-Y.shape[1]))],1)
    r=vfit.VFit(X,notes,S).run(iters=900); s=vfit.VFit(Y,notes,S).run(iters=900)
    d=10*(r.la-s.la)/np.log(10); print(vfit.LOSS,'level change dB pct',np.round(np.percentile(d-np.median(d),[5,25,50,75,95]),1),flush=True)
    pickle.dump(dict(r=dict(la=r.la,k1=r.k1,k2=r.k2),s=dict(la=s.la,k1=s.k1,k2=s.k2)),open(out,'wb'))
