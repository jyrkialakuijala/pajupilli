"""Per stem: are the starts found (recall, extras), and at a found start is the first note named right?"""
import pickle,sys,numpy as np,collections
import inn,imatch,imatch2
DRN={49:'crash',57:'crash2',81:'triangle',80:'triangle-mute',38:'snare',35:'bassdrum',76:'woodblock-hi',77:'woodblock-lo',85:'castanets',75:'claves',54:'tambourine'}
if __name__=='__main__':
    libf,FP=sys.argv[1],int(sys.argv[2]); L=pickle.load(open(libf,'rb')); ob=pickle.load(open('piece/truth.pkl','rb'))
    for stem in sys.argv[3:]:
        wav='piece/stem_%s.wav'%stem; Z=imatch2.zpic(wav); I,P=imatch.picture(wav)
        tr=sorted((s,(DRN[k] if stem=='drums' else stem),(-1 if stem=='drums' else k)) for s,d,k,v in ob[stem][2]); tt=sorted({s for s,i,k in tr})
        st=np.array(imatch2.merged(I,3.0))*inn.DT
        lag=max(np.arange(0,0.2,0.01),key=lambda l:sum(np.abs(st-l-t).min()<0.04 for t in tt))
        hit=[t for t in tt if np.abs(st-lag-t).min()<0.06]; extra=sum(np.abs(np.array(tt)+lag-s).min()>=0.06 for s in st)
        f=imatch2.run(Z,L,FP,I=I,need=3.0); ok=kok=0; conf=collections.Counter()
        for t in hit:
            c=[e for e in f if abs(e['t']-lag-t)<0.06]; want={(i,k) for s,i,k in tr if s==t}
            if c:
                g=(c[0]['inst'],c[0]['key']); ok+=g in want; kok+=any(g[1]==k and k>=0 for i,k in want)
                if g not in want: conf[g[0]]+=1
            else: conf['nothing']+=1
        print('%-10s lag %.2f: %d of %d start times found, %d extra starts; first note right at %d, right key at %d; else:'%(stem,lag,len(hit),len(tt),extra,ok,kok),dict(conf),flush=True)
    
