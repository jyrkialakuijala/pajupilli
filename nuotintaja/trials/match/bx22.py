import pickle,evx,ev,stems,lev,of_apply
K=dict(room='church',env=stems.LIT,tune=459.0); B=pickle.load(open('cand/arc2.pkl','rb'))
def toob(n):   # the same level on the oboe's row
    c=of_apply.curlevel('clarinet',n['key'],n['vel']); return dict(n,inst='oboe',vel=float(min(127,max(5,lev.vel('oboe',n['key'],c)))))
C=dict(base=(B,K),no_clarinet=([n for n in B if n['inst']!='clarinet'],K),clar_to_oboe=([toob(n) if n['inst']=='clarinet' and n['key']>=58 else n for n in B if not (n['inst']=='clarinet' and n['key']<58)],K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
