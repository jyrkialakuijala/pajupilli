#!/usr/bin/env python3
"""The winds' loudness map (src/linemap_data.h): every key at nine breaths, the physics alone, for the
volume lines (VolumeLines.md). Run from the project; ~3 minutes. Renders in research/gm_compare/work/linemap."""
import numpy as np, struct, subprocess, os, sys
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W=os.path.join(ROOT,'research/gm_compare/work/linemap')
os.makedirs(W+'/tmp',exist_ok=True)
def vlq(n):
    o=[n&127]; n>>=7
    while n: o.append(0x80|(n&127)); n>>=7
    return bytes(reversed(o))
def midi(path, parts, bpm=120, div=480, bar=(4,2)):
    # parts: {ch0: (prog, [(beat, len, key, vel)])} ; also optional 'cc': {ch:[(beat,cc,val)]}
    trks=[]
    t=b'\x00\xff\x51\x03'+struct.pack('>I',int(6e7/bpm))[1:]+b'\x00\xff\x58\x04'+bytes([bar[0],bar[1],24,8])+b'\x00\xff\x2f\x00'
    trks.append(t)
    for ch,(prog,notes) in parts.items():
        ev=[(0,0,bytes([0xc0|ch,prog]))]
        for b,l,k,v in notes:
            ev.append((int(round(b*div)),2,bytes([0x90|ch,k,v]))); ev.append((int(round((b+l)*div)),1,bytes([0x80|ch,k,0])))
        ev.sort(key=lambda x:(x[0],x[1])); last=0; o=b''
        for t_,_,e in ev: o+=vlq(t_-last)+e; last=t_
        trks.append(o+b'\x00\xff\x2f\x00')
    with open(path,'wb') as f:
        f.write(b'MThd'+struct.pack('>IHHH',6,1,len(trks),div))
        for t in trks: f.write(b'MTrk'+struct.pack('>I',len(t))+t)
def wav(p):
    b=open(p,'rb').read(); i=12; 
    while True:
        id,n=b[i:i+4],struct.unpack('<I',b[i+4:i+8])[0]
        if id==b'fmt ': fmt=struct.unpack('<HHIIHH',b[i+8:i+24])
        if id==b'data': d=b[i+8:i+8+n]; break
        i+=8+n+(n&1)
    tag,c,sr,_,_,bits=fmt
    if bits==16: x=np.frombuffer(d,'<i2')/32768
    elif bits==24:
        a=np.frombuffer(d,np.uint8).reshape(-1,3).astype(np.int32); x=((a[:,0]|a[:,1]<<8|a[:,2]<<16)<<8>>8)/8388608
    else: x=np.frombuffer(d,'<f4').astype(float)
    return x.reshape(-1,c).astype(float),sr
def render(mid,out,env={},args=[],exe=ROOT+'/pajupilli'):
    e=dict(os.environ); e.update({k:str(v) for k,v in env.items()})
    r=subprocess.run(['nice',exe,'-play',mid,'-o',out]+args,env=e,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,errors='replace',cwd=ROOT)
    if r.returncode: print('FAIL',r.returncode,r.stderr[-400:])
    return r.stderr+r.stdout
def env(x,sr,win=0.05,hop=0.01):
    if x.ndim>1: p=(x**2).mean(1)
    else: p=x**2
    c=np.concatenate([[0],np.cumsum(p)]); h=int(hop*sr); w=int(win*sr)
    i=np.arange(0,len(p)-w,h); return (i+w/2)/sr, 10*np.log10((c[i+w]-c[i])/w+1e-14)
from scipy.signal import lfilter
def kw(x,sr=48000):
    # BS.1770 K weighting at 48k
    x=lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,0.73248077421585],x)
    return lfilter([1,-2,1],[1,-1.99004745483398,0.99007225036621],x)
# the winds' loudness map: K-weighted dB by key and breath level, physics alone, velocity 80, dry
from concurrent.futures import ThreadPoolExecutor
P={'trumpet':(56,54,84),'trombone':(57,40,74),'tuba':(58,28,60),'horn':(60,41,77),
'soprano-sax':(64,58,87),'alto-sax':(65,50,80),'tenor-sax':(66,45,75),'baritone-sax':(67,38,68),'oboe':(68,58,90),'english-horn':(69,52,81),'bassoon':(70,34,72),'clarinet':(71,50,88),
'piccolo':(72,74,100),'flute':(73,60,94),'panflute':(75,55,91),'shakuhachi':(77,62,93),'whistle':(78,74,96),'ocarina':(79,69,89),
# (2026-12-03: each recorder on its own keys, and the winds that took the fallback; a fourth item: the GM
# instrument the file's program plays, reinstrumented onto this one. "recorder" is the alto's design: its row
# is written as the alto's below. The old "recorder" row was the soprano's keys under GM 74's name.)
'soprano-recorder':(74,72,98,'recorder'),'alto-recorder':(74,65,91,'recorder'),'tenor-recorder':(74,60,86,'recorder'),'bass-recorder':(74,53,79,'recorder'),
'flute-c':(73,60,96,'flute'),'alto':(73,55,83,'flute'),'bass':(73,48,74,'flute'),'baroque-flute':(73,62,93,'flute'),'bottle':(76,48,96),'bagpipe':(109,67,81),'shehnai':(111,60,79),
'duduk':(68,57,73,'oboe'),'shawm':(68,62,74,'oboe')}
L=[.1,.2,.3,.4,.5,.6,.7,.8,.9]; S=.6
def chunk(a):
    n,pr,keys=a; base=P[n][3] if len(P[n])>3 else None; f=W+'/tmp/m_%s_%d'%(n,keys[0]); D=len(L)*S+.6
    midi(f+'.mid',{0:(pr,[(i*D*2,len(L)*S*2,k,80) for i,k in enumerate(keys)])},bpm=120)
    with open(f+'.txt','w') as h:
        for i in range(len(keys)):
            for j,l in enumerate(L): h.write(f'1 {i*D+j*S:.3f} {l}\n1 {i*D+j*S+S-.02:.3f} {l}\n')
    # (PJ_LINES=0: the physics alone. With the lines on, by default since 2026-12-02, the line given is played
    # through the map itself, its 20 dB a unit of gain less the map: the map measured itself, ~15 dB a unit.)
    log=render(f+'.mid',f+'.wav',{'PJ_LINE_FILE':f+'.txt','PJ_WIND_BREATH_SHARE':1,'PJ_DIRECTOR_WINDDB':0,'PJ_LINES':0},['-director','off','-room','dry']+(['-reinstrument',base+'='+n] if base else []))
    x,sr=wav(f+'.wav'); y=np.sqrt((np.stack([kw(x[:,c]) for c in range(x.shape[1])],1)**2).mean(1)); os.remove(f+'.wav')
    out=[]
    for i,k in enumerate(keys):
        out.append((k,[10*np.log10((y[int((i*D+j*S+.22)*sr):int((i*D+j*S+S-.03)*sr)]**2).mean()+1e-14) for j in range(len(L))]))
    return n,out
if __name__=='__main__':
    jobs=[]
    for n,(pr,lo,hi,*_) in P.items():
        ks=list(range(lo,hi+1))
        for i in range(0,len(ks),6): jobs.append((n,pr,ks[i:i+6]))
    res={}
    with ThreadPoolExecutor(12) as ex:
        for n,o in ex.map(chunk,jobs):
            for k,v in o: res.setdefault(n,{})[k]=v
    np.save(W+'/linemap.npy',res,allow_pickle=True)
    for n,r in res.items():
        a=np.array([r[k] for k in sorted(r)]); print(n,min(r),max(r),'mid',np.round(a[:,4]).astype(int).tolist())
    r=np.load(W+'/linemap.npy',allow_pickle=True).item()
    out=['// Made by tools/linemap.py: the winds\' loudness (K-weighted dB, dry, velocity 80) by key and breath','// (0.1 .. 0.9), over each instrument\'s own smooth scale at the middle breath. A row a key, from `lo` up: the key that','// SOUNDS (a transposing wind\'s written key + its transpose), as windLoudness (src/volumeline.cc) is asked;','// nine values a row, the breath rising from 0.1 to 0.9 in steps of 0.1 (the middle breath, 0.5, is the fifth).','#pragma once','namespace pajupilli {',*'''struct LineMap {
  const char* inst;
  int lo, n;
  const float* db;
  // (n rows of nine: an array of another length stops the build, at the throw)
  template <int N>
  constexpr LineMap(const char* inst_, int lo_, int n_, const float (&db_)[N]) : inst(inst_), lo(lo_), n(n_), db(db_) {
    if (N != 9 * n_) throw "linemap_data.h: n is not the rows of a map's array";
  }
};'''.split('\n')]
    L=[]
    for n,m in r.items():
        ks=sorted(m); a=np.array([m[k] for k in ks]); mid=a[:,4]
        good=mid>np.median(mid)-25
        x=np.arange(len(ks)); 
        # robust quadratic scale
        w=good.astype(float)
        for _ in range(8):
            c=np.polyfit(x,mid,2,w=w); e=mid-np.polyval(c,x); w=good/(1+(e/4)**2)
        ref=np.polyval(c,x)
        d=a-ref[:,None]
        d[~good]=0
        # breath response made non-decreasing-ish (a player's map is smooth): light smoothing along breath
        s=d.copy(); s[:,1:-1]=.25*d[:,:-2]+.5*d[:,1:-1]+.25*d[:,2:]
        nm='kLineMap_'+n.replace('-','_')
        out.append('inline constexpr float %s[] = {'%nm)
        for row in s: out.append('    '+' '.join('%.1ff,'%v for v in row))
        out.append('};'); L.append('    {"%s", %d, %d, %s},'%(n,ks[0],len(ks),nm))
        if n=='alto-recorder': L.append('    {"recorder", %d, %d, %s},'%(ks[0],len(ks),nm))
        j=np.diff(mid[good]); print(f'{n:13s} resid rms {e[good].std():.1f} max {abs(e[good]).max():.1f} semitone rms {j.std():.1f}  bad {(~good).sum()}  breath span {np.median(a[:,8]-a[:,0]):.1f} (.3->.7 {np.median(a[:,6]-a[:,2]):.1f})')
    out.append('inline constexpr LineMap kLineMaps[] = {'); out+=L; out+=['};','}  // namespace pajupilli','']
    open(ROOT+'/src/linemap_data.h','w').write('\n'.join(out))
