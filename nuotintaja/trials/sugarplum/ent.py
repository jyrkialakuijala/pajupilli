"""A note is assumed if assuming it makes the signal cheaper to describe: the entropy the channel loses when
the note (one decaying phasor, 4 numbers) is subtracted, against the bits the note costs. A note expected from
what was found before costs fewer bits: that is the hysteresis."""
import numpy as np, sys, io, contextlib
with contextlib.redirect_stdout(io.StringIO()): import hyst as h
Z,dt,keys,T0=h.Z,h.dt,h.keys,h.T0; M=int(0.16/dt)
noise=np.array([np.percentile(np.abs(h.ZL[i])**2,10) for i in range(len(keys))])
def gain(e):
    nxt=min([o['t'] for o in h.loose if o['k']==e['k'] and o['t']>e['t']+0.1 and o['r']>=6]+[e['t']+0.6]); M=max(int((min(nxt,e['t']+0.6)-e['t'])/dt)-3,20)
    return sum(gain1(e,ZZ,M) for ZZ in (h.ZL,h.ZR))
def gain1(e,ZZ,M):
    i=int(e['k']-keys[0]); j=int(round((e['t']-T0)/dt)); z=ZZ[i]; M=min(M,len(z)-j-1)
    # what already rings goes on: its turning rate and decay from the 24 ms before
    p=z[j-13:j-1]; a=(p[1:]*np.conj(p[:-1])).sum()/((np.abs(p[:-1])**2).sum()+1e-30); a=a/max(abs(a),1.0)
    cont=z[j-2]*a**np.arange(2,M+2); y=z[j:j+M]-cont
    # the new note: one pole fitted to the remainder after its first 8 ms
    q=y[4:]; b=(q[1:]*np.conj(q[:-1])).sum()/((np.abs(q[:-1])**2).sum()+1e-30); b=b/max(abs(b),1.0)
    basis=b**np.arange(len(q)); c=(q*np.conj(basis)).sum()/(np.abs(basis)**2).sum(); r=q-c*basis
    f=440*2**((e['k']-69)/12); neff=f*0.0595*1.2*dt                       # independent samples a step
    eps=noise[i]
    return neff*np.sum(np.log2((np.abs(q)**2+eps)/(np.abs(r)**2+eps)))        # bits saved in this channel
for e in h.loose: e['bits']=gain(e)
print('bits saved: sure notes median %.0f, the rest median %.0f'%(np.median([e['bits'] for e in h.loose if e['r']>=12]),np.median([e['bits'] for e in h.loose if e['r']<12])))
for cost in (20,40,60,90,130):
    h.score([e for e in h.loose if e['bits']>cost],'every note costs %d bits'%cost)
# hysteresis: a key the celesta has struck in the last 2.5 s (or a neighbour within 3 semitones of its last melody note) is cheaper
for new,old in ((60,20),(90,30),(130,40),(130,20)):
    acc=[]; 
    for e in sorted(h.loose,key=lambda e:e['t']):
        recent=[a for a in acc if e['t']-a['t']<2.5]
        known=any(a['k']==e['k'] for a in recent) or any(abs(a['k']-e['k'])<=3 and a['k']>=80 for a in recent[-4:])
        if e['bits']>(old if known else new): acc.append(e)
    h.score(acc,'new note %d bits, one like the recent ones %d'%(new,old))
import pickle; pickle.dump(acc,open('ent.pkl','wb'))
