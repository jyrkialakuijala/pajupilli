"""Applies a two-fit result: each note's velocity moved by its level change (through the calibration rows), its length
cut where its extra decay reaches CUT dB, notes fitted more than DROP dB down removed."""
import numpy as np,pickle,lev
def curlevel(i,k,v):
    r=lev.calrow(i,k); vs=lev.VELS[:len(r)] if len(r)==len(lev.VELS) else np.array([36,49,64,80,96,112]); return float(np.interp(v,vs,r))
def apply(notes,res,CUT=6.0,DROP=-20.0,GAIN=1.0,usedecay=True,center=True):
    r,s=res['r'],res['s']; out=[]; med=np.median(10*(r['la']-s['la'])/np.log(10)) if center else 0.0
    for i,n in enumerate(notes):
        d=10*(r['la'][i]-s['la'][i])/np.log(10)-med
        if d<DROP: continue
        m=dict(n); m['vel']=float(np.clip(lev.vel(n['inst'],n['key'],curlevel(n['inst'],n['key'],n['vel'])+GAIN*d),10,127))
        e=max(0.0,r['k1'][i]-s['k1'][i])
        if usedecay and e*n['dur']>CUT: m['dur']=max(0.1,CUT/e)
        out.append(m)
    return out
