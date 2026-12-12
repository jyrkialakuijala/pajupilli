"""Local timing: the lag between the recording's and the render's onset envelopes (spectral flux of the semitone
picture) in 3 s windows every 1 s, +-80 ms; the lags smoothed; each note moved by the lag at its time."""
import numpy as np,pickle,stems
def flux(x):
    P=stems.picture(x); L=10*np.log10(P+P.max()*1e-7); f=np.maximum(L[:,1:]-L[:,:-1],0).sum(0); return np.concatenate([[0],f])
r=stems.load(stems.REC); n=stems.load('sym/ARC2_chain.wav'); m=min(len(r),len(n)); fr,fn=flux(r[:m]),flux(n[:m])
fr=(fr-fr.mean())/fr.std(); fn=(fn-fn.mean())/fn.std(); W=150; H=50; S=10
cen=[];lag=[];q=[]
for a in range(100,len(fr)-W-S,H):
    best=None
    for s in range(-S,S+1):
        c=float(np.dot(fr[a:a+W],fn[a+s:a+s+W]))
        if best is None or c>best[0]: best=(c,s)
    cen.append((a+W/2)*stems.DT); lag.append(best[1]*stems.DT); q.append(best[0]/W)
cen,lag,q=map(np.array,(cen,lag,q)); print('window lags ms (render later than rec = +):'); print(' '.join('%.0f:%+d(%.2f)'%(c,1000*l,qq) for c,l,qq in zip(cen,lag,q)))
ls=np.convolve(lag,[0.25,0.5,0.25],'same'); ls[0],ls[-1]=lag[0],lag[-1]
B=pickle.load(open('cand/arc2.pkl','rb'))
for f in (0.5,1.0):
    pickle.dump([dict(x,t=max(0.0,x['t']-f*float(np.interp(x['t'],cen,ls)))) for x in B],open('cand/warp%g.pkl'%f,'wb'))
