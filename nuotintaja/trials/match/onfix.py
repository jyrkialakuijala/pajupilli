"""Low notes whose start disagrees with the recording by much: each note's rise in its band (key + octave) compared
with its own stem's rise (the analysis' latency), moved where the recording rises if that rise is strong."""
import os; os.environ.setdefault('STUNE','459')
import numpy as np,pickle,stems,sys
def rise(e,lo,hi): r=np.array([e[i+2]-e[i-2] for i in range(lo,hi)]); return lo+int(np.argmax(r)),r.max()
def fix(L,KMAX=55,MIN=0.2,DB=9,W0=0.6,W1=0.3,frac=1.0):
    X=stems.picture(stems.load(stems.REC)); out=[]; moved=[]
    for n in L:
        if n['key']>=KMAX: out.append(n); continue
        j=n['key']-24; P=stems.render(n['inst'],n['key'],n['dur'],n['vel']); es=10*np.log10(P[j]+P[j+12]+1e-12)
        L0=int(stems.LEAD/stems.DT); bs,_=rise(es,L0-5,L0+15); lat=(bs-L0)*stems.DT
        e=10*np.log10(X[j]+X[j+12]+1e-9); i0=int(n['t']/stems.DT); lo=max(2,i0-int(W0/stems.DT)); hi=min(len(e)-3,i0+int(W1/stems.DT))
        b,db=rise(e,lo,hi); d=b*stems.DT-lat-n['t']
        if db>=DB and abs(d)>=MIN: moved.append((n['inst'],n['t'],n['key'],round(d,2))); n=dict(n,t=max(0.0,n['t']+frac*d),dur=max(0.1,n['dur']-frac*d) if d<0 else n['dur'])
        out.append(n)
    return out,moved
if __name__=='__main__':
    B=pickle.load(open('cand/band2_range.pkl','rb'))
    for nm,kw in (('onfix',{}),('onfix_half',dict(frac=0.5)),('onfix_strong',dict(DB=13,MIN=0.25))):
        L,m=fix(B,**kw); print(nm,len(m),m,flush=True); pickle.dump(L,open('cand/%s.pkl'%nm,'wb'))
