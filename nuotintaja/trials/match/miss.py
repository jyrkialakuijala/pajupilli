"""Lines the recording holds loudly but the model lacks: per key, frames where the recording is within TOPDB of the
frame's loudest key and DEF dB over the fitted model; runs of at least MINF frames are the missing notes."""
import numpy as np,pickle,onefit,stems,os
TOPDB=float(os.environ.get('TOPDB','12')); DEF=float(os.environ.get('DEF','6')); MINF=int(os.environ.get('MINF','8'))
def find(res='of_two_LAM6REG0.2.pkl',lo=55,hi=96):
    R=pickle.load(open(res,'rb')); X=onefit.smooth(R['X']); M=R['r']['M']; T=min(X.shape[1],M.shape[1]); X,M=X[:,:T],M[:,:T]
    Xd=10*np.log10(X+1e-12); Md=10*np.log10(M+1e-12); top=Xd.max(0)
    out=[]
    for j,k in enumerate(stems.KEYS):
        if not lo<=k<=hi: continue
        m=(Xd[j]>top-TOPDB)&(Xd[j]-Md[j]>DEF)
        # a harmonic of a louder lower line is not a note: the octave and twelfth below must be quieter by 6 dB
        # (a string's second harmonic lies 6-10 dB under its fundamental, its third further): a line as loud as the
        # octave below it, or within 6 dB of the twelfth below, is its own note
        for sub,gap in ((12,3),(19,6)):
            if j-sub>=0: m&=Xd[j-sub]<Xd[j]+gap
        i=0
        while i<T:
            if m[i]:
                e=i
                while e<T and m[e]: e+=1
                if e-i>=MINF: out.append(dict(t=i*stems.DT,dur=(e-i)*stems.DT,key=int(k),deficit=float(np.mean(Xd[j,i:e]-Md[j,i:e])),rel=float(np.mean(Xd[j,i:e]-top[i:e]))))
                i=e
            else: i+=1
    return out
if __name__=='__main__':
    for o in find(): print('%5.2f %4.2f key %d  over model %+.1f dB, %+.1f dB under the frame top'%(o['t'],o['dur'],o['key'],o['deficit'],o['rel']))
