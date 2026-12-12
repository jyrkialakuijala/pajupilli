import pickle,sys,numpy as np,collections
import inn,imatch,imatch2
DRN={49:'crash',57:'crash2',81:'triangle',80:'triangle-mute',38:'snare',35:'bassdrum',76:'woodblock-hi',77:'woodblock-lo',85:'castanets',75:'claves',54:'tambourine'}
if __name__=='__main__':
    wav=sys.argv[1]; I,P=imatch.picture(wav); ob=pickle.load(open('piece/truth.pkl','rb'))
    for need in (3.0,1.0,0.3):
        st=np.array(imatch2.merged(I,need))*inn.DT; out=[]
        for n,(ch,prog,notes) in ob.items():
            names=sorted({DRN[k] for s,d,k,v in notes}) if n=='drums' else [n]
            for nm in names:
                tt=sorted({s for s,d,k,v in notes if n!='drums' or DRN[k]==nm}); best=max(sum(np.abs(st-l-t).min()<0.04 for t in tt) for l in np.arange(0,0.15,0.01)); out.append('%s %d/%d'%(nm[:9],best,len(tt)))
        print('need %.1f: %d starts;'%(need,len(st)),', '.join(out))
    st,d=imatch.starts(I,need=0.0); print('unmerged need 0:',len(st))
