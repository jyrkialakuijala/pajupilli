import numpy as np,pickle,stems,lev,of_apply,evx,ev
r=stems.load(stems.REC); n=stems.load('sym/ARC10_chain.wav'); L=min(len(r),len(n))
def lv(x): return np.array([10*np.log10((x[i:i+96000]**2).mean()+1e-12) for i in range(0,L-96000+1,96000)])
R,N=lv(r[:L]),lv(n[:L]); m=slice(1,None); E=np.zeros_like(R); E[m]=(R[m]-R[m].mean())-(N[m]-N[m].mean())
print('contour error per slice dB:',np.round(E,1),flush=True)
A=pickle.load(open('cand/arc10.pkl','rb')); tc=np.arange(len(E))*2+1.0
out=[]
for x in A:
    d=float(np.interp(x['t'],tc,E)); c=of_apply.curlevel(x['inst'],x['key'],x['vel']); out.append(dict(x,vel=float(np.clip(lev.vel(x['inst'],x['key'],c+d),5,127))))
pickle.dump(out,open('cand/arc2.pkl','wb'))
K=dict(room='church',env=stems.LIT,tune=459.0)
C=dict(best=(pickle.load(open('cand/UE459r05_g1.pkl','rb')),K),arc10=(A,K),arc2=(out,K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'best')
