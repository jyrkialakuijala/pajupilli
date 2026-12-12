"""Each note's dynamic from the fit: the velocity at which pajupilli plays that instrument and key as loud as the
note's fitted power in the recording, after one shift for the whole recording (its gain is unknown). The shift is
chosen by Zimtohrli: the render against the recording."""
import numpy as np, pickle, os, sys, subprocess, multiprocessing as mp
from scipy.io import wavfile
from scipy.signal import resample_poly
import toxml2, zcmp, cal
OLDR=dict(flute=(60,96),oboe=(58,91),clarinet=(50,91),bassoon=(34,72),horn=(41,77),trumpet=(54,84),timpani=(40,57)); OLDK={i:list(range(lo+2,hi-1,6)) for i,(lo,hi) in OLDR.items()}
CAL=pickle.load(open('cal/levels.pkl','rb')); CAL.update(pickle.load(open('cal/levels_strings.pkl','rb'))); VELS=np.array(cal.VELS)
_LIT=pickle.load(open('cal/levels_lit.pkl','rb')) if os.path.exists('cal/levels_lit.pkl') and os.environ.get('OLDCAL','0')=='0' else None
if _LIT: CAL=_LIT['cal']; OLDK=_LIT['keys']                   # the rows measured on literal one-note stems
def calrow(i,k):
    if _LIT:
        ks=np.array(OLDK[i]); j=np.clip(np.searchsorted(ks,k),1,len(ks)-1); a,b=ks[j-1],ks[j]; w=np.clip((k-a)/(b-a),0,1)
        r=np.array([(1-w)*10*np.log10(CAL[(i,a,v)])+w*10*np.log10(CAL[(i,b,v)]) for v in VELS])
        return np.maximum.accumulate(r)+np.arange(len(r))*0.01       # monotonic: a flat top kept invertible
    ks=np.array(cal.keys(i)) if i in cal.R else np.array(OLDK[i]); j=np.clip(np.searchsorted(ks,k),1,len(ks)-1); a,b=ks[j-1],ks[j]; w=np.clip((k-a)/(b-a),0,1)
    vs=[v for v in VELS if (i,a,v) in CAL]
    return np.array([(1-w)*10*np.log10(CAL[(i,a,v)]+1e-30)+w*10*np.log10(CAL[(i,b,v)]+1e-30) for v in vs])
def vel(i,k,ldb):
    r=calrow(i,k); vs=VELS[:len(r)] if len(r)==len(VELS) else np.array([36,49,64,80,96,112]); o=np.argsort(r); return float(np.interp(ldb,r[o],vs[o]))      # outside the measured range: held at pp or ff
def assign(notes,shift,flat=None):
    out=[]
    for n in notes:
        m=dict(n); m['vel']=flat if flat else vel(n['inst'],n['key'],10*np.log10(n['level']+1e-30)+shift); out.append(m)
    return out
def render_score(notes,name,tune=455.0,env=None,keep=False,room='hall'):
    W=os.getcwd()+'/sym/'; toxml2.write(notes,W+name+'_t.musicxml',tscale=tune/440)
    subprocess.run(['./pajupilli','-play',W+name+'_t.musicxml','-room',room,'-o',W+name+'_t.wav'],env={**os.environ,'PJ_RUBATO':'0',**({'PJ_SOLO_STRINGS':'section'} if env is None else env)},capture_output=True,cwd='/home/jyrki/pajupilli')
    fs,x=wavfile.read(W+name+'_t.wav'); x=x.astype(np.float64)/(32768 if x.dtype==np.int16 else 1); y=resample_poly(x,440*2,int(round(tune*2)),axis=0) if tune!=440 else x
    wavfile.write(W+name+'.wav',48000,y.astype(np.float32))
    import chain
    a=zcmp.load('/home/jyrki/pajupilli/listen/1209-nuotintaja-mozart40_22s-recording.wav'); b=zcmp.load(W+name+'.wav'); b=np.concatenate([b,np.zeros(max(0,len(a)-len(b)))])[:len(a)]
    y,g=chain.apply(a,b); wavfile.write(W+name+'_chain.wav',48000,np.stack([y,y],1).astype(np.float32))
    return zcmp.dist(a,y),0.0,0.0
def job(a):
    notes,name,kw=a if len(a)==3 else (a[0],a[1],{})
    return (name,)+render_score(notes,name,**kw)
if __name__=='__main__':
    notes=pickle.load(open(sys.argv[1],'rb')); L=np.array([10*np.log10(n['level']+1e-30) for n in notes])
    mid=np.median([calrow(n['inst'],n['key'])[3] for n in notes])-np.median(L)          # the shift that puts the median note at mf
    jobs=[(assign(notes,0,flat=80),'flat_mf')]+[(assign(notes,mid+d),'shift%+d'%d) for d in (-12,-8,-4,0,4,8,12)]
    for nm,nn in jobs[1:2]+jobs[4:5]: pass
    with mp.Pool(8) as p:
        for r in p.imap_unordered(job,[(n,nm) for n,nm in jobs]): print('%-10s Zimtohrli %.5f  envelope correlation %.2f  moved %+.2f s'%r,flush=True)
    for d in (-4,0,4):
        v=[n['vel'] for n in assign(notes,mid+d)]; print('shift %+d: velocities by quartile'%d,np.round(np.percentile(v,[10,25,50,75,90])))
