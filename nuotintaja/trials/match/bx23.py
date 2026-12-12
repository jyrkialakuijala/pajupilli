import pickle,evx,ev,stems
K=dict(room='church',env=stems.LIT,tune=459.0); B=[n for n in pickle.load(open('cand/arc2.pkl','rb')) if n['inst']!='clarinet']
pickle.dump(B,open('cand/arc2_noclar.pkl','wb'))
W={'flute','oboe','horn','bassoon'}
for n in B:
    if n['inst'] in W and n['t']<8: print('%.2f %s %d v%d'%(n['t'],n['inst'],n['key'],n['vel']))
C=dict(base=(B,K),nowind8=([n for n in B if not (n['inst'] in W and n['t']<8)],K),noloud8=([n for n in B if not (n['inst'] in W and n['t']<8 and n['vel']>=90)],K))
if __name__=='__main__':
    S=evx.score(C); ev.show(S,'base')
