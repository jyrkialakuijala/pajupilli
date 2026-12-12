"""Analysis by synthesis, first form: the notation rendered by pajupilli (church, the chain), its semitone picture
compared with the recording's; each note's level moved by the difference at its key, notes the recording does not
have removed, notes the recording has and the render lacks added (fitted to what is missing with the string
family's spectra); repeated, each round judged by Zimtohrli."""
import numpy as np, pickle, os, sys, multiprocessing as mp
from scipy.optimize import nnls
import harm2, harm3, inn, imatch2, lev, basics2
A4=455.0; FR=100
def picture(wav):
    Z=imatch2.zpic(wav,A4); P=(np.abs(Z[:,:inn.NS])**2).sum(0); T=P.shape[1]//FR; return P[:,:T*FR].reshape(inn.NS,T,FR).mean(2)
def lag(Pa,Pr):
    ea=np.log(Pa.sum(0)+1e-12); er=np.log(Pr.sum(0)+1e-12); n=min(len(ea),len(er)); best=(-9,0)
    for l in range(-3,4):
        u=ea[max(l,0):n+min(l,0)]; v=er[max(-l,0):n-max(l,0)]; c=np.corrcoef(u,v)[0,1]
        if c>best[0]: best=(c,l)
    return best[1]
def step(notes,Pa,Pr,D,cols,it,gain=0.7,kill=-8.0,addth=6.0):
    n=min(Pa.shape[1],Pr.shape[1]); Pa=Pa[:,:n]; Pr=Pr[:,:n]; fl=1e-4*np.percentile(Pa.sum(0),95)
    out=[]; removed=0
    for m in notes:
        k=m['key']-inn.KEYS[0]; a=int(m['t']*1000/FR); b=max(a+1,int((m['t']+m['dur'])*1000/FR))
        if not (0<=k<inn.NS) or a>=n: continue
        d=10*np.log10((Pa[k,a:b].mean()+fl)/(Pr[k,a:b].mean()+fl))
        if d<kill and it>0: removed+=1; continue
        m=dict(m); m['level']*=10**(gain*np.clip(d,-12,12)/10); out.append(m)
    # what is missing: the recording's excess over the render, fitted with the dictionary, kept where it lasts
    R=np.sqrt(np.maximum(Pa-Pr*10**(0.3),0)); keys=sorted({k for i,k in cols}); S=np.zeros((len(keys),n))
    for t in range(n):
        g,_=nnls(D,R[:,t],maxiter=2000)
        for c in np.flatnonzero(g>0): S[keys.index(cols[c][1]),t]+=(g[c]*np.linalg.norm(D[:,c]))**2
    added=0; tot=Pa.sum(0)
    for j,k in enumerate(keys):
        on=None
        for t in range(n+1):
            ok=t<n and S[j,t]>tot[t]*10**(-addth/10)*0.1
            if ok and on is None: on=t
            elif not ok and on is not None:
                if t-on>=2:
                    clash=any(q['key']==k and q['t']<t*FR/1000 and q['t']+q['dur']>on*FR/1000 for q in out)
                    if not clash: out.append(dict(t=on*FR/1000,dur=(t-on)*FR/1000,key=k,inst='violin',level=float(S[j,on:t].mean()))); added+=1
                on=None
    return out,removed,added
if __name__=='__main__':
    rec='/home/jyrki/pajupilli/listen/1209-nuotintaja-mozart40_22s-recording.wav'; Pa=picture(rec)
    L=pickle.load(open('zall.pkl','rb')); harm2.ATOM=harm2.atoms(L); fix=('violin','viola','cello','contrabass')
    cols=[(i,k) for i in fix for k in sorted(harm2.ATOM[i])]; D=np.stack([harm2.ATOM[i][k] for i,k in cols],1)
    notes=basics2.strings(pickle.load(open('sym/k550.harm2.pkl','rb'))); notes=[dict(n,level=n['level']) for n in notes]
    mid=np.median([lev.calrow(n['inst'],n['key'])[3] for n in notes])-np.median([10*np.log10(n['level']+1e-30) for n in notes]); SH=mid+8
    for it in range(6):
        nt=lev.assign(basics2.strings(notes),SH); name='ab%d'%it; z=lev.render_score(nt,name,room='church')[0]
        print('round %d: %d notes, Zimtohrli %.5f'%(it,len(nt),z),flush=True); pickle.dump(nt,open('sym/%s.notes.pkl'%name,'wb'))
        for f in ('sym/%s_chain.z.npy'%name,): 
            if os.path.exists(f): os.remove(f)
        Pr=picture('sym/%s_chain.wav'%name); l=lag(Pa,Pr)
        if l: Pr=np.roll(Pr,l,1)
        notes,rm,ad=step(notes,Pa,Pr,D,cols,it); print('   lag %+d frames; removed %d, added %d'%(l,rm,ad),flush=True)
