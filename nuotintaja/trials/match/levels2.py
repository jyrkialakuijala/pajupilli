import numpy as np,pickle,multiprocessing as mp,lev,basics2,sys
if __name__=='__main__':
    notes=basics2.strings(pickle.load(open('sym/k550.harm2.pkl','rb')))
    mid=np.median([lev.calrow(n['inst'],n['key'])[6] for n in notes])-np.median([10*np.log10(n['level']+1e-30) for n in notes])
    jobs=[(lev.assign(notes,0,flat=80),'L_flat',dict(room='church'))]
    for sh in (-8,-4,0,4,8): jobs.append((lev.assign(notes,mid+sh),'L_%+d'%sh,dict(room='church')))
    for sh in (-4,0,4):
        v=[n['vel'] for n in lev.assign(notes,mid+sh)]; print('shift %+d velocities 10/25/50/75/90 %%:'%sh,np.round(np.percentile(v,[10,25,50,75,90])))
    with mp.Pool(8) as p:
        for r in p.imap_unordered(lev.job,jobs): print('%-8s Zimtohrli %.5f'%r[:2],flush=True)
