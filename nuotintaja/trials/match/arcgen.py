"""The arc on any notes: render (A=459, PJ_LINES=0), the 2 s contour error against the recording, all notes in a
slice moved by it through the rows; PASSES times."""
import numpy as np,pickle,stems,lev,of_apply,sys
r=stems.load(stems.REC)
def lv(x,L): return np.array([10*np.log10((x[i:i+96000]**2).mean()+1e-12) for i in range(0,L-96000+1,96000)])
def onepass(B,name):
    lev.render_score(B,name,tune=459.0,room='church',env={'PJ_LINES':'0'}); n=stems.load('sym/%s_chain.wav'%name); L=min(len(r),len(n))
    R,N=lv(r[:L],L),lv(n[:L],L); m=slice(1,None); E=np.zeros_like(R); E[m]=(R[m]-R[m].mean())-(N[m]-N[m].mean()); tc=np.arange(len(E))*2+1.0
    print(name,'contour |err| %.1f dB'%np.abs(E[m]).mean(),flush=True)
    return [dict(x,vel=float(np.clip(lev.vel(x['inst'],x['key'],of_apply.curlevel(x['inst'],x['key'],x['vel'])+float(np.interp(x['t'],tc,E))),5,127))) for x in B]
if __name__=='__main__':
    B=pickle.load(open(sys.argv[1],'rb')); out=sys.argv[2]; P=int(sys.argv[3])
    for p in range(P): B=onepass(B,'AG_%s_%d'%(out.split('/')[-1].replace('.pkl',''),p))
    pickle.dump(B,open(out,'wb'))
