from midi import *
INS=[('celesta',8,60,108),('glockenspiel',9,72,108),('xylophone',13,65,108),('marimba',12,45,96),('vibraphone',11,53,89),('tubularbells',14,60,77),
     ('harp',46,24,103),('pizzicato',45,28,88),('piano',0,21,108),('timpani',47,40,57)]
DR=[('crash',49),('crash2',57),('triangle',81),('triangle-mute',80),('snare',38),('bassdrum',35),('woodblock-hi',76),('woodblock-lo',77),('castanets',85),('claves',75),('tambourine',54)]
L=[]
for name,prog,lo,hi in INS:
    ks=list(range(lo,hi+1))
    for c in range(0,len(ks),10):
        chunk=ks[c:c+10]; f='tpl/%s_%03d'%(name,chunk[0]); smf(f+'.mid',[part(0,prog,[(i*3.0,1.5,k,80) for i,k in enumerate(chunk)])]); L.append('%s %s %s'%(f,name,','.join(map(str,chunk))))
smf('tpl/drums.mid',[part(9,None,[(i*3.0,0.3,k,80) for i,(n,k) in enumerate(DR)])]); L.append('tpl/drums drums '+','.join(n for n,k in DR))
open('tpl/files.txt','w').write('\n'.join(L)+'\n')
