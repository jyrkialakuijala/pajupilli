import pickle,sys,numpy as np
import inn,imatch,imatch2
if __name__=='__main__':
    stem,libf,FP=sys.argv[1],sys.argv[2],int(sys.argv[3])
    wav='piece/%s.wav'%stem; Z=imatch2.zpic(wav); I,P=imatch.picture(wav); L=pickle.load(open(libf,'rb'))
    st=np.array(imatch2.merged(I,3.0))*inn.DT
    for tt in map(float,sys.argv[4:]):
        t0=st[np.argmin(np.abs(st-tt))]; d={}; imatch2.run(Z,L,FP,I=I,dbg=d,only=t0,TOP=495,need=3.0)
        print('start %.2f:'%t0,[(int(b),L[i]['inst'][:9],L[i]['key']) for b,i in sorted(((b,i) for i,b in d.items()),reverse=True)[:9]])
