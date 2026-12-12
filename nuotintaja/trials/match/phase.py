"""How energy adds when waves with varying intensities and phases are summed: theory (random phases, Monte Carlo
with numpy's generator) and pajupilli's own notes (waveforms summed, pictures compared)."""
import numpy as np, os, subprocess, toxml2, stems
from scipy.io import wavfile
from scipy.signal import resample_poly
rng=np.random.default_rng(12345); n=400000
def db(x): return 10*np.log10(x)
print('== theory: two components a=1, b=10^(-d/20), random relative phase')
print('   d dB | E[P]/(a2+b2) | E[dB P]-dB(a2+b2) | E[dB P]-dB(max) | sd dB | P range dB')
for d in (0,1,3,6,10,20):
    b=10**(-d/20); ph=rng.uniform(0,2*np.pi,n); P=np.abs(1+b*np.exp(1j*ph))**2; s=1+b*b
    print('  %4d  |  %.3f       |  %+.2f             |  %+.2f           | %.2f  | %+.1f..%+.1f'%(d,P.mean()/s,db(P).mean()-db(s),db(P).mean(),db(P).std(),db((1-b)**2+1e-12)-db(s),db((1+b)**2)-db(s)))
print('== theory: N equal components, random phases (per cell, one bin)')
for N in (1,2,3,4,8,16,64):
    Z=np.exp(1j*rng.uniform(0,2*np.pi,(n//8,N))).sum(1); P=np.abs(Z)**2
    print('  N=%-3d E[P]/N %.3f  E[dB]-dB(N) %+.2f  sd %.2f dB'%(N,P.mean()/N,db(P).mean()-db(N),db(P).std()))
print('== theory: averaging K independent cells (smoothing 7 frames x 3 semitones ~ K effective), N=many')
for K in (1,3,7,21):
    P=rng.exponential(1,(n//4,K)).mean(1); print('  K=%-3d E[dB]-dB(mean) %+.2f  sd %.2f dB'%(K,db(P).mean(),db(P).std()))
W=os.getcwd()+'/phase/'; os.makedirs(W,exist_ok=True)
def wav(notes,tag):
    f=W+tag+'.npy'
    if os.path.exists(f): return np.load(f)
    toxml2.write(notes,W+tag+'.musicxml',tscale=455/440)
    subprocess.run(['./pajupilli','-play',W+tag+'.musicxml','-room','church','-o',W+tag+'.wav'],env=dict(os.environ,**stems.LIT),capture_output=True,cwd='/home/jyrki/pajupilli')
    x=stems.load(W+tag+'.wav'); y=resample_poly(x,880,910)[:int(3.0*48000)]; y=np.concatenate([y,np.zeros(int(3*48000)-len(y))]); np.save(f,y); return y
def N(i,k,v=80,t=0.3,d=1.5): return dict(t=t,dur=d,key=k,inst=i,vel=v)
from scipy.ndimage import uniform_filter
def cmp(name,A,B,joint=None):
    a,b=wav([A],'%s_%d_%d'%(A['inst'],A['key'],A['vel'])),wav([B],'%s_%d_%d_b'%(B['inst'],B['key'],B['vel']))
    Pa,Pb=stems.picture(a),stems.picture(b); Ps=stems.picture(a+b); Pj=stems.picture(wav([A,B],'J_'+name)) if joint else None
    S=Pa+Pb; top=S.max(); sel=S>top*1e-4                                # cells within 40 dB of the loudest
    both=sel&(np.minimum(Pa,Pb)>np.maximum(Pa,Pb)*10**(-1))             # both within 10 dB of each other
    out=[]
    for lab,P in (('sum of waves',Ps),)+((('one score',Pj),) if joint else ()):
        for sm,(f,t) in (('raw',(1,1)),('smoothed 3st x 7fr',(3,7))):
            Q=uniform_filter(P,(f,t),mode='constant'); R=uniform_filter(S,(f,t),mode='constant'); M=uniform_filter(np.maximum(Pa,Pb),(f,t),mode='constant')
            e=db(Q[both]/R[both]) if both.any() else np.array([np.nan]); em=db(Q[both]/M[both]) if both.any() else np.array([np.nan])
            out.append('   %-11s %-19s total energy %+.2f dB | cells where both within 10 dB (%4.1f%%): vs energy sum mean %+.2f sd %.2f, vs louder %+.2f'%(lab,sm,db(Q.sum()/R.sum()),100*both.sum()/sel.sum(),np.nanmean(e),np.nanstd(e),np.nanmean(em)))
    print(name); print('\n'.join(out),flush=True)
if __name__=='__main__':
    cmp('unison violins G4 + flute G4',N('violin',67),N('flute',67),joint=1)
    cmp('violins G4 twice (vel 80, 82)',N('violin',67),N('violin',67,82))
    cmp('violins G4 + violas G4',N('violin',67),N('viola',67),joint=1)
    cmp('octave violins G4 + G5',N('violin',67),N('violin',79),joint=1)
    cmp('fifth violins G4 + D5',N('violin',67),N('violin',74),joint=1)
    cmp('cellos G2 + basses G1',N('cello',43),N('contrabass',31),joint=1)
    cmp('horn G3 + bassoon G3',N('horn',55),N('bassoon',55),joint=1)
