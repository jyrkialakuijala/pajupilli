import pickle,numpy as np,sys
stem=sys.argv[1]; sys.argv=['x']
import lib, match
x=lib.load('piece/stem_%s.wav'%stem); P=lib.bank(x,440.0)
st=np.array(match.starts(P,lib.neff()))*lib.DT
print('starts found:',len(st)); print(np.round(st[:70],2))
ob=pickle.load(open('piece/truth.pkl','rb')); tr=sorted((s,k) for s,d,k,v in ob[stem][2])
print('truth:',[(round(s,2),k) for s,k in tr][:70])
