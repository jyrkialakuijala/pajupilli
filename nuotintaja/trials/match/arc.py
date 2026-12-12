"""The big arc: per 2 s slice one velocity shift for all notes, sized from the contour error (recording vs render,
each against its own mean) through the calibration rows (each note moved by the slice's dB)."""
import numpy as np,pickle,stems,lev,of_apply,evx,ev
r=stems.load(stems.REC); n=stems.load('/home/jyrki/pajupilli/listen/1210-nuotintaja-mozart40_22s_a459.wav'); L=min(len(r),len(n))
def lv(x): return np.array([10*np.log10((x[i:i+96000]**2).mean()+1e-12) for i in range(0,L-96000+1,96000)])
R,N=lv(r[:L]),lv(n[:L]); m=slice(1,None); E=np.zeros_like(R); E[m]=(R[m]-R[m].mean())-(N[m]-N[m].mean())
print('contour error per slice dB:',np.round(E,1))
B=pickle.load(open('cand/UE459r05_g1.pkl','rb')); tc=np.arange(len(E))*2+1.0
def arc(f):
    out=[]
    for x in B:
        d=f*float(np.interp(x['t'],tc,E)); c=of_apply.curlevel(x['inst'],x['key'],x['vel'])
        out.append(dict(x,vel=float(np.clip(lev.vel(x['inst'],x['key'],c+d),5,127))))
    return out
K=dict(room='church',env=stems.LIT,tune=459.0)
C=dict(best=(B,K),arc05=(arc(0.5),K),arc10=(arc(1.0),K),arc15=(arc(1.5),K))
if __name__=='__main__':
    for k,(nt,_) in C.items(): pickle.dump(nt,open('cand/%s.pkl'%k if k!='best' else '/dev/null','wb'))
    S=evx.score(C); ev.show(S,'best')
