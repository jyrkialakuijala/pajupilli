import numpy as np,pickle,multiprocessing as mp,lev,harm3
if __name__=='__main__':
    o=pickle.load(open('sym/k550.harm2.pkl','rb')); rng=np.random.default_rng(5); jobs=[harm3.judge(o,'s_ref')]
    for d in (1,2,12): jobs.append(harm3.judge([dict(n,key=n['key']+d) for n in o],'s_up%d'%d))
    jobs.append(harm3.judge([n for n in o if rng.random()>0.3],'s_drop30'))
    jobs.append(harm3.judge([n for n in o if rng.random()>0.6],'s_drop60'))
    jobs.append(harm3.judge([dict(n,key=int(rng.integers(40,85))) for n in o],'s_randomkeys'))
    jobs.append(harm3.judge([dict(n,t=float(rng.uniform(0,21))) for n in o],'s_randomtimes'))
    jobs.append(harm3.judge([dict(n,dur=n['dur']*2) for n in o],'s_double_length'))
    jobs.append(harm3.judge([dict(n,dur=min(n['dur'],0.12)) for n in o],'s_short'))
    with mp.Pool(10) as p:
        for r in p.imap_unordered(lev.job,jobs): print('%-18s Zimtohrli %.5f'%r[:2],flush=True)
