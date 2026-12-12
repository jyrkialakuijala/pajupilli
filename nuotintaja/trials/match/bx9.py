import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0)
names=['cv1_r2','cv1_r3','cv1_r4','cvflat_r2','cvflat_r3','cvflat_r4','E459_g0.5','E459_g1']
C=dict(fold459=(pickle.load(open('cand/foldG.pkl','rb')),K),**{n:(pickle.load(open('cand/%s.pkl'%n,'rb')),K) for n in names})
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'fold459')
