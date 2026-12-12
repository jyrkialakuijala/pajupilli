"""Notes with lengths as MusicXML that pajupilli plays: a part an instrument, up to four voices a part (notes that
overlap), notes tied over the bar lines. Time as played on a grid of 1/48 s (tempo 60, 48 divisions): no rhythm read."""
import pickle,sys,collections
NAME=dict(violin1='Violins I',violin2='Violins II',violin='Violins',viola='Violas',cello='Cellos',contrabass='Double basses',flute='Flutes',oboe='Oboes',clarinet='Clarinets',bassoon='Bassoons',horn='Horns',trumpet='Trumpets',timpani='Timpani')
MARKS=[('pp',36),('p',49),('mp',64),('mf',80),('f',96),('ff',112)]
def mark(v): return min(MARKS,key=lambda m:abs(m[1]-v))[0]
PROG=dict(violin1=41,violin2=41,violin=41,viola=42,cello=43,contrabass=44,strings1=49,flute=74,oboe=69,clarinet=72,bassoon=71,horn=61,trumpet=57,timpani=48)
STEP=[('C',0),('C',1),('D',0),('E',-1),('E',0),('F',0),('F',1),('G',0),('A',-1),('A',0),('B',-1),('B',0)]
import os
SLUR=os.environ.get('SLUR','')   # 'gap,maxstep,maxdur,insts' e.g. '2,2,0.5,violin+viola': slur steps within a voice
def autoslur(n,v):
    if not SLUR: return v
    g,ms,md,ins=SLUR.split(','); g=int(g); ms=int(ms); md=float(md)*48
    if n not in ins.split('+'): return v
    v=[list(q) for q in v]
    for i in range(len(v)-1):
        a,b=v[i],v[i+1]
        if 0<=b[0]-(a[0]+a[1])<=g and 1<=abs(b[2]-a[2])<=ms and a[1]<=md and b[1]<=md:
            a[4]='both' if a[4]=='stop' else 'start'; b[4]='stop'
    return [tuple(q) for q in v]
def write(notes,out,div=48,maxv=int(os.environ.get("MAXV","4")),tscale=1.0):
    bar=4*div; parts=collections.defaultdict(list)
    for n in notes: parts[n['inst']].append((int(round(n['t']*tscale*div)),max(int(round(n['dur']*tscale*div)),2),n['key'],int(round(n.get('vel',0))),n.get('slur',''),n.get('art','')))
    names=sorted(parts,key=lambda n:-sum(q[2] for q in parts[n])/len(parts[n])); x=['<?xml version="1.0" encoding="UTF-8"?>','<score-partwise version="4.0">','<part-list>']
    for i,n in enumerate(names): x.append('<score-part id="P%d"><part-name>%s</part-name><score-instrument id="P%d-I1"><instrument-name>%s</instrument-name></score-instrument><midi-instrument id="P%d-I1"><midi-channel>%d</midi-channel><midi-program>%d</midi-program></midi-instrument></score-part>'%(i+1,NAME.get(n,n.capitalize()),i+1,n,i+1,1+i+(i>=9),PROG.get(n,49)))
    x.append('</part-list>'); nbar=max(q[0]+q[1] for p in parts.values() for q in p)//bar+1; dropped=0
    for i,n in enumerate(names):
        voices=[]; cur=None
        for q in sorted(parts[n]):
            a,d=q[0],q[1]
            for v in voices:
                if v[-1][0]+v[-1][1]<=a: v.append(q); break
            else:
                if len(voices)<maxv: voices.append([q])
                else: dropped+=1
        voices=[autoslur(n,v) for v in voices]
        x.append('<part id="P%d">'%(i+1))
        for b in range(nbar):
            x.append('<measure number="%d">'%(b+1))
            if b==0: x.append('<attributes><divisions>%d</divisions><time><beats>4</beats><beat-type>4</beat-type></time></attributes><direction><sound tempo="60"/></direction>'%div)
            for vi,v in enumerate(voices):
                if vi: x.append('<backup><duration>%d</duration></backup>'%bar)
                pos=b*bar
                for a,d,k,vel,sl,art in v:
                    s,e=max(a,b*bar),min(a+d,(b+1)*bar)
                    if e<=s: continue
                    if s>pos: x.append('<note><rest/><duration>%d</duration><voice>%d</voice></note>'%(s-pos,vi+1))
                    if vel>0 and a>=s and vel!=cur:
                        x.append('<direction placement="below"><direction-type><dynamics><%s/></dynamics></direction-type><voice>%d</voice><sound dynamics="%.1f"/></direction>'%(mark(vel),vi+1,vel/0.9)); cur=vel
                    st,al=STEP[k%12]; ties=('<tie type="stop"/>' if a<s else '')+('<tie type="start"/>' if a+d>e else ''); tn=('<tied type="stop"/>' if a<s else '')+('<tied type="start"/>' if a+d>e else '')+('<slur type="stop" number="%d"/>'%(vi+1) if sl in ('stop','both') and a+d<=e else '')+('<slur type="start" number="%d"/>'%(vi+1) if sl in ('start','both') and a>=s else '')+('<articulations><%s/></articulations>'%art if art and a>=s else '')
                    x.append('<note><pitch><step>%s</step>%s<octave>%d</octave></pitch><duration>%d</duration>%s<voice>%d</voice>%s</note>'%(st,'<alter>%d</alter>'%al if al else '',k//12-1,e-s,ties,vi+1,'<notations>%s</notations>'%tn if tn else '')); pos=e
                if pos<(b+1)*bar: x.append('<note><rest/><duration>%d</duration><voice>%d</voice></note>'%((b+1)*bar-pos,vi+1))
            x.append('</measure>')
        x.append('</part>')
    x.append('</score-partwise>'); open(out,'w').write('\n'.join(x)+'\n'); return names,dropped
if __name__=='__main__':
    n=pickle.load(open(sys.argv[1],'rb'))
    if len(sys.argv)>3 and sys.argv[3]=='strings':
        for e in n: e['inst']='violin' if e['key']>=55 else 'viola' if e['key']>=48 else 'cello' if e['key']>=36 else 'contrabass'
    print(write(n,sys.argv[2]))
