"""The notes found, as MusicXML: one part an instrument, the drums one part on channel 10, the unnamed pitched
notes a part of their own. Times go to a grid (a sixteenth at the given tempo, or with fine=1 a 1/48 of a
second-long beat: the time as played, no rhythm read yet); a note lasts to the part's next one, a quarter at most."""
import pickle,sys,collections
PROG=dict(piano=1,celesta=9,glockenspiel=10,vibraphone=12,marimba=13,xylophone=14,tubularbells=15,pizzicato=46,harp=47,timpani=48)
DRK={'crash':49,'crash2':57,'triangle':81,'triangle-mute':80,'snare':38,'bassdrum':35,'woodblock-hi':76,'woodblock-lo':77,'castanets':85,'claves':75,'tambourine':54}
NAME=dict(pizzicato='Strings pizzicato',tubularbells='Tubular bells')
STEP=[('C',0),('C',1),('D',0),('E',-1),('E',0),('F',0),('F',1),('G',0),('A',-1),('A',0),('B',-1),('B',0)]
def write(found,out,bpm=120.0,fine=False,t0=0.0):
    div=48 if fine else 4; bpm=60.0 if fine else bpm; tick=60.0/bpm/div; bar=4*div; cap=div if not fine else div//2; parts=collections.defaultdict(lambda:collections.defaultdict(set))
    for e in found:
        q=max(int(round((e['t']-t0)/tick)),0)
        if e['inst'] in DRK: parts['Percussion'][q].add(DRK[e['inst']])
        elif e['inst']=='unidentified':
            if e['comb']>=0.3 and e['tone']>=0.3: parts['Unidentified'][q].add(int(round(e['pitch'])))
        else: parts[e['inst']][q].add(e['key'])
    names=sorted(parts); x=['<?xml version="1.0" encoding="UTF-8"?>','<score-partwise version="4.0">','<part-list>']
    for i,n in enumerate(names):
        ch=10 if n=='Percussion' else 1+i+(i>=9); x.append('<score-part id="P%d"><part-name>%s</part-name><score-instrument id="P%d-I1"><instrument-name>%s</instrument-name></score-instrument><midi-instrument id="P%d-I1"><midi-channel>%d</midi-channel><midi-program>%d</midi-program></midi-instrument></score-part>'%(i+1,NAME.get(n,n.capitalize()),i+1,n,i+1,ch,PROG.get(n,1)))
    x.append('</part-list>'); end=max(max(p) for p in parts.values())+bar; nbar=(end+bar-1)//bar
    for i,n in enumerate(names):
        on=sorted(parts[n]); ev={}
        for j,q in enumerate(on):
            nxt=on[j+1] if j+1<len(on) else q+cap; ev[q]=max(1,min(nxt-q,cap,(q//bar+1)*bar-q))
        x.append('<part id="P%d">'%(i+1))
        for b in range(nbar):
            x.append('<measure number="%d">'%(b+1))
            if b==0: x.append('<attributes><divisions>%d</divisions><time><beats>4</beats><beat-type>4</beat-type></time><clef><sign>%s</sign></clef></attributes><direction><sound tempo="%g"/></direction>'%(div,'percussion' if n=='Percussion' else 'G',bpm))
            pos=b*bar
            for q in [q for q in on if b*bar<=q<(b+1)*bar]+[(b+1)*bar]:
                if q>pos: x.append('<note><rest/><duration>%d</duration><voice>1</voice></note>'%(q-pos)); pos=q
                if q==(b+1)*bar: break
                for c,k in enumerate(sorted(parts[n][q])):
                    st,al=STEP[k%12]; x.append('<note>%s<pitch><step>%s</step>%s<octave>%d</octave></pitch><duration>%d</duration><voice>1</voice></note>'%('<chord/>' if c else '',st,'<alter>%d</alter>'%al if al else '',k//12-1,ev[q]))
                pos=q+ev[q]
            x.append('</measure>')
        x.append('</part>')
    x.append('</score-partwise>'); open(out,'w').write('\n'.join(x)+'\n'); return names
if __name__=='__main__':
    kw={k:float(v) for k,v in (a.split('=') for a in sys.argv[3:])}; kw['fine']=bool(kw.get('fine',0))
    print(write(pickle.load(open(sys.argv[1],'rb')),sys.argv[2],**kw))
