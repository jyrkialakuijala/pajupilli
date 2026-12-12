"""How loud pajupilli plays each orchestral instrument at each dynamic, measured as the recording is: rendered from
MusicXML (sections for the strings) in the hall, fitted with harm2's dictionary, the note's mean power per frame."""
import numpy as np, sys, os, pickle, subprocess, multiprocessing as mp
import toxml2, harm2, inn, imatch2
VELS=[10,18,25,36,49,64,80,96,112,127]
R=dict(violin=(55,96),viola=(48,84),cello=(36,76),contrabass=(28,60))
D=os.getcwd()+'/cal/'
def keys(i): lo,hi=R[i]; return list(range(lo+2,hi-1,6))
def make(i):
    n=[]; t=0.5
    for k in keys(i):
        for v in VELS: n.append(dict(t=t,dur=1.0,key=k,inst=i,vel=v)); t+=2.0
    toxml2.write(n,D+i+'.musicxml'); return n
def render(i):
    subprocess.run(['./pajupilli','-play',D+i+'.musicxml','-room','hall','-o',D+i+'.wav'],env=dict(os.environ,PJ_RUBATO='0',PJ_SOLO_STRINGS='section'),capture_output=True,cwd='/home/jyrki/pajupilli')
if __name__=='__main__':
    ins=list(R); notes={i:make(i) for i in ins}
    if not all(os.path.exists(D+i+'.wav') for i in ins):
        with mp.Pool(len(ins)) as p: p.map(render,ins)
    L=pickle.load(open('zall.pkl','rb')); harm2.ATOM=harm2.atoms(L); out={}
    for i in ins:
        Z=imatch2.zpic(D+i+'.wav',440.0); P=(np.abs(Z[:,:inn.NS])**2).sum(0); T=P.shape[1]//harm2.FR; P=P[:,:T*harm2.FR].reshape(inn.NS,T,harm2.FR).mean(2); harm2.Y=np.sqrt(P)
        e,G,cols,Dm=harm2.fit([i],list(range(T))); en=(G*np.linalg.norm(Dm,axis=0)[:,None])**2
        # the onset of the first note in the render (pajupilli may move it): the first frame over 1 % of the peak
        tot=P.sum(0); fpS=1000/harm2.FR; w=int(0.7*fpS); cs=np.concatenate([[0],np.cumsum(tot)]); prev=None
        for n in notes[i]:
            # each note found where the render's power over 0.7 s is greatest, near 2 s after the one before
            c0=int(n['t']*fpS) if prev is None else prev+int(2.0*fpS); lo=max(c0-int(0.8*fpS),0); hi=min(c0+int(0.8*fpS),T-w)
            if hi<=lo: out[(i,n['key'],n['vel'])]=1e-30; continue
            s=lo+int(np.argmax([cs[x+w]-cs[x] for x in range(lo,hi)])); prev=s
            out[(i,n['key'],n['vel'])]=float(tot[s:s+w].mean())
        row=[10*np.log10(out[(i,keys(i)[len(keys(i))//2],v)]+1e-30) for v in VELS]; print('%-10s middle key, dB by velocity %s'%(i,' '.join('%5.1f'%(x-row[6]) for x in row)),flush=True)
    pickle.dump(out,open('cal/levels_strings.pkl','wb'))
