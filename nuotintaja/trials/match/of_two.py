"""The recording fit and the self fit (stems against their own literal full render), same smoothing and loss."""
import numpy as np,pickle,onefit,stems,sys,multiprocessing as mp,os
if __name__=='__main__':
    nf=sys.argv[1]; full=sys.argv[2]; out=sys.argv[3]
    notes=pickle.load(open(nf,'rb'))
    with mp.get_context('fork').Pool(30) as p: S=onefit.getstems(notes,p)
    X=stems.picture(stems.load(stems.REC)); Y=stems.picture(np.convolve(stems.load(full),stems.chainfilter(),'same'))[:,:X.shape[1]]
    Y=np.concatenate([Y,np.zeros((97,X.shape[1]-Y.shape[1]))],1)
    r=onefit.Fit(X,notes,S).run(iters=900); s=onefit.Fit(Y,notes,S).run(iters=900)
    print('recording: explained %.3f overshoot %.3f | self: explained %.3f overshoot %.3f'%(onefit.explained(r,onefit.smooth(X)),onefit.overshoot(r,onefit.smooth(X)),onefit.explained(s,onefit.smooth(Y)),onefit.overshoot(s,onefit.smooth(Y))))
    d=10*(r.la-s.la)/np.log(10); print('level change dB pct',np.round(np.percentile(d,[5,25,50,75,95]),1))
    print('k1 rec',np.round(np.percentile(r.k1,[25,50,75]),1),'self',np.round(np.percentile(s.k1,[25,50,75]),1),'| k2 rec',np.round(np.percentile(r.k2,[25,50,75]),1),'self',np.round(np.percentile(s.k2,[25,50,75]),1))
    pickle.dump(dict(r=dict(la=r.la,k1=r.k1,k2=r.k2,M=r.M),s=dict(la=s.la,k1=s.k1,k2=s.k2),X=X),open(out,'wb'))
