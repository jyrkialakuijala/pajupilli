"""Named notes as score.py; then the notes there that got no name: is an unidentified note at their time, and on their pitch?"""
import pickle,sys,numpy as np,collections
DRN={49:'crash',57:'crash2',81:'triangle',80:'triangle-mute',38:'snare',35:'bassdrum',76:'woodblock-hi',77:'woodblock-lo',85:'castanets',75:'claves',54:'tambourine'}
ob=pickle.load(open('piece/truth.pkl','rb')); truth=[(s,DRN[k] if n=='drums' else n,-1 if n=='drums' else k) for n,(ch,prog,notes) in ob.items() for s,d,k,v in notes]
only=sys.argv[2] if len(sys.argv)>2 else None
if only: truth=[x for x in truth if (x[1] in DRN.values())==(only=='drums') and (only=='drums' or x[1]==only)]
F=pickle.load(open(sys.argv[1],'rb')); f=[e for e in F if e['inst']!='unidentified']; U=[e for e in F if e['inst']=='unidentified']
used=set(); named=0; left=[]
for s,i,k in truth:
    m=[j for j,e in enumerate(f) if j not in used and e['inst']==i and e['key']==k and -0.03<e['t']-s<0.13]
    if m: used.add(m[0]); named+=1
    else: left.append((s,i,k))
uu=set(); at=pit=octv=0
for s,i,k in left:
    m=[j for j,e in enumerate(U) if j not in uu and -0.03<e['t']-s<0.13]
    if not m: continue
    if k<0: uu.add(m[0]); at+=1; continue
    p=[j for j in m if abs(U[j]['pitch']-k)<=0.6]; o=[j for j in m if abs((U[j]['pitch']-k+6)%12-6)<=0.6]
    if p: uu.add(p[0]); pit+=1
    elif o: uu.add(o[0]); octv+=1
    else: at+=0
print('%d notes: %d named right (%d named falsely); of the other %d: unidentified on the pitch %d, an octave or fifth-free octave off %d, unpitched stroke caught %d; unidentified matching nothing %d of %d'%(len(truth),named,len(f)-len(used),len(left),pit,octv,at,len(U)-len(uu),len(U)))
