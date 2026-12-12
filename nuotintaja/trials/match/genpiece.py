from midi import *
B=0.5
chords=[(48,[55,64,72]),(45,[57,64,72]),(41,[53,60,69]),(43,[55,62,71]),(48,[55,64,72]),(45,[57,64,72]),(41,[53,60,69]),(43,[55,62,71])]
mud={ 'strings':(1,48,[(b*4*B,4*B,k,70) for b,(r,ks) in enumerate(chords) for k in [r]+ks]),
      'horn':(2,60,[(b*4*B,4*B,ks[0],65) for b,(r,ks) in enumerate(chords)]+[(b*4*B,4*B,ks[1]-12,65) for b,(r,ks) in enumerate(chords)]),
      'flute':(3,73,[(b*4*B,2*B,ks[2]+12,70) for b,(r,ks) in enumerate(chords)]+[(b*4*B+2*B,2*B,ks[1]+12,70) for b,(r,ks) in enumerate(chords)]),
      'oboe':(4,68,[(b*4*B,4*B,ks[1]+12,65) for b,(r,ks) in enumerate(chords)]),
      'bassoon':(5,70,[(b*4*B,4*B,r,65) for b,(r,ks) in enumerate(chords)]) }
ob={}
ob['pizzicato']=(6,45,[(b*4*B+i*B,0.2,(r-12 if i%2==0 else ks[0]-12),85) for b,(r,ks) in enumerate(chords) for i in range(4)])
ob['harp']=(7,46,[(b*4*B+i*B/2,0.4,k,80) for b in (1,2) for i,k in enumerate([chords[b][0],chords[b][1][0],chords[b][1][1],chords[b][1][2],chords[b][1][2]+4 if b==1 else chords[b][1][2]+3,chords[b][1][2],chords[b][1][1],chords[b][1][0]])])
ob['celesta']=(8,8,[(2*4*B+i*B/2,0.3,k,85) for i,k in enumerate([84,81,84,83,79,81,77,77,77,76,76,76,74,79,76,72])])
ob['glockenspiel']=(11,9,[(4*4*B+i*B,0.3,k,80) for i,k in enumerate([91,88,84,88])])
ob['xylophone']=(12,13,[(4*4*B+2*B+i*B/4,0.1,k,85) for i,k in enumerate([72,76,79,84,79,76,72,76])])
ob['timpani']=(13,47,[(b*4*B,0.5,(48 if r in (48,) else 43 if r in (43,) else 45 if r==45 else 41),90) for b,(r,ks) in enumerate(chords) if b in (0,3,4,7)]+[(7*4*B+2*B+i*B/2,0.2,43,80+3*i) for i in range(4)])
ob['piano']=(14,0,[(5*4*B+i*B,0.4,k,85) for i in range(4) for k in (57,64,69,72)]+[(6*4*B+i*B,0.4,k,85) for i in range(4) for k in (53,60,65,69)])
ob['tubularbells']=(15,14,[(6*4*B,2.0,65,90),(7*4*B,2.0,67,90)])
dr=[]
dr+=[(b*4*B+i*B+B/2,0.1,81,80) for b in (1,2) for i in range(4)]          # triangle off the beat
dr+=[(4*4*B,0.3,49,95),(7*4*B+3*B,0.3,57,100)]                           # crashes
dr+=[(4*4*B,0.3,35,95),(7*4*B+3*B,0.3,35,100)]                           # bass drum with them
dr+=[(3*4*B+i*B/2,0.1,38,70+4*i) for i in range(8)]                      # snare
dr+=[(5*4*B+i*B/2,0.1,(76 if i%3 else 77),80) for i in range(8)]         # woodblocks
dr+=[(6*4*B+i*B/4,0.05,85,80) for i in range(16) if i%4!=3]              # castanets
dr+=[(0*4*B+i*B,0.1,54,75) for i in range(4)]                            # tambourine
ob['drums']=(9,None,dr)
smf('piece/mix.mid',[part(*v) for v in list(mud.values())+list(ob.values())])
smf('piece/mud.mid',[part(*v) for v in mud.values()])
for n,v in ob.items(): smf('piece/stem_%s.mid'%n,[part(*v)])
import pickle; pickle.dump(ob,open('piece/truth.pkl','wb'))
