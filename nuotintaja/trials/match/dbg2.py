import pickle,numpy as np,sys
stem,tt=sys.argv[1],float(sys.argv[2]); sys.argv=['x']
import lib, match
L=match.L; x=lib.load('piece/stem_%s.wav'%stem,max(tt-0.5,0),tt+1.0); P=lib.bank(x,440.0)
st=match.starts(P,lib.neff()); t0=min(st,key=lambda s:abs(s*lib.DT-0.5)); a=t0-lib.PRE-1; FP=42
V=P[:,a:a+FP].astype(float); floor=1e-6*P.max(); C=np.maximum(P[:,a-5:a-1].mean(1),floor)[:,None]*np.ones(FP)
print('start at %.3f; patch total %.2e, before %.2e'%(t0*lib.DT,V.sum(),C.sum()))
rows=V.sum(1); top=np.argsort(rows)[::-1][:8]; print('strongest channels (key: dB):',[(int(lib.KEYS[i]),round(10*np.log10(rows[i]/rows.max()),1)) for i in top])
res=[]
for t in L:
    S=t['S']; Tq=t['Ts'][:,:FP]; ex=np.maximum(V[S]-C[S],0); g0=(ex*Tq).sum()/((Tq**2).sum()+1e-30)
    if g0<=0: continue
    lv=np.log(V[S]+floor); e0=(lv-np.log(C[S]+floor))**2; best=-1e9
    for gg in np.arange(-3,3.01,0.5):
        m=C[S]+g0*2**gg*Tq; b=(3.0/FP*(e0-(lv-np.log(m+floor))**2)).sum()/(2*(0.6*np.log(10))**2*np.log(2)); best=max(best,b)
    res.append((best,t['inst'],t['key'],len(S)))
res.sort(reverse=True); print([(round(b,1),i,k,n) for b,i,k,n in res[:8]]); print([(round(b,1),i,k,n) for b,i,k,n in res if i==stem][:6])
for t in L:
    if t['inst'] in ('woodblock-hi','snare','castanets'):
        r=t['T'].sum(1); tp=np.argsort(r)[::-1][:6]; print(t['inst'],'template strongest:',[(int(lib.KEYS[i]),round(10*np.log10(r[i]/r.max()),1)) for i in tp],'channels in support',len(t['S']))
