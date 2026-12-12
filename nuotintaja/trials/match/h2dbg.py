import numpy as np,pickle,harm2,inn,imatch2
if __name__=='__main__':
    L=pickle.load(open('zall.pkl','rb')); Z=imatch2.zpic('sym/k550.wav',455.0); P=(np.abs(Z[:,:inn.NS])**2).sum(0); T=P.shape[1]//50; P=P[:,:T*50].reshape(inn.NS,T,50).mean(2)
    harm2.Y=np.sqrt(P); harm2.ATOM=harm2.atoms(L); tot=P.sum(0); fr=[t for t in range(T) if tot[t]>1e-3*np.percentile(tot,95)][::3]; e0=float((harm2.Y[:,fr]**2).sum())
    for s in (['violin','viola','cello','contrabass'],['strings1'],['strings2'],['electricgrand'],['piano'],['violin'],['cello'],['violin','viola','cello','contrabass','flute','oboe','bassoon','horn'],['strings1','contrabass']):
        e,G,cols,D,eq=harm2.fit_eq(s,fr); print('%5.1f %%  tone curve %+.0f..%+.0f dB  %s'%(100*e/e0,20*np.log10(eq.min()),20*np.log10(eq.max()),'+'.join(s)))
    print('ranges:',{i:(min(harm2.ATOM[i]),max(harm2.ATOM[i])) for i in ('strings1','violin','electricgrand','contrabass')})
