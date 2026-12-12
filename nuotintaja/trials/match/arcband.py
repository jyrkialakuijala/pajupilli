"""The arc per register: in each 2 s slice the bass (keys < 48), middle (48..66) and high (> 66) bands' levels against
the slice's total, recording vs render; each note moved by its band's error in its slice (through the rows), damped by
F. Out-of-range notes first go to the section that can play them."""
import numpy as np,pickle,stems,lev,of_apply,sys
LO=dict(violin=55,viola=48,cello=36,contrabass=28)
def fixrange(B):
    out=[]
    for n in B:
        i=n['inst']
        if i in LO and n['key']<LO[i]:
            j='viola' if n['key']>=48 else 'cello' if n['key']>=36 else 'contrabass'; c=of_apply.curlevel(i,n['key'],n['vel'])
            n=dict(n,inst=j,vel=float(np.clip(lev.vel(j,n['key'],c),5,127)))
        out.append(n)
    return out
BANDS=[(24,48),(48,67),(67,121)]
def band(n): return 0 if n['key']<48 else 1 if n['key']<67 else 2
def onepass(B,name,F=1.0):
    lev.render_score(B,name,tune=459.0,room='church',env={'PJ_LINES':'0'})
    X=stems.picture(stems.load(stems.REC)); Y=stems.picture(stems.load('sym/%s_chain.wav'%name)); T=min(X.shape[1],Y.shape[1])
    ns=T//100; E=np.zeros((ns,3))
    for s in range(1,ns):
        a,b=s*100,(s+1)*100; x=X[:,a:b].sum(1); y=Y[:,a:b].sum(1)
        for k,(lo,hi) in enumerate(BANDS):
            E[s,k]=10*np.log10(x[lo-24:hi-24].sum()/x.sum()+1e-9)-10*np.log10(y[lo-24:hi-24].sum()/y.sum()+1e-9)
    E=np.clip(E,-12,12); print(name,'band errors dB (bass/mid/high) per slice:',' '.join('%+.0f/%+.0f/%+.0f'%tuple(e) for e in E[1:]),flush=True)
    tc=np.arange(ns)*2+1.0
    return [dict(n,vel=float(np.clip(lev.vel(n['inst'],n['key'],of_apply.curlevel(n['inst'],n['key'],n['vel'])+F*float(np.interp(n['t'],tc,E[:,band(n)]))),5,127))) for n in B]
if __name__=='__main__':
    B=fixrange(pickle.load(open(sys.argv[1],'rb'))); pickle.dump(B,open(sys.argv[2].replace('.pkl','_range.pkl'),'wb'))
    for p in range(int(sys.argv[3])): B=onepass(B,'AB_%d'%p,0.7)
    pickle.dump(B,open(sys.argv[2],'wb'))
