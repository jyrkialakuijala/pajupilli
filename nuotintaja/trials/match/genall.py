"""Every instrument of pajupilli as library notes: the 128 programs on each key of a usual range, the kit's keys 27..87.
tpl/: velocity 80, the library. tst/: velocity 100, every third key, to test the naming on notes not in the library."""
from midi import *
import sys
GM='''piano brightpiano electricgrand honkytonk epiano1 epiano2 harpsichord clavinet celesta glockenspiel musicbox vibraphone marimba xylophone tubularbells dulcimer
drawbarorgan percorgan rockorgan churchorgan reedorgan accordion harmonica bandoneon nylonguitar steelguitar jazzguitar cleanguitar mutedguitar overdrive distortion guitarharmonics
acousticbass fingerbass pickbass fretless slapbass1 slapbass2 synthbass1 synthbass2 violin viola cello contrabass tremolostrings pizzicato harp timpani
strings1 strings2 synthstrings1 synthstrings2 choiraahs voiceoohs synthvoice orchestrahit trumpet trombone tuba mutedtrumpet horn brasssection synthbrass1 synthbrass2
sopranosax altosax tenorsax baritonesax oboe englishhorn bassoon clarinet piccolo flute recorder panflute bottle shakuhachi whistle ocarina
leadsquare leadsaw leadcalliope leadchiff leadcharang leadvoice leadfifths leadbass padnewage padwarm padpoly padchoir padbowed padmetal padhalo padsweep
fxrain fxsoundtrack fxcrystal fxatmosphere fxbrightness fxgoblins fxechoes fxscifi sitar banjo shamisen koto kalimba bagpipe fiddle shanai
tinklebell agogo steeldrums woodblockgm taiko melodictom synthdrum reversecymbal fretnoise breathnoise seashore birdtweet telephone helicopter applause gunshot'''.split()
assert len(GM)==128
R={0:(21,108),8:(60,108),9:(72,108),10:(60,96),11:(53,89),12:(45,96),13:(65,108),14:(60,77),15:(48,84),45:(28,88),46:(24,103),47:(40,57),
   40:(55,96),41:(48,84),42:(36,72),43:(28,55),44:(48,84),52:(48,79),53:(48,79),54:(48,79),55:(48,72),56:(54,84),57:(40,72),58:(28,58),59:(54,84),60:(41,77),
   64:(56,87),65:(49,80),66:(44,75),67:(37,68),68:(58,91),69:(52,81),70:(34,72),71:(50,91),72:(74,102),73:(60,96),74:(60,91),75:(60,91),76:(60,84),77:(55,84),78:(72,96),79:(60,84),
   104:(48,77),105:(48,79),106:(50,79),107:(48,84),108:(60,84),109:(58,79),110:(55,88),111:(60,84),112:(72,96),113:(60,72),114:(52,84),115:(60,84),116:(36,60),117:(41,65),118:(36,60),119:(60,62)}
def rng(p):
    if p in R: return R[p]
    if p<8: return (28,96)
    if p<24: return (36,84)
    if p<32: return (40,84)
    if p<40: return (28,60)
    if p<64: return (43,84)
    if p<88: return (48,84)
    if p<104: return (48,79)
    return (60,62)
DRN={49:'crash',57:'crash2',81:'triangle',80:'triangle-mute',38:'snare',35:'bassdrum',76:'woodblock-hi',77:'woodblock-lo',85:'castanets',75:'claves',54:'tambourine'}
def make(d,vel,step):
    L=[]
    for p,name in enumerate(GM):
        lo,hi=rng(p); ks=list(range(lo,hi+1,step))
        for c in range(0,len(ks),10):
            ch=ks[c:c+10]; f='%s/%s_%03d'%(d,name,ch[0]); smf(f+'.mid',[part(0,p,[(i*3.0,1.0,k,vel) for i,k in enumerate(ch)])]); L.append('%s %s %s'%(f,name,','.join(map(str,ch))))
    kk=list(range(27,88))
    for c in range(0,len(kk),10):
        ch=kk[c:c+10]; f='%s/drums_%02d'%(d,ch[0]); smf(f+'.mid',[part(9,None,[(i*3.0,0.3,k,vel) for i,k in enumerate(ch)])]); L.append('%s drums %s'%(f,','.join(DRN.get(k,'kit%02d'%k) for k in ch)))
    open(d+'/files.txt','w').write('\n'.join(L)+'\n'); print(d,len(L),'files',sum(len(l.split()[2].split(',')) for l in L),'notes')
if __name__=='__main__': make('tpl',80,1); make('tst',100,3)
