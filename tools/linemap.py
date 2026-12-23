#!/usr/bin/env python3
"""The winds' loudness map (src/linemap_data.h): every key at nine breaths, the physics alone, for the
volume lines (VolumeLines.md). Run from the project. Renders in research/gm_compare/work/linemap.

    tools/linemap.py [--bin BIN] [--jobs N] [NAME ...]           # measure, and print against the maps in the file
    tools/linemap.py [--bin BIN] [--jobs N] --emit [NAME ...]    # ... and write them into src/linemap_data.h

NAME: an instrument of P below, or horn+ff, trombone+ff, tuba+ff, trumpet+ff, a brass player's ff form (src/lipcontact.h
brassFF); none: all of them. Only the maps named are replaced, the rest of the file stays. (Until 2026-12-20 a run wrote
the whole file again: without the ff maps, and with the ff forms, on by default, measured into the plain ones.)"""
import argparse, re, numpy as np, struct, subprocess, os, sys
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
'soprano-sax':(64,58,87),'alto-sax':(65,49,81),'tenor-sax':(66,44,76),'baritone-sax':(67,37,69),'oboe':(68,58,90),'english-horn':(69,52,81),'bassoon':(70,34,72),'clarinet':(71,50,94),
'piccolo':(72,74,100),'flute':(73,60,94),'panflute':(75,55,91),'shakuhachi':(77,62,93),'whistle':(78,74,96),'ocarina':(79,69,89),
# (2026-12-03: each recorder on its own keys, and the winds that took the fallback; a fourth item: the GM
# instrument the file's program plays, reinstrumented onto this one. "recorder" is the alto's design: its row
# is written as the alto's below. The old "recorder" row was the soprano's keys under GM 74's name.)
'soprano-recorder':(74,72,98,'recorder'),'alto-recorder':(74,65,91,'recorder'),'tenor-recorder':(74,60,86,'recorder'),'bass-recorder':(74,53,79,'recorder'),
'flute-c':(73,60,96,'flute'),'alto':(73,55,83,'flute'),'bass':(73,48,74,'flute'),'baroque-flute':(73,62,93,'flute'),'bottle':(76,48,96),'bagpipe':(109,67,81),'shehnai':(111,60,79),
'duduk':(68,57,73,'oboe'),'shawm':(68,62,74,'oboe')}
FF=('trumpet','trombone','tuba','horn'); BIN=ROOT+'/pajupilli'
L=[.1,.2,.3,.4,.5,.6,.7,.8,.9]; S=.6
def chunk(a):
    n,pr,keys=a; inst=n.split('+')[0]; base=P[inst][3] if len(P[inst])>3 else None; f=W+'/tmp/m_%s_%d'%(n,keys[0]); D=len(L)*S+.6
    ff={'PJ_FF':1,'PJ_TP_FF':1} if n.endswith('+ff') else {'PJ_FF':0,'PJ_TP_FF':0} if inst in FF else {}
    midi(f+'.mid',{0:(pr,[(i*D*2,len(L)*S*2,k,80) for i,k in enumerate(keys)])},bpm=120)
    with open(f+'.txt','w') as h:
        for i in range(len(keys)):
            for j,l in enumerate(L): h.write(f'1 {i*D+j*S:.3f} {l}\n1 {i*D+j*S+S-.02:.3f} {l}\n')
    # (PJ_LINES=0: the physics alone. With the lines on, by default since 2026-12-02, the line given is played
    # through the map itself, its 20 dB a unit of gain less the map: the map measured itself, ~15 dB a unit.)
    log=render(f+'.mid',f+'.wav',{'PJ_LINE_FILE':f+'.txt','PJ_WIND_BREATH_SHARE':1,'PJ_DIRECTOR_WINDDB':0,'PJ_LINES':0,**ff},['-director','off','-room','dry']+(['-reinstrument',base+'='+inst] if base else []),BIN)
    x,sr=wav(f+'.wav'); y=np.sqrt((np.stack([kw(x[:,c]) for c in range(x.shape[1])],1)**2).mean(1)); os.remove(f+'.wav')
    out=[]
    for i,k in enumerate(keys):
        out.append((k,[10*np.log10((y[int((i*D+j*S+.22)*sr):int((i*D+j*S+S-.03)*sr)]**2).mean()+1e-14) for j in range(len(L))]))
    return n,out
def shape(m):
    """A map of the levels measured (key -> nine dB): over the instrument's own smooth scale at the middle breath."""
    ks=sorted(m); a=np.array([m[k] for k in ks]); mid=a[:,4]
    good=mid>np.median(mid)-25
    x=np.arange(len(ks))
    # robust quadratic scale
    w=good.astype(float)
    for _ in range(8):
        c=np.polyfit(x,mid,2,w=w); e=mid-np.polyval(c,x); w=good/(1+(e/4)**2)
    d=a-np.polyval(c,x)[:,None]
    d[~good]=0; mute=[]
    # (a cell far under the next louder breath's is a note that did not speak there, no loudness of the key: filled on
    # from the breaths that did, and told: lens review Tc6c59573, the soprano sax's D6 stored at -110.8 dB)
    for i in range(len(ks)):
        for j in range(a.shape[1]-2,-1,-1):
            if good[i] and d[i,j]<d[i,j+1]-12: d[i,j]=d[i,j+1]-2; mute.append(f'{ks[i]} at {L[j]}')
    # breath response made non-decreasing-ish (a player's map is smooth): light smoothing along breath
    s=d.copy(); s[:,1:-1]=.25*d[:,:-2]+.5*d[:,1:-1]+.25*d[:,2:]
    return ks,s,[k for k,g in zip(ks,good) if not g]+mute
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('names',nargs='*'); ap.add_argument('--bin',default=BIN); ap.add_argument('--jobs',type=int,default=2); ap.add_argument('--emit',action='store_true')
    o=ap.parse_args(); BIN=os.path.abspath(o.bin); names=o.names or list(P)+[n+'+ff' for n in FF]
    H=ROOT+'/src/linemap_data.h'; jobs=[]
    for n in names:
        pr,lo,hi,*_=P[n.split('+')[0]]; ks=list(range(lo,hi+1))
        for i in range(0,len(ks),6): jobs.append((n,pr,ks[i:i+6]))
    res={}; done=0
    with ThreadPoolExecutor(o.jobs) as ex:
        for n,out in ex.map(chunk,jobs):
            done+=1; print(f'{done}/{len(jobs)} {n}',file=sys.stderr,flush=True)
            for k,v in out: res.setdefault(n,{})[k]=v
    for n,m in res.items():
        src=open(H).read()  # (read again for each: somebody may have changed it under a long run)
        ks,s,bad=shape(m)
        e=re.search(r'\{"%s", (\d+), (\d+), (\w+)\}'%re.escape(n),src); arr=re.search(r'(inline constexpr float %s\[\] = \{\n)(.*?)(\};)'%e[3],src,re.S)
        v=np.array([float(x) for x in re.findall(r'(-?[\d.]+)f',arr[2])]).reshape(-1,9); old={int(e[1])+i:v[i] for i in range(len(v))}
        both=[(k,s[i]-old[k]) for i,k in enumerate(ks) if k in old]
        print(f'{n}: off the file\'s rms {np.sqrt(np.mean([d**2 for _,d in both])):.1f} dB; over 3 dB at the middle breath:',' '.join(f'{k}:{d[4]:+.1f}' for k,d in both if abs(d[4])>3) or 'none','; did not sound:',bad or 'none',flush=True)
        if o.emit:
            src=src[:arr.start(2)]+''.join('    '+' '.join('%.1ff,'%x for x in r)+'\n' for r in s)+src[arr.end(2):]
            src=src.replace(e[0],'{"%s", %d, %d, %s}'%(n,ks[0],len(ks),e[3]))
            if n=='alto-recorder': src=re.sub(r'\{"recorder", \d+, \d+, %s\}'%e[3],'{"recorder", %d, %d, %s}'%(ks[0],len(ks),e[3]),src)
            open(H,'w').write(src)
