import pickle,multiprocessing as mp,lev
if __name__=='__main__':
    nt=pickle.load(open('sym/li3.notes.pkl','rb'))
    jobs=[(nt,'F_church_section',dict(room='church')),(nt,'F_concert_section',dict(room='concert')),(nt,'F_hall_section',dict(room='hall')),(nt,'F_church_solo',dict(room='church',env={})),(nt,'F_concert_solo',dict(room='concert',env={}))]
    with mp.Pool(5) as p:
        for r in p.imap_unordered(lev.job,jobs): print('%-18s Zimtohrli %.5f'%r[:2],flush=True)
