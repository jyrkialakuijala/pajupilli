import numpy as np,pickle,multiprocessing as mp,lev,sys
def strings(notes):
    S=[]
    for n in notes:
        m=dict(n); m['inst']='violin' if n['key']>=55 else 'viola' if n['key']>=48 else 'cello' if n['key']>=36 else 'contrabass'; S.append(m)
    return S
if __name__=='__main__':
    notes=pickle.load(open(sys.argv[1] if len(sys.argv)>1 else 'sym/k550.harm2.pkl','rb')); mid=np.median([lev.calrow(n['inst'],n['key'])[3] for n in notes])-np.median([10*np.log10(n['level']+1e-30) for n in notes])
    jobs=[]
    for room in ('church','concert'):
        for sh in (4,8,12):
            jobs.append((lev.assign(notes,mid+sh),'fit_%s_%+d'%(room,sh),dict(room=room)))
            jobs.append((lev.assign(strings(notes),mid+sh),'str_%s_%+d'%(room,sh),dict(room=room)))
        jobs.append((lev.assign(notes,mid+8),'fit_%s_solo'%room,dict(room=room,env={})))
        jobs.append((lev.assign(strings(notes),mid+8),'str_%s_solo'%room,dict(room=room,env={})))
    with mp.Pool(16) as p:
        for r in p.imap_unordered(lev.job,jobs): print('%-20s Zimtohrli %.5f'%r[:2],flush=True)
